# Camera microSD card

- Date: 2026-12-14
- Mission / hardware revision: Stratoscout-1, ESP32-CAM camera (card tested in a laptop, not on the board)
- Goal: confirm that the card is genuine, has no bad sectors and is fast enough for one photo every 15–30 s

## Setup

- Card: SD02G, made in 2009, 3 842 048 blocks of 512 B = 1.97 GB (1.83 GiB).
- Format: FAT32, label `STRATO`, one MBR partition starting at 1 MiB.
- Instruments: the laptop's card reader; `f3probe`, `f3write` and `f3read`.

## Result

| Check | Result |
| --- | --- |
| `f3probe` | Genuine card, real capacity as declared, 0 B cache |
| `f3write` / `f3read` | 0 corrupted sectors |
| Write speed | 2.99 MB/s |
| Read speed | 21.74 MB/s |

**Pass**, with two remarks:

- Writing is slow. At 2.99 MB/s a 384 kB photo takes about 0.13 s, far below the 20 s interval,
  but the ESP32-CAM in 1-bit mode will be slower than the laptop.
- The card is 17 years old. This test says nothing about its remaining life or its behaviour in the cold.

## Notes and next steps

- [ ] Write test on the ESP32-CAM: read `write_ms` from `log.csv` and compare it with the interval
- [ ] Freezer test, 3–4 h, taking photos all the time
