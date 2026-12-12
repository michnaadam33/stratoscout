# Chase-car receiver

Firmware: [TBTracker-RX](https://github.com/RoelKroes/TBTracker-RX). Uploads received telemetry to SondeHub Amateur.

Hardware:
- ESP32 NodeMCU ESP-WROOM-32, 38-pin, USB-C
- Ra-02 SX1278 433 MHz with U.FL → SMA pigtail, 433 MHz 5 dBi magnetic antenna
- OLED 0.96" SSD1306 (I2C: SDA 21, SCL 22)
- Prototype board 7×9 cm, female headers for the modules, power from a USB-C power bank

The LilyGO T3 (433 MHz) stays as the TinyGS station and a spare receiver.

If the receiver firmware needs changes, add it as a submodule fork the same way as the tracker (see `firmware/README.md`).
