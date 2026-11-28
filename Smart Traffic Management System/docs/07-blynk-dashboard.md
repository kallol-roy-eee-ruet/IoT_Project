# 07 — Blynk Dashboard Configuration

## 1. Purpose

Blynk is the supervisory interface for lane-state monitoring, IR event-count display and manual lane requests. Emergency RFID detection and local signal arbitration are performed on the ESP32 boards; the emergency request does not travel through Blynk.

## 2. Existing datastreams (V0–V11)

| Virtual pin | Widget / data | Direction | Meaning |
|---|---|---|---|
| V0 | Lane 1 status | ESP32 → Blynk | `RED`, `YELLOW`, `GREEN`, `MANUAL GREEN` or `EMERGENCY GREEN` |
| V1 | Lane 2 status | ESP32 → Blynk | Lane 2 signal label |
| V2 | Lane 3 status | ESP32 → Blynk | Lane 3 signal label |
| V3 | Lane 4 status | ESP32 → Blynk | Lane 4 signal label |
| V4 | Lane 1 manual switch | Blynk → ESP32 | 1 = selected, 0 = released |
| V5 | Lane 2 manual switch | Blynk → ESP32 | 1 = selected, 0 = released |
| V6 | Lane 3 manual switch | Blynk → ESP32 | 1 = selected, 0 = released |
| V7 | Lane 4 manual switch | Blynk → ESP32 | 1 = selected, 0 = released |
| V8 | Lane 1 event count | ESP32 → Blynk | Current IR detection-event count |
| V9 | Lane 2 event count | ESP32 → Blynk | Current IR detection-event count |
| V10 | Lane 3 event count | ESP32 → Blynk | Current IR detection-event count |
| V11 | Lane 4 event count | ESP32 → Blynk | Current IR detection-event count |

## 3. Additional emergency datastreams (V12–V16)

| Virtual pin | Suggested widget | Data type | Values / meaning |
|---|---|---|---|
| V12 | Label / Value Display | String | `IDLE`, `QUEUED`, `ACTIVE` |
| V13 | Label / Value Display | String | `LANE 4` or `-` |
| V14 | Label / Value Display | String | `AMBULANCE`, `FIRE SERVICE`, `NONE` |
| V15 | LED / Label / Value Display | String | `ONLINE` or `OFFLINE` |
| V16 | Label / Value Display | String | `RFID EMERGENCY`, `MANUAL`, `DENSITY`, `NORMAL` |

Create these datastreams with the indicated virtual pins and String data types. Match any widget display settings to the values above.

## 4. Manual switch behavior

- Set V4–V7 widgets to **Switch** mode, not momentary Push mode.
- The most recent lane switched ON becomes the active manual request.
- Only one manual lane is retained at a time.
- Switching the selected lane OFF releases the manual request.
- A manual request made during RFID emergency service remains pending and is applied after the emergency sequence completes.
- The current sketch synchronizes the four switch states back to the selected manual lane when Blynk reconnects.

## 5. Dashboard layout suggestion

### Section A — Live intersection status

Four lane cards showing signal state and IR detection-event count.

### Section B — Manual operator requests

Four mutually exclusive Switch widgets for V4–V7. Explain in the dashboard description that these are prototype operator requests.

### Section C — Emergency status

Display V12 emergency status, V13 lane, V14 vehicle label and V15 RFID node link.

### Section D — Active controller mode

Show V16 so the demonstrator can see which priority level currently controls the signal.

## 6. Interpreting the telemetry

- `QUEUED` means at least one emergency request is pending in the main controller counter.
- `ACTIVE` means the emergency green phase is running.
- `IDLE` means no emergency request is currently queued or being served.
- `ONLINE` means a recent heartbeat was received within the configured timeout. It does not prove that the reader can successfully read a tag at that instant.
- `OFFLINE` may mean the node is powered off, disconnected from the local AP, ESP-NOW is not initialized, or heartbeat timing has expired.

The current transmitter pauses heartbeat transmission while awaiting an emergency ACK. A long-pending request can therefore make V15 appear Offline; this is a known telemetry limitation documented in the ESP-NOW guide.
