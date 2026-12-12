# Mission plan

Goal: a helium balloon with a mini camera that circles the Earth, sends small pictures over LoRa and,
back over Poland, burns through its line and lands where it can be found.

The project exercises the same problems as a small satellite mission: mass and energy budgets,
autonomous on-board decisions, a low-bandwidth link and end-of-mission handling.

## Findings

- TinyGS cannot track a balloon (stations are retuned to satellites). Balloons use the HAB ecosystem:
  LoRa / Horus 4FSK trackers and SondeHub Amateur.
- Latex balloons burst after 2–3 h: fine for a one-day camera flight with a parachute.
- Only pico payloads on foil balloons fly around the world: 10–12 km altitude for weeks, 12–30 g payload, solar power only.
- Cutdown over Poland: nichrome wire powered from a supercapacitor, triggered by a geofence that predicts the landing point.
- Main risk: the balloon may never pass over Poland; pico flights often end after a few days (icing, leaks).
- Flights are reported to the Polish air navigation agency (PAŻP); Kraków is close to Balice airport.

## Missions

1. **Stratoscout-1**: small latex balloon (350–500 g) with camera and parachute. Up to 20–30 km, photos to SD,
   telemetry over LoRa. Learn tracking, path prediction, flight notification and recovery.
2. **Stratoscout-2**: pico with a tracker only. Foil balloon, ~15 g payload, panel + supercapacitor, LoRaWAN.
   First cutdown test over Poland. Learn the energy budget, cold and multi-day flights.
3. **Stratoscout-3**: pico with a mini camera around the world. 22–30 g payload on 2–3 balloons,
   thumbnails over Europe, geofenced cutdown over a safe area in Poland.

## Open questions

- [ ] PAŻP notification procedure for a light balloon (form, lead time, contact)
- [ ] Transmit time limits in Poland for 433/434 MHz devices in the air (UKE)
- [ ] Lift of a specific foil balloon (home test)
- [ ] Supercapacitor and GPS at −40 to −50 °C (freezer test)
- [ ] Contact the Polish HAB/pico community about designs and reception
