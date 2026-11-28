# 04 — Software Setup and Upload

## 1. Required software

- Arduino IDE 2.x (or another Arduino-compatible build environment).
- Espressif Arduino-ESP32 board package **3.x** for the current V2 sketches.
- Blynk library for the main-controller sketch.
- MFRC522 library for the RFID transmitter sketch.
- USB data cables and the correct USB-to-UART driver for each ESP32 board.

The main and transmitter sketches use the ESP-NOW receive callback signature available in Arduino-ESP32 3.x. Do not assume they compile unchanged with older 2.x core versions.

## 2. Install Arduino libraries

In Arduino IDE, open **Tools → Manage Libraries** and install:

1. **Blynk** (for `BlynkSimpleEsp32.h`).
2. **MFRC522** by the Arduino RFID library maintainer community / Miguel Balboa lineage (for `MFRC522.h`).

`WiFi.h`, `SPI.h`, `esp_now.h`, `esp_wifi.h` and `esp_system.h` are supplied by the ESP32 board package/framework.

## 3. Configure credentials safely

Before uploading, replace the placeholders in both sketches:

- `YOUR_2G_WIFI_SSID`
- `YOUR_WIFI_PASSWORD`
- Main sketch: `YOUR_BLYNK_TEMPLATE_ID`, `YOUR_NEW_BLYNK_AUTH_TOKEN`
- Main sketch: `RFID_TX_MAC`
- Transmitter sketch: `MAIN_RX_MAC`
- Both sketches: `ESPNOW_PMK` and `ESPNOW_LMK`
- Transmitter sketch: the sample entries in `AUTHORIZED_TAGS`

Use a 2.4 GHz Wi-Fi network. Both boards must connect to the same access point. The router's channel should remain fixed during testing.

**Never commit real Wi-Fi passwords, Blynk tokens, ESP-NOW encryption keys or private tag registries to a public GitHub repository.** The checked-in sketch values are placeholders/demo values only. If you hard-code your own values during local setup, restore the placeholders before committing or move secrets into a local ignored header file.

## 4. MAC-address discovery and upload order

The current setup procedure uses two passes so each board knows the other's station MAC address.

### Pass A — discover the main controller MAC

1. Open `firmware/v2/main_controller/Main_Traffic_Controller_RFID_ESP_NOW.ino`.
2. Enter Wi-Fi credentials and Blynk Template ID/Auth Token.
3. Upload to the main ESP32.
4. Open Serial Monitor at **115200 baud**.
5. Copy the line labelled `Main controller STA MAC`.

### Pass B — configure and upload the transmitter

1. Open `firmware/v2/rfid_transmitter/RFID_Transmitter_RC522_ESP_NOW.ino`.
2. Paste the main controller MAC into `MAIN_RX_MAC` using the six-byte hexadecimal format.
3. Enter the same Wi-Fi credentials and exactly matching PMK/LMK byte arrays.
4. Upload to the RFID ESP32.
5. Open its Serial Monitor at 115200 baud and copy `RFID transmitter STA MAC`.

### Pass C — finish the main-controller peer configuration

1. Paste the RFID transmitter MAC into `RFID_TX_MAC` in the main-controller sketch.
2. Upload the main-controller sketch again.
3. Confirm both Serial Monitors show the same Wi-Fi channel and ESP-NOW initialization success.

Example MAC conversion:

`24:6F:28:AA:BB:CC` → `{0x24, 0x6F, 0x28, 0xAA, 0xBB, 0xCC}`

## 5. Register real RFID tags

The transmitter prints the scanned tag UID in uppercase hexadecimal. To register a tag:

1. Upload the transmitter sketch with its placeholder allow-list.
2. Open Serial Monitor at 115200 baud.
3. Present one RFID card/tag to the RC522.
4. Copy the printed UID exactly (without spaces or colons).
5. Replace a placeholder UID in `AUTHORIZED_TAGS`.
6. Choose `VEHICLE_AMBULANCE` or `VEHICLE_FIRE_SERVICE` for that record.
7. Re-upload the transmitter sketch.
8. Confirm an unknown/unregistered tag is rejected.

The example UIDs `DEADBEEF` and `A1B2C3D4` are not your real tags. They must be replaced before an authorized emergency test can work.

## 6. Configure Blynk

Create the datastreams listed in [Blynk Dashboard](07-blynk-dashboard.md). Existing V0–V11 datastreams must remain compatible. The new V12–V16 datastreams are used by the upgraded firmware.

## 7. Suggested first boot sequence

1. Power the main ESP32 without the RFID node. Confirm the LEDs start all-red and normal operation begins after the initial clearance interval.
2. Confirm each IR sensor changes its corresponding counter while that lane is red.
3. Connect the RFID transmitter and verify the RC522 reader version is printed.
4. Confirm both boards connect to the same AP and report the same channel.
5. Verify periodic heartbeat makes the RFID link show Online in Blynk.
6. Scan an unknown UID and verify it is rejected locally.
7. Scan an authorized UID and verify the main controller receives the emergency event and sends an ACK.
8. Observe the signal transition and complete the test matrix.

## 8. Version capture for reproducibility

Before publishing a verified release, record:

- Exact ESP32 board model and module revision.
- Arduino IDE version.
- Arduino-ESP32 core version.
- Blynk library version.
- MFRC522 library version.
- Router band and channel.
- Main and transmitter board MAC addresses (MACs are device identifiers; share only as required for reproduction).
- Date of upload and test environment.

Do not record passwords, auth tokens, encryption keys or actual private tag credentials in the public validation log.
