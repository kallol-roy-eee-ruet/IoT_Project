# Changelog

All notable repository changes are documented here.

## V2 — RFID + ESP-NOW integration package

- Added a second ESP32 transmitter node connected to an RC522 reader at Lane 4.
- Added RFID UID allow-listing for ambulance and fire-service labels.
- Added encrypted unicast ESP-NOW emergency packets, application ACK and heartbeat.
- Added a four-level priority hierarchy: RFID emergency → manual → IR density → normal cycle.
- Added yellow and all-red transition phases before changing active lanes.
- Added Blynk telemetry datastreams V12–V16.
- Added GitHub-oriented documentation, test plan and troubleshooting guide.
- Physical hardware testing and performance validation remain outstanding until results are recorded.

## V1 — Original course prototype

- Four-lane ESP32 traffic-signal prototype.
- Four IR sensors and 12 signal LEDs.
- Blynk lane status, manual switches and sensor event counts.
- Manual override, density preemption and normal sequential cycle.
