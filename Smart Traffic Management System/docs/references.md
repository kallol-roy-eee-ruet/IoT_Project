# Technical References

The following official/project-maintainer sources support the software and hardware integration guidance. They are not experimental validation of this particular prototype.

1. **Espressif Systems**, “ESP-NOW — Arduino ESP32 Documentation.” API overview, peer configuration, encrypted peer support and receive callback interface.  
   <https://docs.espressif.com/projects/arduino-esp32/en/latest/api/espnow.html>

2. **Espressif Systems**, “ESP-NOW — ESP-IDF Programming Guide.” ESP-NOW concept, peer/channel and encryption details.  
   <https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/network/esp_now.html>

3. **Miguel Balboa / MFRC522 contributors**, “Arduino RFID Library for MFRC522.” SPI reader wiring, library usage and compatibility notes. The repository notes that development is in a maintenance/freeze state; check current issues/releases before starting a new long-term product.  
   <https://github.com/miguelbalboa/rfid>

4. **Blynk**, “Control Devices (GPIOs and beyond) — Using Virtual Pins.” Virtual pin datastream and `BLYNK_WRITE(vPin)` concepts.  
   <https://docs.blynk.io/en/getting-started/using-virtual-pins-to-control-physical-devices>

5. **Blynk**, “Set Up Datastreams.” Creating virtual-pin datastreams and defining data types.  
   <https://docs.blynk.io/en/getting-started/template-quick-setup/set-up-datastreams>

6. **Blynk**, “Virtual Pins.” Using `Blynk.virtualWrite()` and `BLYNK_WRITE()` to exchange data between device firmware and the Blynk application.  
   <https://docs.blynk.io/en/blynk-library-firmware-api/virtual-pins>

## Source material for the project-specific design

- Original course project report: **“IOT Based Smart Traffic System,”** EEE 3100 — Electronics Shop Practice, Department of Electrical & Electronic Engineering, RUET; assignment 21 April 2026; submission 14 June 2026. Technical details were summarized in this repository's project-history and hardware documents. The original report is not embedded in this public kit because it contains student identifiers.
- Original original single-controller firmware: the sanitized copy under `firmware/`.
- current firmware: the two sketches under `firmware/`.

## Note on source verification

The references above document APIs and library behavior. Any claim about this project's accuracy, latency, waiting-time reduction or traffic throughput must be supported by a separate repeatable experiment and raw data. See [Testing and Validation](08-testing-and-validation.md).
