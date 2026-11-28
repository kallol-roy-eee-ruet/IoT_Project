# Contributing

Thank you for your interest in improving the Smart Traffic Management System.

## Before changing the firmware

1. Read the project overview, architecture, hardware, control logic and safety documents.
2. Keep the main-controller and RFID-transmitter packet structure synchronized.
3. If a packet structure changes, increment the protocol version and update both sketches.
4. Do not commit Wi-Fi credentials, Blynk tokens, PMK/LMK keys, private RFID UID lists or personal identifiers.
5. Keep all signal outputs under one controller state machine. Do not add independent code paths that can create conflicting Green outputs.
6. Keep ESP-NOW callbacks short; enqueue received data and process application logic from the main loop/task.
7. Record board package and library versions used for testing.

## Pull request checklist

- [ ] The change has a clear purpose and does not silently alter a hardware pin mapping.
- [ ] Both ESP-NOW sketches are updated when protocol behavior changes.
- [ ] Priority behavior and transition safety are described.
- [ ] The test matrix is updated with actual test results.
- [ ] Screenshots/logs or a short demonstration clip are attached where relevant.
- [ ] No credentials or private tag data are included.
- [ ] Claims are limited to behavior actually demonstrated.

## Reporting a bug

Include the board model, Arduino-ESP32 version, library versions, wiring, relevant Serial Monitor output and exact reproduction steps. Mask secrets and actual private RFID UIDs.

## Scope reminder

This repository is an educational prototype. Contributions must not imply or enable uncertified deployment as a public-road traffic controller.
