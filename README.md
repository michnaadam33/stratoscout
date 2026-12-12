# Stratoscout

Amateur high-altitude balloon (HAB) project from Kraków, Poland. A camera payload with LoRa telemetry,
built step by step towards a solar-powered pico balloon that circles the globe and cuts itself down over Poland.

Everything lives in this one repository: electronics (KiCad), firmware, mechanical layout (FreeCAD),
ground station, test reports and flight data.

## Missions

| Mission | Balloon | Payload | Goal | Status |
| --- | --- | --- | --- | --- |
| Stratoscout-1 | Latex, 350–500 g, parachute | ESP32 + SX1278 LoRa + u-blox M10 GPS + BME280, ESP32-CAM | One-day flight to 20–30 km, photos, tracking and recovery | Hardware design |
| Stratoscout-2 | Foil (pico) | ~15 g tracker, solar panel + supercapacitor, LoRaWAN | Multi-day flight, energy budget, cutdown test over Poland | Planned |
| Stratoscout-3 | 2–3 foil balloons | 22–30 g tracker with mini camera | Round-the-world flight, thumbnails over Europe, geofenced cutdown | Planned |

Live tracking: [SondeHub Amateur](https://amateur.sondehub.org).

## Repository layout

```
stratoscout/
├── docs/                      # mission plan, budgets, test reports, images
├── hardware/
│   ├── lib/                   # project KiCad library: symbols, footprints, 3D models
│   └── stratoscout-1-tracker/ # KiCad 9 project: carrier board for the Stratoscout-1 tracker
├── mechanical/
│   └── stratoscout-1-payload/ # FreeCAD: foam box layout with the board exported as STEP
├── firmware/
│   ├── TBTracker-ESP32/       # git submodule: fork of RoelKroes/TBTracker-ESP32
│   └── camera/                # ESP32-CAM firmware (photos to microSD)
├── ground/
│   └── receiver/              # chase-car receiver (TBTracker-RX)
└── tools/                     # helper scripts
```

## Getting started

```bash
git clone --recurse-submodules https://github.com/<user>/stratoscout.git
```

First-time setup of this repository (fork, submodule, upstream remote): see [firmware/README.md](firmware/README.md)
and run `bash tools/setup-repo.sh <github-username>`.

## Licenses

- Software and documentation: GPL-3.0 ([LICENSE](LICENSE)). The tracker firmware is a fork of a GPL-3.0 project.
- Hardware and mechanical designs: CERN-OHL-S-2.0 ([hardware/LICENSE.md](hardware/LICENSE.md)).

## Credits

- Tracker firmware: [TBTracker-ESP32](https://github.com/RoelKroes/TBTracker-ESP32) by Roel Kroes.
- Tracking infrastructure: [SondeHub](https://github.com/projecthorus) / Project Horus.
