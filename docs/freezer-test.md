# Freezer test: complete Stratoscout-1 electronics

Goal: show that the tracker and the camera work together from one battery pack for 3–4 h in the cold.
Afterwards write a report in [test-reports/](test-reports/README.md).

Use a **freezer** (about −18 °C), not a fridge (about +4 °C). Even a freezer is warmer than the flight
(−40 to −60 °C outside the box), so a pass is necessary but does not prove the payload will survive.

## Before the test

Tracker:
- [ ] `Settings.h` set for our board as in [firmware/README.md](../firmware/README.md). As of 2026-12-14 the fork
      still has upstream defaults: ESP32-S2/S3 pins, `LORA_ENABLED false`, payload ID `MYCALL`
- [ ] GPS airborne mode added and confirmed with UBX-ACK-ACK
- [ ] Works on the bench: GPS fix outdoors, BME280 readings, packets decoded by the receiver
- [ ] Antenna connected to the Ra-02. Never transmit without it

Camera:
- [ ] Photos from the bench test viewed: focus, colours, exposure
- [ ] At least 1 h on battery with IO0 unconnected
- [ ] Power cut several times during a write; older photos still open
- [ ] Card emptied; a photo of a phone clock taken after power-on (see [camera README](../firmware/camera/README.md))

Whole set:
- [ ] Fresh 4× AA **Lithium** pack (not alkaline), wired as in flight: PTC fuse and 470–1000 µF at the camera
- [ ] Current of the tracker and the camera measured at room temperature
- [ ] 30 min at room temperature with both boards running, as a reference
- [ ] In the flight foam box if it exists; otherwise note that the electronics were bare

## Setup

- Thin wires out through the door seal for a multimeter: **5V and GND at the ESP32-CAM pins**, and the pack voltage.
  Use the min/max function; short dips need an oscilloscope.
- A thermometer probe next to the electronics, another next to the battery if possible.
- A small battery light and something with sharp detail in front of the camera. Without light the photos say nothing.
- The receiver outside, close to the freezer, logging all packets with their time.
- The metal freezer blocks GPS: expect no fix inside. Check GPS before and after, and that the tracker
  keeps sending packets without a fix.

## During the test

| When | What to do |
| --- | --- |
| 0 min | Note the time; put everything in |
| Every 15 min | Note temperature, pack voltage, camera 5V (also minimum) and whether packets arrive |
| 3–4 h | Last readings while still running |
| Then | **Cold start:** disconnect the pack for 30 min inside the freezer, reconnect, wait 10 min: both boards must start by themselves |
| End | Disconnect power **before** taking it out. Keep it in a closed bag until it reaches room temperature: condensation can short the boards |
| After warming up | GPS gets a fix outdoors again |

Do not open the freezer more than necessary.

## What to check

| Item | Where | Pass |
| --- | --- | --- |
| Camera resets | `log.csv`: `BOOT` rows, `reset_reason` | None before the cold start; no `BROWNOUT` or `TASK_WDT` |
| Camera errors | `log.csv`: `ERROR`, `RESTART` | None |
| Photo interval | `awk` command in the camera README | Longest gap below 30 s (interval 20 s) |
| Write time | `write_ms` | Maximum below 5 s; compare the first and the last hour |
| Photo count | `PHOTO` rows | About 180 per hour |
| Photos | Open a sample from every half hour | No damage; focus and colours still usable; no fog on the lens |
| Memory | `free_ram` | Does not keep falling |
| Camera supply | Multimeter at the 5V pin | Never below 4.5 V |
| Tracker resets | Packet counter in the telemetry | Does not start again from the beginning |
| Telemetry | Receiver log | No gap longer than 3 transmit intervals |
| BME280 | Telemetry | Temperature follows the thermometer (a constant offset is fine) |
| Interference | Receiver log and photo times | Packets and photos do not fail when they happen together |
| GPS | After warming up | Fix returns, airborne mode still set |
| Cold start | Both logs | Both boards start without help |

The limits are our own starting values, not taken from datasheets. Change them if the bench tests give a reason.

## Most likely problems

- **Supply voltage.** Cold cells give less voltage, and the regulator on the ESP32-CAM needs roughly 4.5 V.
  Dips are most likely when a photo, a card write and a LoRa transmission coincide.
- **Old microSD card** (2009): longer writes or errors in the cold. Have a spare card to repeat the test.
- **Camera:** shifted focus, wrong colours, fogged lens.
- **Crystals:** LoRa frequency drift. Note the frequency error at the receiver at the start and at the end.
