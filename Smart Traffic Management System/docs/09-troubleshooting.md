# 09 — Troubleshooting

## 1. ESP32 does not upload firmware

**Likely causes**
- Wrong COM port or USB cable is charge-only.
- Another serial application has the port open.
- Board is not entering bootloader mode.
- USB-UART driver or board selection is incorrect.

**Checks**
1. Close Serial Monitor and any other app using the COM port.
2. Select the correct ESP32 board and COM port.
3. Try a known data-capable USB cable.
4. If required by the board, hold BOOT while upload starts and release when writing begins.
5. Lower upload baud rate if the connection is unstable.

## 2. Main ESP32 repeatedly resets or fails to boot

**Likely causes**
- GPIO12 or another strapping pin is being forced to an unsuitable level during reset.
- Weak or noisy supply.
- Short circuit or LED connected without correct resistor.

**Checks**
- Disconnect external modules and boot the ESP32 alone.
- Reconnect one circuit at a time.
- Pay particular attention to the IR module connected to GPIO12.
- Use a stable supply and confirm no GPIO sees more than 3.3 V.

## 3. RC522 does not report a reader version

**Likely causes**
- Incorrect SPI pin mapping.
- SDA/SS confused with I²C SDA.
- Reader powered from the wrong voltage.
- Poor jumper/breadboard contact.

**Checks**
1. Confirm RC522 SDA/SS → GPIO27, SCK → 18, MOSI → 23, MISO → 19, RST → 22.
2. Confirm RC522 VCC → 3.3 V and GND → GND.
3. Confirm the second ESP32 uses the RFID transmitter sketch.
4. Keep SPI wires short and reseat connections.
5. Install the MFRC522 library and confirm `#include <MFRC522.h>` resolves.

## 4. RFID UID is read but the tag is rejected

- The tag UID in `AUTHORIZED_TAGS` is still a placeholder.
- UID formatting differs (must be uppercase hexadecimal, no spaces or colons).
- The UID was copied from the wrong card.
- The correct vehicle type was not assigned.

Copy the exact UID from the Serial Monitor, update the allow-list, and upload the transmitter sketch again.

## 5. ESP-NOW initialization fails

**Likely causes**
- One board is not connected to the same 2.4 GHz AP.
- Different Wi-Fi channels.
- Incorrect peer MAC address.
- PMK/LMK mismatch or invalid peer setup.
- Board package/API mismatch.

**Checks**
1. Confirm both boards are associated with the same AP.
2. Compare the channel printed by both boards.
3. Check that `MAIN_RX_MAC` is the main controller's STA MAC and `RFID_TX_MAC` is the transmitter's STA MAC.
4. Copy PMK and LMK arrays exactly to both sketches.
5. Confirm Arduino-ESP32 core 3.x is selected.
6. Reboot both nodes after configuration changes.

## 6. Transmitter sends but the main controller does not receive

- Verify `RFID_TX_MAC` on the main board matches the transmitter's STA MAC exactly.
- Verify the transmitter was configured with the main controller STA MAC.
- Confirm both devices are on the same channel.
- Confirm the encrypted peer exists on both devices and LMK values match.
- Confirm no old firmware is still running on one board.
- Read both Serial Monitors at 115200 baud.

## 7. Main receives an emergency event but Lane 4 does not become Green

- Confirm the signal transition completes: current Green → Yellow → all Red → Lane 4 Green.
- If the controller is already in Yellow, the current Yellow timer must expire first.
- Check whether the emergency queue is full and a negative ACK is logged.
- Confirm `EMERGENCY_LANE_INDEX` is `3` in both sketches.
- Confirm the main sketch was compiled and uploaded after setting the transmitter MAC.

## 8. Blynk stays offline

- Confirm the main board joined the local Wi-Fi AP.
- Recheck Template ID, Auth Token and Wi-Fi credentials.
- Confirm the correct Blynk datastream virtual pins exist.
- Check that V0–V16 use the correct data types and widgets.
- Verify the router has internet access for Blynk cloud.

The local signal state machine does not require Blynk cloud, but manual controls/dashboard monitoring do.

## 9. V15 shows Offline while transmitter is powered

The transmitter currently pauses heartbeat transmission while an emergency event is waiting for an ACK. If the request remains pending longer than the 10-second heartbeat timeout, V15 can show Offline even though the node is retrying. Check the transmitter's Serial Monitor for repeated send attempts and ACK status.

## 10. Vehicle count is incorrect

- Confirm the sensor is active-low as assumed by the code.
- Check sensor distance and alignment.
- Verify the sensor output does not remain LOW continuously while a model vehicle is stopped.
- Reduce ambient light interference and secure wiring.
- Remember the count is a sensor activation-event count, not a direct queue measurement.

## 11. Safe debugging sequence

1. Test main ESP32 and LEDs only.
2. Test IR inputs individually.
3. Test RC522 alone.
4. Test ESP-NOW heartbeat and ACK.
5. Test RFID event reception with LEDs disconnected or in a safe bench setup.
6. Connect the full prototype and perform transition tests.

Do not troubleshoot by connecting the prototype to real traffic lights or mains-powered equipment.
