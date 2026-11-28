# 03 — Hardware and Wiring

## 1. Bill of materials

### Baseline four-lane traffic controller

| Component | Quantity | Function |
|---|---:|---|
| ESP32 DevKit / ESP32-WROOM development board | 1 | Main controller |
| IR sensor module | 4 | One detection input per lane |
| Red LED | 4 | Stop indication |
| Yellow LED | 4 | Transition indication |
| Green LED | 4 | Go indication |
| 220–330 Ω resistor | 12 | LED current limiting (one per LED) |
| Breadboard / prototype board | As required | Assembly |
| Jumper wires | As required | Connections |
| Regulated supply / USB power | As required | Board and sensor power |

### RFID emergency node (additional RFID node)

| Component | Quantity | Function |
|---|---:|---|
| ESP32 DevKit / ESP32-WROOM development board | 1 | RFID transmitter |
| RC522 / MFRC522 reader | 1 | 13.56 MHz close-range RFID reader |
| Compatible RFID cards/tags | 2 or more | Authorized ambulance/fire-service tag labels |
| USB cable / stable supply | 1 | RFID node power |

The original EEE3100 report listed a baseline project cost of BDT 1,439. This is a historical course-project figure for the original hardware list, not a current retail quote and not the cost of the upgraded V2 system.

## 2. Main ESP32 pin map (existing prototype)

| Signal | Lane 1 | Lane 2 | Lane 3 | Lane 4 |
|---|---:|---:|---:|---:|
| Green LED | GPIO 2 | GPIO 5 | GPIO 18 | GPIO 19 |
| Yellow LED | GPIO 21 | GPIO 22 | GPIO 23 | GPIO 25 |
| Red LED | GPIO 32 | GPIO 33 | GPIO 27 | GPIO 26 |
| IR OUT | GPIO 13 | GPIO 12 | GPIO 14 | GPIO 15 |

### Main-board wiring notes

- Each LED must have its own 220–330 Ω series resistor. Do not connect an LED directly to a GPIO without current limiting.
- Connect each LED cathode to GND as appropriate for the active-HIGH LED wiring assumed by the firmware.
- Check the IR module's output voltage. ESP32 GPIO inputs are not 5 V tolerant; ensure every OUT pin is 3.3 V-safe.
- The firmware assumes active-low IR detection (`INPUT_PULLUP`, detection when `digitalRead()` is `LOW`). Change the logic if the chosen module behaves differently.
- GPIO12 is a boot-strapping pin on common ESP32 modules. A sensor output that forces an unsuitable level during reset can affect boot. If this happens, remap that IR input to a safe free GPIO and update the code.
- GPIO2 and GPIO5 are also strapping-related pins on common ESP32 variants. Verify startup behavior with the actual board and connected LEDs.
- Pin availability differs by ESP32 family/board. Confirm the board schematic before using this mapping on anything other than the intended DevKit/WROOM-style board.

## 3. RC522-to-RFID-ESP32 SPI wiring

Use the second ESP32 for the RFID transmitter. The code uses common VSPI pins and custom chip-select/reset pins.

| RC522 module pin | RFID ESP32 pin | Description |
|---|---|---|
| SDA / SS | GPIO 27 | SPI chip-select (often labelled SDA on the module) |
| SCK | GPIO 18 | SPI clock |
| MOSI | GPIO 23 | Controller-to-reader data |
| MISO | GPIO 19 | Reader-to-controller data |
| RST | GPIO 22 | Reader reset |
| IRQ | Not connected | Not used by this sketch |
| 3.3V | 3V3 | Power; do not use 5 V |
| GND | GND | Ground reference for the RFID node |

```mermaid
flowchart LR
  ESP[Second ESP32]
  RC[RC522 reader]
  ESP -- GPIO27 / SS --> RC
  ESP -- GPIO18 / SCK --> RC
  ESP -- GPIO23 / MOSI --> RC
  ESP -- GPIO19 / MISO --> RC
  ESP -- GPIO22 / RST --> RC
  ESP -- 3V3 and GND --> RC
```

The RC522 uses SPI. The module's `SDA` label in this wiring table means SPI SS/CS, not an I²C SDA signal. The reader must be powered at 3.3 V. Keep SPI wires short and connections firm; poor jumper connections and weak power are common causes of intermittent reads.

## 4. Two-board arrangement

The two ESP32 boards do not need a physical data wire between them. They communicate over ESP-NOW. Each board has its own local power supply. A shared ground between the two boards is not required when there are no direct signal wires between them; the reader and its ESP32 do need a common local ground.

## 5. Assembly order

1. Build and test the original main-board traffic LED circuit first.
2. Test all four IR inputs individually and confirm active-low/active-high behavior.
3. Build the RC522 circuit on the second ESP32.
4. Run the RC522 version/self-test output in Serial Monitor before integrating ESP-NOW.
5. Configure the wireless peers and verify heartbeat/ACK communication.
6. Connect the integrated setup and test signal transitions with LEDs only.

## 6. Power and electrical safety

- Do not power the RC522 from 5 V.
- Do not apply 5 V logic to ESP32 GPIO pins.
- Avoid powering many LEDs or sensor modules from a weak 3.3 V regulator; check current draw and use a suitable regulated supply.
- Keep the prototype low-voltage and isolated from mains wiring.
- Never connect this circuit to real traffic signal equipment.
