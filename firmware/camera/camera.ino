// Stratoscout-1 camera firmware for the AI-Thinker ESP32-CAM (OV2640, PSRAM).
// Takes a photo every PHOTO_INTERVAL_MS and saves it to microSD. Runs unattended:
// any fault ends in a few re-initialisations and then a restart.
// Settings: config.h. Card layout and log format: README.md.

#include <Arduino.h>
#include <Preferences.h>
#include <SD_MMC.h>

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "driver/gpio.h"
#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "esp_rtc_time.h"
#include "esp_system.h"
#include "esp_task_wdt.h"

#include "config.h"

static const char *const MOUNT = "/sdcard";
static const char *const LOG_PATH = "/sdcard/log.csv";
static const char *const LOG_HEADER =
  "boot,millis,since_power_on_ms,event,file,size_bytes,capture_ms,write_ms,jpeg_q,"
  "exposure_lines,gain,free_ram,reset_reason,free_kb,error\n";

// What the firmware was doing; survives a watchdog or software reset, so the next
// boot can log where the previous one stopped.
struct Breadcrumb {
  uint32_t magic;
  char stage[16];
  char cause[24];
  uint64_t sinceMs;  // time since power-on at the last update...
  uint64_t rtcUs;    // ...and the RTC timer at the same moment
};
static constexpr uint32_t CRUMB_MAGIC = 0x53435432;
RTC_NOINIT_ATTR static Breadcrumb crumb;

static uint32_t bootNo = 0;
static uint32_t imageNo = 0;
static int jpegQuality = JPEG_QUALITY;
static int exposureLines = -1;  // of the last photo, -1 = unknown
static float gain = -1;
static uint64_t clockBaseMs = 0;  // time since power-on when this boot's millis() was 0
static bool bootDirReady = false;
static bool cardMounted = false;
static bool cameraRunning = false;
static bool cardFull = false;
static uint32_t nextPhotoMs = 0;
static char bootDir[32];

// The SD driver writes from PSRAM one sector at a time; going through internal
// DMA memory allows multi-sector writes.
DMA_ATTR static uint8_t dmaBuffer[16 * 1024];

// Declared here because the Arduino builder would generate a prototype without [[noreturn]].
[[noreturn]] static void restartBoard(const char *cause);

// ---- Helpers ---------------------------------------------------------------

// Keeps counting through watchdog, crash and software resets; starts from 0 only
// after a loss of power.
static uint64_t sincePowerOnMs() {
  return clockBaseMs + millis();
}

static void feedWatchdog() {
  esp_task_wdt_reset();
  crumb.sinceMs = sincePowerOnMs();
  crumb.rtcUs = esp_rtc_get_time_us();
}

// The RTC timer drifts with temperature, so it only bridges the gap between the last
// update before the reset and now. Within a boot the crystal keeps the time.
static void restoreClock() {
  const uint64_t rtcUs = esp_rtc_get_time_us();
  if (rtcUs < crumb.rtcUs) return;  // the RTC timer was reset too
  const uint64_t gapMs = (rtcUs - crumb.rtcUs) / 1000;
  if (gapMs > 10ULL * WDT_TIMEOUT_MS) return;  // implausible
  const uint64_t nowMs = crumb.sinceMs + gapMs;
  if (nowMs > millis()) clockBaseMs = nowMs - millis();
}

static void waitMs(uint32_t ms) {
  const uint32_t start = millis();
  while (millis() - start < ms) {
    feedWatchdog();
    delay(20);
  }
}

static void setStage(const char *stage) {
  feedWatchdog();
  strlcpy(crumb.stage, stage, sizeof(crumb.stage));
}

static void blink(int count, uint32_t ms) {
  if (millis() > LED_WINDOW_MS) return;
  for (int i = 0; i < count; i++) {
    digitalWrite(PIN_STATUS_LED, LOW);
    waitMs(ms);
    digitalWrite(PIN_STATUS_LED, HIGH);
    if (i + 1 < count) waitMs(ms);
  }
}

static const char *resetReasonName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_EXT: return "EXT";
    case ESP_RST_SW: return "SW";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    default: return "UNKNOWN";
  }
}

// False when the card does not answer (as opposed to being full).
static bool freeSpace(uint64_t *bytes) {
  if (!cardMounted) return false;
  const uint64_t total = SD_MMC.totalBytes();
  if (total == 0) return false;
  *bytes = total - SD_MMC.usedBytes();
  return true;
}

// ---- Log -------------------------------------------------------------------

