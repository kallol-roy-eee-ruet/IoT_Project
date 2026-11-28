# 05 — Control Logic and Signal State Machine

## 1. Priority hierarchy

The V2 main controller implements the selected order:

| Priority | Mode | Trigger | Action |
|---:|---|---|---|
| 1 | RFID emergency | Valid emergency packet from the paired RFID transmitter | Request Lane 4 service |
| 2 | Manual | One Blynk manual switch is ON | Hold the selected lane green after emergency service is clear |
| 3 | Density | A red lane's vehicle-event count reaches the threshold (2) | Serve the highest-count qualifying lane |
| 4 | Normal | No higher-priority request is pending | L1 → L2 → L3 → L4 sequence |

The main controller retains at most one active manual lane. If another lane is switched ON, the latest ON selection replaces the previous selection. A manual selection made during an emergency is retained and served after emergency service finishes.

## 2. State definitions

The firmware separates the displayed signal color (`SignalState`) from the controller phase (`SignalPhase`) and active control mode (`ControlMode`).

### Signal states

- `RED_S`
- `YELLOW_S`
- `GREEN_S`

### Controller phases

- `PHASE_ALL_RED`
- `PHASE_GREEN`
- `PHASE_YELLOW`

### Control modes

- `MODE_NORMAL`
- `MODE_DENSITY`
- `MODE_MANUAL`
- `MODE_EMERGENCY`

## 3. Signal-transition rule

When the controller changes the active lane, it uses the following sequence:

```mermaid
stateDiagram-v2
  [*] --> ALL_RED
  ALL_RED --> GREEN: Clearance timer expires / select request
  GREEN --> YELLOW: Phase complete or higher-priority request
  YELLOW --> ALL_RED: Yellow timer expires
  ALL_RED --> GREEN: Select highest-priority pending request
```

For the current demo build, the timing constants are:

| Parameter | Firmware constant | Value |
|---|---|---:|
| Normal green | `NORMAL_GREEN_MS` | 5,000 ms |
| Density green | `DENSITY_GREEN_MS` | 5,000 ms |
| Emergency green | `EMERGENCY_GREEN_MS` | 10,000 ms |
| Yellow | `YELLOW_DURATION_MS` | 5,000 ms |
| All-red clearance | `ALL_RED_CLEARANCE_MS` | 2,000 ms |
| IR debounce | `IR_DEBOUNCE_MS` | 80 ms |
| Density threshold | `DENSITY_THRESHOLD` | 2 events |

These are prototype settings, not field-engineered signal timings. The emergency green value is a demonstration timeout.

## 4. RFID emergency operation

1. RC522 reads a card UID at the Lane 4 node.
2. Transmitter checks the UID against `AUTHORIZED_TAGS`.
3. For an allowed UID, transmitter creates `MSG_EMERGENCY` with Lane 4 (`laneId = 3`), vehicle type, event ID and UID bytes.
4. Main controller validates the sender/packet and queues the request.
5. The request outranks manual, density and normal modes.
6. If a different lane is currently green, that lane changes to yellow for 5 seconds, then all lanes remain red for the 2-second clearance interval.
7. Lane 4 becomes green for 10 seconds.
8. Lane 4 then goes through yellow and all-red clearance.
9. The controller selects the next highest-priority pending request.

If Lane 4 is already green when the RFID request is processed, the firmware promotes the current Lane 4 green phase to emergency mode and starts the emergency timer without changing the physical lane.

## 5. Manual operation

- V4 controls Lane 1, V5 Lane 2, V6 Lane 3, V7 Lane 4.
- ON selects that lane as the one active manual request.
- Latest ON selection wins.
- OFF releases the selected manual request; if another lane is selected, that selection is retained.
- During emergency service, manual requests are retained but do not interrupt the emergency phase.

The manual buttons are intended as operator requests for a model. They are not a certified traffic officer control console.

## 6. Density operation

The code assumes active-low IR sensor modules. It counts a new vehicle event when a red lane's sensor remains LOW after the debounce interval and was not already in the triggered state. The lane's count can request service when it reaches two events.

The lane with the highest qualifying event count is selected. The count is reset when that lane begins green service.

**Interpretation caution:** this is a sensor-event count, not a reliable physical queue-length measurement. One sensor per lane cannot robustly distinguish vehicles following closely, vehicles stopped over the sensor, or sensor false triggers. Use the phrase “IR detection-event count” in technical writing unless the sensor placement and counting accuracy have been validated.

## 7. Normal cycle

If no emergency, manual or density request is pending, the controller serves Lane 1, Lane 2, Lane 3 and Lane 4 in sequence. Each normal green phase is 5 seconds in the current V2 source, followed by a 5-second yellow phase and a 2-second all-red clearance before the next green.

## 8. Edge cases and current implementation limits

- **Emergency request during green:** higher-priority request causes the current active lane to enter yellow, then all-red, then Lane 4 green.
- **Emergency request during yellow:** the current yellow timer completes; all-red clearance follows; the next arbitration selects the emergency request.
- **Emergency request during all-red:** the request is selected after the current all-red timer ends.
- **Two emergency events:** current source increments a pending request counter (up to five); it does not preserve a complete per-event FIFO record with independent vehicle metadata.
- **Queue full:** main controller rejects the packet; transmitter receives a negative application ACK and clears its current pending event. The current source does not keep retrying a negatively acknowledged request.
- **Emergency green expires:** a fixed timeout is used; no exit-side passage sensor confirms that the vehicle has cleared.
- **Manual remains selected:** manual mode can hold a lane green indefinitely until its switch is released. Consider adding a maximum manual hold time in future iterations.
- **Density request fairness:** continuous high demand may delay normal-cycle requests. A maximum wait/aging policy is not implemented.

## 9. Control pseudocode

```text
loop:
    service Wi-Fi / Blynk if connected
    copy/process received ESP-NOW packets
    read and debounce IR events

    if in YELLOW:
        when yellow timer expires -> ALL_RED

    else if in ALL_RED:
        when clearance timer expires:
            choose highest-priority pending request
            start selected GREEN phase

    else if in GREEN:
        if active mode is EMERGENCY:
            hold until emergency demonstration timer expires
            then transition to YELLOW
        else if RFID request pending:
            transition current lane to YELLOW
        else if manual request pending or released:
            transition/reselect through YELLOW and ALL_RED
        else if density request qualifies:
            transition current lane to YELLOW
        else if current phase timer expires:
            transition to YELLOW and advance normal sequence
```

## 10. How to change timings

Edit the timing constants near the top of `Main_Traffic_Controller_RFID_ESP_NOW.ino`. Keep test records of each timing configuration. Do not treat a timer change as evidence of improved throughput until repeated trials are performed under controlled, comparable conditions.
