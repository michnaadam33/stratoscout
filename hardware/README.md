# Hardware

Electronics designed in **KiCad 10**.

| Folder | Contents |
| --- | --- |
| `lib/stratoscout.kicad_sym` | Project symbols (module boards: Ra-02 adapter, BME280 board, connectors) |
| `lib/stratoscout.pretty/` | Project footprints, measured from the real modules |
| `lib/3dmodels/` | STEP models of the modules for the 3D view and FreeCAD |
| `stratoscout-1-tracker/` | KiCad project: carrier board for the Stratoscout-1 tracker |

Add the project libraries in KiCad with paths relative to the project, e.g.
`${KIPRJMOD}/../lib/stratoscout.kicad_sym` and `${KIPRJMOD}/../lib/stratoscout.pretty`.

External libraries:
- Espressif KiCad library (`PCM_Espressif`): download `espressif-kicad-addon.zip` from
  https://github.com/espressif/kicad-libraries/releases and install it with
  PCM → Install from File (restart KiCad afterwards). Provides ESP32-DevKitC.
- ESP32-CAM: SnapMagic (symbol, footprint, STEP), copied into `lib/`.

## Stratoscout-1 tracker: connections

| Signal | ESP32 GPIO | Module |
| --- | --- | --- |
| SCK / MISO / MOSI | 18 / 19 / 23 | Ra-02 |
| NSS | 5 | Ra-02 |
| DIO0 / DIO1 / RESET | 26 / 27 / 14 | Ra-02 |
| GPS TX → ESP RX | 16 | HGLRC M100 Mini |
| ESP TX → GPS RX | 17 | HGLRC M100 Mini |
| SDA / SCL | 21 / 22 | BME280 |
| Battery voltage (optional) | 34 | Divider 100k / 47k |

Power:
- 4× AA Lithium pack (up to ~7.2 V fresh) to the 5V pins of the DevKitC and the ESP32-CAM.
- ESP32-CAM through a 0.5 A PTC fuse, 470–1000 µF ≥10 V electrolytic at its 5V/GND pins.
- The DevKitC 5V pin carries the pack voltage, so the GPS, Ra-02 and BME280 run from **3V3** only.
- Ra-02 adapter pinouts differ between makers: wire by the silkscreen labels, not by position.

## Before ordering a board

1. ERC and DRC clean.
2. Print the PCB 1:1 on paper and place the real modules on it.
3. Production files (Gerbers, drill, BOM) go to a GitHub Release, e.g. "Stratoscout-1 tracker rev A", not into git.