// Appends one row and closes the file. Also prints it, for bench tests.
static bool logRow(const char *event, const char *file, size_t size, uint32_t captureMs,
                   uint32_t writeMs, const char *error) {
  uint64_t freeBytes = 0;
  freeSpace(&freeBytes);
  const unsigned freeRam = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  char row[320];
  const int len = snprintf(row, sizeof(row),
                           "%lu,%lu,%llu,%s,%s,%u,%lu,%lu,%d,%d,%.2f,%u,%s,%lu,%s\n",
                           (unsigned long)bootNo, (unsigned long)millis(),
                           (unsigned long long)sincePowerOnMs(), event, file, (unsigned)size,
                           (unsigned long)captureMs, (unsigned long)writeMs, jpegQuality,
                           exposureLines, (double)gain, freeRam, resetReasonName(),
                           (unsigned long)(freeBytes / 1024), error);
  Serial.print(row);
  if (!cardMounted || len <= 0) return false;
  const size_t rowLen = min((size_t)len, sizeof(row) - 1);

  const int fd = open(LOG_PATH, O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (fd < 0) return false;
  bool ok = true;
  struct stat st;
  if (fstat(fd, &st) == 0 && st.st_size == 0) {
    ok = write(fd, LOG_HEADER, strlen(LOG_HEADER)) == (ssize_t)strlen(LOG_HEADER);
  }
  ok = ok && write(fd, row, rowLen) == (ssize_t)rowLen;
  return close(fd) == 0 && ok;
}

// A log with other columns (older firmware) or a damaged header is kept under another name.
static void setAsideOldLog() {
  const int fd = open(LOG_PATH, O_RDONLY);
  if (fd < 0) return;
  char header[256] = "";
  const size_t want = strlen(LOG_HEADER);
  const ssize_t got = read(fd, header, min(want, sizeof(header) - 1));
  close(fd);
  if (got == 0 || (got == (ssize_t)want && memcmp(header, LOG_HEADER, want) == 0)) return;
  char path[48];
  snprintf(path, sizeof(path), "%s/log_before_%04lu.csv", MOUNT, (unsigned long)bootNo);
  rename(LOG_PATH, path);
}

static void logError(const char *error) {
  logRow("ERROR", "", 0, 0, 0, error);
}

static void restartBoard(const char *cause) {
  strlcpy(crumb.cause, cause, sizeof(crumb.cause));
  logRow("RESTART", "", 0, 0, 0, cause);
  blink(10, 100);
  waitMs(RESTART_DELAY_MS);
  if (cardMounted) SD_MMC.end();
  esp_restart();
}

// ---- Card ------------------------------------------------------------------

// Highest N among the boot_N directories, or -1 if the card cannot be read.
static long highestBootDir() {
  DIR *dir = opendir(MOUNT);
  if (dir == nullptr) return -1;
  unsigned long highest = 0;
  while (const struct dirent *entry = readdir(dir)) {
    unsigned long n = 0;
    if (sscanf(entry->d_name, "boot_%lu", &n) == 1 && n > highest) highest = n;
  }
  closedir(dir);
  return (long)highest;
}

static void saveBootNo() {
  Preferences prefs;
  if (prefs.begin("camera", false)) {
    prefs.putUInt("boot", bootNo);
    prefs.end();
  }
}

static bool prepareBootDir() {
  if (!bootDirReady) {
    const long highest = highestBootDir();
    if (highest < 0) return false;
    if ((uint32_t)highest >= bootNo) {  // counter in flash lost or card from another board
      bootNo = (uint32_t)highest + 1;
      saveBootNo();
    }
    snprintf(bootDir, sizeof(bootDir), "%s/boot_%04lu", MOUNT, (unsigned long)bootNo);
  }
  if (mkdir(bootDir, 0777) != 0 && errno != EEXIST) return false;
  bootDirReady = true;
  return true;
}

static bool mountCard() {
  setStage("CARD_INIT");
  if (cardMounted) SD_MMC.end();
  cardMounted = false;
  pinMode(PIN_SD_DAT3, INPUT_PULLUP);
  // 1-bit mode leaves GPIO4 (flash LED) alone. Never format the card.
  cardMounted = SD_MMC.begin(MOUNT, true, false, SD_FREQ_KHZ);
  feedWatchdog();
  return cardMounted && prepareBootDir();
}

static void startCard() {
  for (int i = 0; i < MAX_ATTEMPTS; i++) {
    if (mountCard()) return;
    Serial.println("card init failed");
    waitMs(RETRY_DELAY_MS);
  }
  restartBoard("CARD_INIT");
}

// Writes and closes the file, then checks its size.
static bool writeFile(const char *path, const uint8_t *data, size_t len) {
  const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0) return false;
  size_t done = 0;
  while (done < len) {
    const size_t chunk = min(len - done, sizeof(dmaBuffer));
    memcpy(dmaBuffer, data + done, chunk);
    if (write(fd, dmaBuffer, chunk) != (ssize_t)chunk) break;
    done += chunk;
  }
  const bool closed = close(fd) == 0;
  struct stat st;
  if (closed && done == len && stat(path, &st) == 0 && (size_t)st.st_size == len) return true;
  unlink(path);
  return false;
}

