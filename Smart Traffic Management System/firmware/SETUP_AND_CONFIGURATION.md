# Smart Traffic Management System — RFID + ESP-NOW integration

## Selected configuration
- RFID reader: RC522 / MFRC522
- RFID location: Lane 4
- Priority: RFID Emergency > Manual > IR Density > Normal Cycle
- Two ESP32 boards: existing main traffic controller + separate RFID transmitter
- Arduino-ESP32 core: 3.x (the sketches use the core 3.x ESP-NOW receive callback signature)

## 1. Main traffic-controller wiring (existing project)
Do not change the existing main-board pin mapping:

| Function | Lane 1 | Lane 2 | Lane 3 | Lane 4 |
|---|---:|---:|---:|---:|
| Green LED | GPIO 2 | GPIO 5 | GPIO 18 | GPIO 19 |
| Yellow LED | GPIO 21 | GPIO 22 | GPIO 23 | GPIO 25 |
| Red LED | GPIO 32 | GPIO 33 | GPIO 27 | GPIO 26 |
| IR sensor OUT | GPIO 13 | GPIO 12 | GPIO 14 | GPIO 15 |

- Each LED must have its own 220–330 ohm current-limiting resistor.
- Connect all LED cathodes/common grounds to the main ESP32 GND.
- Power IR modules according to the module specification. Their OUT pins must never exceed 3.3 V at an ESP32 GPIO.
- Keep the existing main ESP32 and traffic-light hardware exactly as wired in the previous prototype.

## 2. New RC522-to-RFID-ESP32 wiring
Use the *second* ESP32 board for the RFID node. The following pinout uses the common VSPI pins and custom SS/RST pins:

| RC522 pin | RFID ESP32 pin | Note |
|---|---|---|
| SDA / SS | GPIO 27 | Chip select; RC522 pin may be labelled SDA |
| SCK | GPIO 18 | SPI clock |
| MOSI | GPIO 23 | SPI controller-to-reader data |
| MISO | GPIO 19 | SPI reader-to-controller data |
| RST | GPIO 22 | Reader reset |
| IRQ | Not connected | Not required by this sketch |
| 3.3V | 3V3 | **Never power the RC522 from 5 V** |
| GND | GND | Common ground with RFID ESP32 |

The RFID ESP32 is powered by its USB connector or a suitable regulated 5 V input. The main ESP32 and RFID ESP32 do not need a signal wire or shared ground for ESP-NOW; each board needs its own stable power and antenna placement.

## 3. ESP-NOW / Wi-Fi requirements
1. Both ESP32 boards must join the same 2.4 GHz Wi-Fi access point using the same SSID/password.
2. This is used to put both boards on the same Wi-Fi channel. ESP-NOW itself carries the emergency event directly between the ESP32 boards; Blynk is not in the emergency-control path. The main controller uses non-blocking Blynk setup/reconnect attempts, so a Blynk cloud outage does not stop local signal logic.
3. Keep the router channel fixed during the demonstration, or ensure both stations reconnect to the same AP/channel.
4. Replace the demo PMK and LMK arrays in both sketches with your own 16-byte keys. They must match byte-for-byte.
5. Replace the MAC addresses as described below. The sketches only accept the configured peer MAC and use encrypted unicast ESP-NOW.

## 4. Upload order and MAC-address setup
1. Open `Main_Traffic_Controller_RFID_ESP_NOW/Main_Traffic_Controller_RFID_ESP_NOW.ino` in Arduino IDE.
2. Enter your Wi-Fi SSID/password, a newly generated Blynk token/template ID, and a temporary transmitter MAC placeholder.
3. Select your existing ESP32 board and upload the main-controller sketch.
4. Open Serial Monitor at **115200 baud**. Copy `Main controller STA MAC`.
5. Open `RFID_Transmitter_RC522_ESP_NOW/RFID_Transmitter_RC522_ESP_NOW.ino`. Enter the copied main-controller MAC in `MAIN_RX_MAC`, and enter the same Wi-Fi credentials and same PMK/LMK bytes.
6. Upload the transmitter sketch to the second ESP32. Open its Serial Monitor and copy `RFID transmitter STA MAC`.
7. Paste that transmitter MAC into `RFID_TX_MAC` in the main-controller sketch and upload the main sketch again.
8. Both Serial Monitors should show the same Wi-Fi channel and ESP-NOW ready messages.

MAC format example: `24:6F:28:AA:BB:CC` becomes `{0x24, 0x6F, 0x28, 0xAA, 0xBB, 0xCC}`.

