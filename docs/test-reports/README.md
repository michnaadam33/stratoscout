# Test reports

One file per test: `YYYY-MM-DD-<short-name>.md`, e.g. `2026-12-20-gps-airborne-mode.md`.

Template:

```markdown
# <Test name>

- Date:
- Mission / hardware revision:
- Goal:

## Setup
What was tested, how it was connected, instruments used (photo in docs/images/).

## Result
Measured values with units. Pass / fail against the goal.

## Notes and next steps
```

Planned for Stratoscout-1:
- [ ] GPS: UBX-MON-VER shows M10; airborne mode confirmed with ACK-ACK; NMEA at 115200
- [ ] Current draw of the tracker and the camera on a bench supply
- [ ] Camera on the bench: photo interval, write time per photo, restart after power is cut during a write
- [ ] Whole payload 3–4 h in a freezer while taking photos and transmitting: [test plan](../freezer-test.md)
- [ ] Range test of the tracker with the chase-car receiver
