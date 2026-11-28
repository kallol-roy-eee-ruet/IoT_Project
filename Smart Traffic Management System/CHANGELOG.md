# Project Change Log

This file records changes to the single integrated Smart Traffic Management System repository. It is not a catalogue of separate project versions.

## Initial consolidated repository

- Documented the four-lane ESP32 traffic-signal controller, four IR sensor inputs, twelve signal LEDs and Blynk monitoring/manual controls.
- Included the Lane 4 RC522 RFID emergency-identification node based on a second ESP32.
- Documented encrypted unicast ESP-NOW emergency request, acknowledgement and heartbeat messaging.
- Defined the priority order: RFID emergency → manual operator request → IR density request → normal sequential cycle.
- Added wiring, setup, control logic, Blynk, testing, troubleshooting, safety, security and CV documentation.
- Recorded the original course-project context and reported performance figures with explicit evidence caveats.
- Physical hardware verification and quantitative performance validation remain pending until actual test evidence is added.