## 5. Register your real RFID tags
1. Temporarily scan each tag while watching the transmitter Serial Monitor.
2. Copy the printed UID, for example `04A1B2C3` (example only).
3. In the transmitter sketch, replace the sample strings in `AUTHORIZED_TAGS` with the exact uppercase UID strings, without spaces or colons.
4. Set the vehicle type correctly: `VEHICLE_AMBULANCE` or `VEHICLE_FIRE_SERVICE`.
5. Re-upload the transmitter sketch.

The sample UID strings `DEADBEEF` and `A1B2C3D4` are placeholders and are unlikely to match your tags. Until you enter your actual UID, your tags will be rejected.

## 6. Blynk datastreams
Keep your existing datastreams:
- V0–V3: Lane 1–4 status
- V4–V7: Lane 1–4 manual switches
- V8–V11: Lane 1–4 vehicle counts

Add:
- V12: Emergency status (String: IDLE / QUEUED / ACTIVE)
- V13: Emergency lane (String: LANE 4 / -)
- V14: Last emergency vehicle (String: AMBULANCE / FIRE SERVICE / NONE)
- V15: RFID transmitter link (String: ONLINE / OFFLINE)
- V16: Current controller mode (String: RFID EMERGENCY / MANUAL / DENSITY / NORMAL)

Configure the existing V4–V7 widgets as Switch widgets. Only one manual lane is retained at a time; the most recently switched ON lane wins. Manual requests made during an emergency are held and applied after the emergency sequence finishes.

## 7. Demonstration behavior
If Lane 1 is GREEN and an authorized Lane 4 RFID tag is scanned:
1. The transmitter sends an encrypted ESP-NOW emergency event and retries until ACK.
2. Main ESP32 queues the event and begins a safe transition.
3. Current GREEN lane changes to YELLOW for the configured 5 seconds.
4. All four lanes become RED for the configured 2-second prototype clearance interval.
5. Lane 4 becomes GREEN for the configured 10-second demonstration timeout.
6. Lane 4 changes to YELLOW, then all RED clearance occurs.
7. The controller resumes the highest remaining request: another RFID request, manual, density, or normal sequence.

If Lane 4 is already GREEN when its RFID request arrives, it is upgraded to emergency mode without switching the physical signal to another lane.

## 8. Suggested testing sequence
1. Power only the RFID node; confirm RC522 version appears in Serial Monitor.
2. Scan an unknown tag; confirm it is rejected.
3. Scan an authorized tag; confirm the transmitter sends and receives ACK.
4. Confirm main-controller Serial Monitor reports an emergency request for Lane 4.
5. Trigger RFID while each other lane is GREEN; verify GREEN -> YELLOW -> ALL RED -> Lane 4 GREEN.
6. Trigger RFID while a manual lane is selected; confirm RFID wins and the manual selection resumes afterwards.
7. Trigger IR density while no RFID/manual request exists; verify the density lane is served.
8. Confirm the normal sequence continues after all higher-priority requests clear.
9. Turn off the RFID transmitter; V15 should change to OFFLINE after the heartbeat timeout.

## 9. Important engineering limitations
- RC522 is a short-range 13.56 MHz reader. It is suitable for a tabletop model where the tag is deliberately brought close to the reader, not for detecting a real moving ambulance from metres away.
- RFID UID allow-listing is suitable for a classroom prototype, not strong real-world vehicle authentication. UID-only tags can be cloned. A real deployment needs cryptographic credentials and a longer-range, appropriately certified reader/system.
- The 10-second emergency GREEN duration is a demonstration timeout. It does not prove that the emergency vehicle has cleared the intersection. For a stronger prototype, add an exit-side sensor/reader and release the emergency phase only after passage is detected, with a maximum timeout as a fail-safe.
- The current 5-second YELLOW and 2-second ALL-RED values are inherited/demo parameters, not field-engineered signal timings. A real road controller requires a traffic-safety timing study, pedestrian phase handling, conflict monitoring and independent fail-safe circuitry.
- If ESP-NOW fails, the traffic controller continues local manual/density/normal operation; RFID requests cannot be served until the wireless link is restored. The Blynk/cloud connection is not used to carry emergency requests.
- The receiver verifies the configured transmitter MAC, encrypted peer link, packet format, Lane 4 ID and event structure. The trusted transmitter performs the RFID UID allow-list check. This is still a prototype security model, not a certified safety system.

## 10. Security
The previously uploaded source code included live Wi-Fi credentials and a Blynk token. Rotate/change those credentials before reusing or sharing the project. Never publish the new values in a public repository or report.
