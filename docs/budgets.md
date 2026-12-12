# Budgets (Stratoscout-3 pico payload)

Estimates. Weigh parts on a jewellery scale and measure currents on the bench.

## Mass

| Item | Example | Mass (g) |
| --- | --- | --- |
| Microcontroller | ESP32-S3 mini module with PSRAM | 2–3 |
| Camera | OV2640 on flex with lens | 2–3 |
| Radio | SX1262 / RFM95 (LoRa) | 1.5–2 |
| GPS | ATGM336H / u-blox M10 + small antenna | 2–3 |
| Solar panels | 2 thin cells | 4–6 |
| Supercapacitor | 1–1.5 F, 5.5 V | 2–4 |
| PCB and parts | Custom 0.6 mm board | 3–4 |
| Antennas | Quarter-wave wires | 0.5–1 |
| Cutdown | Nichrome wire + MOSFET | 1 |
| Drag | Streamer or mini parachute | 1–2 |
| Mounting | Line, tape | 1–2 |
| **Total** | | **≈ 20–31 (target < 30)** |

## Energy

Usable supercapacitor energy (1.5 F, 5 V → 3 V): E = ½ · C · (Vmax² − Vmin²) = 12 J.

| Event | Power × time | Energy each | Per day | Energy per day |
| --- | --- | --- | --- | --- |
| GPS fix | 0.1 W × up to 30 s | up to 3 J | 60 | up to 180 J |
| LoRa telemetry packet | 0.15 W × 0.1 s | 0.02 J | 60 | 1 J |
| Photo (ESP32-S3 + camera) | 0.7 W × 3 s | 2 J | 5 | 10 J |
| Thumbnail (~20 packets) | 0.15 W × 8 s | 1.2 J | 5 | 6 J |
| Cutdown (once) | 3.3 W × 3 s | 10 J | once per flight | — |
| **Total per day** | | | | **≈ 200 J (0.055 Wh)** |

Panels: about 0.1 W average over 8 h, so about 0.8 Wh per day. The limit is peak power (supercapacitor size) and cold, not daily energy.

## Link

Thumbnail 160×120 JPEG ≈ 3–5 KB ≈ 20 SSDV packets of 256 B ≈ 8 s of airtime at LoRa SF7 / 125 kHz.

| Channel | Limit | Thumbnails | Who receives |
| --- | --- | --- | --- |
| Raw LoRa SSDV, 434 MHz | 10 mW, band duty limit (to check) | a dozen or so per hour over receivers | HAB community, own receiver |
| Raw LoRa, 868 MHz | 1 % duty cycle = 36 s/h | ~4 per hour | Own receiver |
| LoRaWAN (TTN) | Fair use 30 s/day | ~3 per day | TTN gateways |