// ---- Camera ----------------------------------------------------------------

static void stopCamera() {
  if (cameraRunning) esp_camera_deinit();
  cameraRunning = false;
  pinMode(PIN_CAM_PWDN, OUTPUT);
  digitalWrite(PIN_CAM_PWDN, HIGH);
}

static bool validJpeg(const camera_fb_t *fb) {
  return fb != nullptr && fb->len > 1024 && fb->buf[0] == 0xFF && fb->buf[1] == 0xD8;
}

static void discardFrame() {
  feedWatchdog();
  camera_fb_t *fb = esp_camera_fb_get();
  if (fb != nullptr) esp_camera_fb_return(fb);
}

static bool initCamera() {
  setStage("CAM_INIT");
  stopCamera();  // power cycle through PWDN
  waitMs(500);
  digitalWrite(PIN_CAM_PWDN, LOW);
  waitMs(100);

  camera_config_t c = {};
  c.pin_pwdn = PIN_CAM_PWDN;
  c.pin_reset = -1;
  c.pin_xclk = 0;
  c.pin_sccb_sda = 26;
  c.pin_sccb_scl = 27;
  c.pin_d7 = 35;
  c.pin_d6 = 34;
  c.pin_d5 = 39;
  c.pin_d4 = 36;
  c.pin_d3 = 21;
  c.pin_d2 = 19;
  c.pin_d1 = 18;
  c.pin_d0 = 5;
  c.pin_vsync = 25;
  c.pin_href = 23;
  c.pin_pclk = 22;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = PHOTO_SIZE;
  c.jpeg_quality = jpegQuality;
  c.fb_count = 1;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  if (esp_camera_init(&c) != ESP_OK) return false;
  cameraRunning = true;

  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr) return false;
  // Bright sky, dark ground: automatic exposure pulled down, little gain.
  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 0);
  s->set_ae_level(s, AE_LEVEL);
  s->set_gain_ctrl(s, 1);
  s->set_gainceiling(s, GAINCEILING_2X);
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);
  s->set_bpc(s, 1);
  s->set_wpc(s, 1);
  s->set_raw_gma(s, 1);
  s->set_lenc(s, 1);

  setStage("CAM_WARMUP");
  const uint32_t start = millis();
  for (int i = 0; i < WARMUP_FRAMES || millis() - start < WARMUP_MIN_MS; i++) {
    feedWatchdog();
    camera_fb_t *fb = esp_camera_fb_get();
    const bool ok = fb != nullptr;
    if (ok) esp_camera_fb_return(fb);
    if (!ok && i >= 2) break;  // no frames: let the capture report it
  }
  return true;
}

static void startCamera() {
  for (int i = 0; i < MAX_ATTEMPTS; i++) {
    if (initCamera()) return;
    logError("CAM_INIT");
    waitMs(RETRY_DELAY_MS);
  }
  restartBoard("CAM_INIT");
}

// Reads what the automatic exposure chose. get_reg() takes 0x100 + register for the
// sensor bank of the OV2640.
static void readExposure() {
  exposureLines = -1;
  gain = -1;
  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr || s->id.PID != OV2640_PID) return;
  const int low = s->get_reg(s, 0x104, 0x03);
  const int mid = s->get_reg(s, 0x110, 0xFF);
  const int high = s->get_reg(s, 0x145, 0x3F);
  const int g = s->get_reg(s, 0x100, 0xFF);
  if (low < 0 || mid < 0 || high < 0 || g < 0) return;
  exposureLines = (high << 10) | (mid << 2) | low;
  gain = 1.0f + (g & 0x0F) / 16.0f;
  for (int bit = 4; bit < 8; bit++) {
    if (g & (1 << bit)) gain *= 2;
  }
}

static camera_fb_t *captureOnce() {
  setStage("CAPTURE");
  discardFrame();  // the buffer still holds a frame from the previous cycle
  feedWatchdog();
  camera_fb_t *fb = esp_camera_fb_get();
  if (validJpeg(fb)) {
    readExposure();
    return fb;
  }
  if (fb != nullptr) esp_camera_fb_return(fb);
  return nullptr;
}

