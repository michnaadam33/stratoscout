// Stratoscout-1 camera: all flight settings in one place.
#pragma once

#include "esp_camera.h"

// ---- Photos ----------------------------------------------------------------
constexpr uint32_t PHOTO_INTERVAL_MS = 20000;  // 15000-30000; storage budget in README.md
constexpr framesize_t PHOTO_SIZE = FRAMESIZE_UXGA;  // 1600x1200
constexpr int JPEG_QUALITY = 10;        // OV2640: 0-63, lower = better and bigger
constexpr int JPEG_QUALITY_WORST = 25;  // limit for the automatic fallback
constexpr int JPEG_QUALITY_STEP = 5;    // added after every failed capture
constexpr int AE_LEVEL = -1;            // -2..2, below 0 protects the bright sky

// Frames thrown away after every camera start, while AE/AWB settle.
// Both conditions must be met.
constexpr int WARMUP_FRAMES = 10;
constexpr uint32_t WARMUP_MIN_MS = 3000;

// ---- Reliability -----------------------------------------------------------
constexpr uint32_t WDT_TIMEOUT_MS = 30000;  // hang longer than this = reset
constexpr int MAX_ATTEMPTS = 3;             // re-initialisations before a restart
constexpr uint32_t RETRY_DELAY_MS = 1000;
constexpr uint32_t RESTART_DELAY_MS = 3000;

// ---- Card ------------------------------------------------------------------
constexpr uint64_t MIN_FREE_BYTES = 20ULL * 1024 * 1024;  // below this: no more photos
constexpr int SD_FREQ_KHZ = 20000;  // default speed; the 2009 card gains nothing from 40 MHz

// ---- Status LED (red, back of the board) -----------------------------------
constexpr uint32_t LED_WINDOW_MS = 10UL * 60 * 1000;  // blink only this long after start

// ---- Pins, AI-Thinker ESP32-CAM --------------------------------------------
constexpr int PIN_FLASH_LED = 4;    // also card DAT1, unused in 1-bit mode
constexpr int PIN_STATUS_LED = 33;  // active low
constexpr int PIN_SD_DAT3 = 13;     // must stay high, or the card enters SPI mode
constexpr int PIN_CAM_PWDN = 32;    // high = camera off
