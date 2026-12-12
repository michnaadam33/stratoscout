# Camera firmware (ESP32-CAM)

Separate board, shares only the battery pack with the tracker.

- Photo every 15–30 s to microSD (8–32 GB, FAT32).
- After programming, the board is removed from the USB programmer; pin IO0 left unconnected.
- Power: pack → 0.5 A PTC fuse → 5V pin, 470–1000 µF capacitor at 5V/GND.

Status: to be written.