// Never returns without a photo: re-initialises the camera, then restarts the board.
static camera_fb_t *capture() {
  for (int i = 0; i < MAX_ATTEMPTS; i++) {
    camera_fb_t *fb = captureOnce();
    if (fb != nullptr) return fb;
    // A frame larger than the driver's buffer also ends up here, so compress more.
    jpegQuality = min(jpegQuality + JPEG_QUALITY_STEP, JPEG_QUALITY_WORST);
    char error[32];
    snprintf(error, sizeof(error), "NO_FRAME next_q=%d", jpegQuality);
    logError(error);
    startCamera();
  }
  camera_fb_t *fb = captureOnce();
  if (fb == nullptr) restartBoard("NO_FRAME");
  return fb;
}

// ---- Photo cycle -----------------------------------------------------------

static void savePhoto(const camera_fb_t *fb, uint32_t captureMs) {
  for (int i = 0; i <= MAX_ATTEMPTS; i++) {
    // Every attempt gets a new number, so nothing is ever overwritten.
    imageNo++;
    char path[64];
    snprintf(path, sizeof(path), "%s/img_%05lu.jpg", bootDir, (unsigned long)imageNo);

    setStage("CARD_WRITE");
    const uint32_t start = millis();
    const bool ok = cardMounted && writeFile(path, fb->buf, fb->len);
    const uint32_t writeMs = millis() - start;
    const char *name = path + strlen(MOUNT);

    if (ok) {
      setStage("LOG_WRITE");
      const bool slow = captureMs + writeMs > PHOTO_INTERVAL_MS;
      logRow("PHOTO", name, fb->len, captureMs, writeMs, slow ? "SLOW_CYCLE" : "");
      return;
    }
    if (i == MAX_ATTEMPTS) break;
    waitMs(RETRY_DELAY_MS);
    mountCard();
    logRow("ERROR", name, fb->len, captureMs, writeMs, "CARD_WRITE");
  }
  restartBoard("CARD_WRITE");
}

static void stopIfCardFull() {
  uint64_t freeBytes = 0;
  if (!freeSpace(&freeBytes) || freeBytes >= MIN_FREE_BYTES) return;
  cardFull = true;
  logRow("CARD_FULL", "", 0, 0, 0, "");
  stopCamera();  // save the shared battery for the tracker
}

void setup() {
  // Flash LED off first. The hold keeps it off during software resets too.
  pinMode(PIN_FLASH_LED, OUTPUT);
  digitalWrite(PIN_FLASH_LED, LOW);
  gpio_hold_en((gpio_num_t)PIN_FLASH_LED);
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);

  const esp_task_wdt_config_t wdt = {
    .timeout_ms = WDT_TIMEOUT_MS,
    .idle_core_mask = 0,
    .trigger_panic = true,
  };
  if (esp_task_wdt_reconfigure(&wdt) != ESP_OK) esp_task_wdt_init(&wdt);
  esp_task_wdt_add(nullptr);

  Serial.begin(115200);

  char previous[64] = "";
  if (crumb.magic == CRUMB_MAGIC && esp_reset_reason() != ESP_RST_POWERON) {
    crumb.stage[sizeof(crumb.stage) - 1] = '\0';
    crumb.cause[sizeof(crumb.cause) - 1] = '\0';
    snprintf(previous, sizeof(previous), "prev_stage=%s prev_cause=%s", crumb.stage, crumb.cause);
    restoreClock();
  }
  memset(&crumb, 0, sizeof(crumb));
  crumb.magic = CRUMB_MAGIC;
  setStage("BOOT");

  // Count the boot even if the card never answers: a gap in the directory
  // numbers then shows boots without a card.
  Preferences prefs;
  if (prefs.begin("camera", false)) {
    bootNo = prefs.getUInt("boot", 0);
    prefs.end();
  }
  bootNo++;
  saveBootNo();

  waitMs(500);  // supply and card settle
  startCard();
  setAsideOldLog();
  logRow("BOOT", bootDir + strlen(MOUNT), 0, 0, 0, previous);
  if (!psramFound()) restartBoard("NO_PSRAM");

  stopIfCardFull();
  if (!cardFull) startCamera();
  nextPhotoMs = millis();
}

void loop() {
  feedWatchdog();
  if (cardFull || (int32_t)(millis() - nextPhotoMs) < 0) {
    delay(20);
    return;
  }
  nextPhotoMs += PHOTO_INTERVAL_MS;

  const uint32_t start = millis();
  camera_fb_t *fb = capture();
  savePhoto(fb, millis() - start);
  esp_camera_fb_return(fb);
  blink(1, 100);
  stopIfCardFull();
  setStage("WAIT");

  // After a slow cycle continue from now instead of taking a burst of photos.
  if ((int32_t)(millis() - nextPhotoMs) > 0) nextPhotoMs = millis();
}
