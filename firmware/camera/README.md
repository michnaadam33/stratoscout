# Camera firmware (ESP32-CAM)

Separate board (AI-Thinker ESP32-CAM, OV2640, PSRAM), shares only the battery pack with the tracker.

- Photo every 20 s, 1600×1200 JPEG, to microSD. Settings: [config.h](config.h).
- After programming, the board is removed from the USB programmer; pin IO0 left unconnected.
- Power: pack → 0.5 A PTC fuse → 5V pin, 470–1000 µF capacitor at 5V/GND.
- Card: SD02G from 2009, 1.83 GiB (3 842 048 blocks), FAT32, label `STRATO`, one MBR partition.
  Tested 2026-12-14: [report](../../docs/test-reports/2026-12-14-camera-sd-card.md).

Status: first 5-minute run on the board (USB power, indoors) passed on 2026-12-14.
Still to do: battery power, power cuts during a write, freezer.

## Build

Needs `arduino-cli` and the `esp32:esp32` core 3.3.13 (the version this was compiled with):

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.3.13
```

From the repository root:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32cam --warnings all firmware/camera
```

This board definition always enables PSRAM and uses the `huge_app` partition scheme (3 MB for the program).

## Upload

Put the board in the USB programmer, check the port with `arduino-cli board list`, then:

```bash
arduino-cli upload --fqbn esp32:esp32:esp32cam -p /dev/ttyUSB0 firmware/camera
```

With a plain USB-UART adapter, connect IO0 to GND, press RST, upload, disconnect IO0 and press RST again.

## How it behaves

| Situation | Reaction |
| --- | --- |
| Start | Flash LED (GPIO4) forced off and held; new `boot_NNNN` directory; first 10 frames and at least 3 s discarded |
| Photo saved | Red LED on the back (GPIO33) blinks once, only in the first 10 minutes after start |
| Camera gives no frame | Stronger JPEG compression and camera power cycle, 3 times, then restart |
| Card write fails | Remount and write the same photo again under a new number, 3 times, then restart |
| Camera or card missing at start | 3 attempts, then restart (10 fast blinks), repeated until it works |
| Anything hangs for 30 s | Task watchdog resets the board |
| Less than 20 MiB free | No more photos, camera switched off, nothing deleted |

The firmware never formats the card. A restart does not cut the card's power, so a card that hangs internally
may stay dead until the battery is disconnected.

## Files on the card

```
/log.csv                    # one log for all boots
/boot_0001/img_00001.jpg    # one directory per start
/boot_0001/img_00002.jpg
/boot_0002/img_00001.jpg
```

- The boot number is kept in flash and checked against the card, so old photos are never overwritten.
  A gap in directory numbers means the board started without a working card.
- A gap in photo numbers means a failed write.
- Every file is closed right after writing. If power is cut during a write, expect an empty or missing
  last photo, and possibly a damaged last line of `log.csv`.

### log.csv

| Column | Meaning |
| --- | --- |
| `boot` | Boot number, same as in the directory name |
| `millis` | Time since start, ms |
| `since_power_on_ms` | Time since power was connected, ms. Unlike `millis`, continues through watchdog and error restarts |
| `event` | `BOOT`, `PHOTO`, `ERROR`, `RESTART`, `CARD_FULL` |
| `file` | Photo path (for `BOOT`: the directory) |
| `size_bytes` | Photo size |
| `capture_ms` | Time to get the photo from the camera, including retries |
| `write_ms` | Time to create, write, close and check the file |
| `jpeg_q` | JPEG quality in use; above 10 means the firmware had to compress more |
| `exposure_lines` | Exposure chosen by the camera, in sensor lines; -1 if unknown |
| `gain` | Sensor gain chosen by the camera, 1.00 = none; -1 if unknown |
| `free_ram` | Free internal RAM, bytes; should stay constant |
| `reset_reason` | Why this boot happened: `POWERON`, `BROWNOUT` (voltage dropped), `TASK_WDT` (hang), `SW` (restart after errors), `PANIC` (crash)… |
| `free_kb` | Free space on the card, KiB; 0 if the card does not answer |
| `error` | Error, or for `BOOT` after a reset: what the previous boot was doing (`prev_stage`) and why it restarted (`prev_cause`) |

Errors: `CAM_INIT`, `CARD_INIT`, `CARD_WRITE`, `NO_FRAME` (with the next JPEG quality), `NO_PSRAM`,
`SLOW_CYCLE` (capture and write took longer than the interval). Errors that happen while the card is not
working cannot be written to it; they show up as `prev_cause` at the next boot, unless power was cut.

A `log.csv` with other columns (older firmware) or a damaged header is renamed to `log_before_NNNN.csv` at start,
where `NNNN` is the new boot number.

### Real time of the photos

The board has no clock. To get real times:

1. After connecting the battery, let the camera photograph a phone that shows the time **with seconds**
   (a photo is taken every 20 s, so hold it there for 30 s). Do not disconnect the power afterwards.
2. Write down the launch time.
3. After the flight, find that photo and run, for example for `boot_0005/img_00003.jpg`:

```bash
python3 tools/photo_times.py log.csv --ref 5/3=2026-12-20T10:15:30 --launch 2026-12-20T10:40:00 -o photo_times.csv
```

The result has a row per photo with local time, UTC (to match with tracker telemetry) and time from launch,
e.g. `T+01:23:40`. Photos taken after a loss of power get no time unless you give another `--ref` for that boot.

## Storage budget

Card: 3 842 048 × 512 B = 1.967 GB. The camera driver limits a UXGA JPEG to 1600 × 1200 / 5 = 384 000 B,
so this is the worst case; the firmware compresses more if a frame does not fit.

| Interval | Photos in 6 h | Worst-case data | Share of the card | Card full after |
| --- | --- | --- | --- | --- |
| 15 s | 1440 | 553 MB | 28 % | ~21 h |
| **20 s** | **1080** | **415 MB** | **21 %** | **~28 h** |
| 30 s | 720 | 276 MB | 14 % | ~42 h |

Measured on the board, 2026-12-14 (15 photos in 5 minutes, indoors, no errors):

| | Average | Range |
| --- | --- | --- |
| Photo size | 73 kB | 61–111 kB |
| Write time (`write_ms`) | 339 ms | 87–828 ms |
| Time between photos | 20.0 s | 19.6–20.7 s |

The slowest write took 4 % of the 20 s interval. Bigger photos and a directory with hundreds of files will be
slower, so repeat the measurement on a long run as described below.

## Bench test

1. Insert the card, upload, and watch the log:
   `arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200,dtr=off,rts=off`
2. Check that the flash LED stays off and the red LED blinks every 20 s.
3. Move the board to battery power, IO0 unconnected, and let it run for at least an hour.
4. Cut the power several times, also right when the red LED is about to blink. Every start must create
   a new directory and leave the older photos readable.
5. Start without the card, then insert it: photos must start after one of the restarts.
6. Compare write time with the interval:

```bash
awk -F, '$4=="PHOTO" {n++; s+=$8; if ($8>m) m=$8
  if ($1==b) {d=$2-t; if (d>g) g=d} b=$1; t=$2}
  END {if (n) printf "%d photos, write avg %.0f ms, max %d ms, longest gap %d ms\n", n, s/n, m, g}' log.csv
```

In the freezer test also measure the voltage at the 5V pin. The on-board regulator needs roughly 4.5 V there;
`BROWNOUT` in the log means the supply is too weak.
