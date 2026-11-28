# 08 — Testing and Validation

## 1. Test philosophy

Test each subsystem independently before testing priority interactions. A successful compile or a Serial Monitor message is not sufficient evidence that the complete hardware system operates correctly. Record the exact board package, library versions, wiring, test date, observed output and any failures.

The current firmware package has been inspected at source level, but it has **not** been compiled or tested on the user's physical hardware in this documentation workflow. Every test below is therefore a planned validation step until a result is recorded.

## 2. Required test environment

Record before testing:

| Field | Value to record |
|---|---|
| Main ESP32 board/module |  |
| RFID ESP32 board/module |  |
| Arduino IDE version |  |
| Arduino-ESP32 core version |  |
| Blynk library version |  |
| MFRC522 library version |  |
| Router band/channel |  |
| RC522 tag type(s) |  |
| Supply voltage(s) |  |
| Test date / location |  |

Do not put passwords, auth tokens, encryption keys or private tag credentials in the log.

## 3. Test matrix

| ID | Test | Procedure | Pass criterion | Result |
|---|---|---|---|---|
| T01 | Main-board power-on | Power main ESP32 only | All signals start Red; controller enters its scheduled sequence without reset | Not tested |
| T02 | LED mapping | Force/observe each lane in each state during bench test | Correct lane's Red/Yellow/Green LED responds; no simultaneous conflicting Green outputs | Not tested |
| T03 | IR input polarity | Trigger each sensor while its lane is Red | Correct lane count increments once per debounced activation edge | Not tested |
| T04 | IR debounce | Hold/oscillate sensor output around activation | One stable activation should not cause multiple counts while trigger remains active | Not tested |
| T05 | RC522 reader initialization | Power RFID ESP32 and inspect Serial Monitor | MFRC522 firmware/version information is displayed without SPI errors | Not tested |
| T06 | Unknown tag | Scan an unregistered tag | Transmitter logs access denied; no emergency event sent | Not tested |
| T07 | Authorized tag | Scan a UID in `AUTHORIZED_TAGS` | Transmitter logs the correct vehicle label and Lane 4 | Not tested |
| T08 | ESP-NOW peer link | Confirm both boards on same AP/channel | Both initialize ESP-NOW; main receives heartbeat | Not tested |
| T09 | Emergency ACK | Scan authorized tag | Main acknowledges matching event ID; transmitter clears pending event | Not tested |
| T10 | Emergency from Lane 1 Green | Trigger RFID while Lane 1 is Green | Lane 1 Yellow → all Red → Lane 4 Green | Not tested |
| T11 | Emergency from Lane 2 Green | Trigger RFID while Lane 2 is Green | Lane 2 Yellow → all Red → Lane 4 Green | Not tested |
| T12 | Emergency from Lane 3 Green | Trigger RFID while Lane 3 is Green | Lane 3 Yellow → all Red → Lane 4 Green | Not tested |
| T13 | Lane 4 already Green | Trigger RFID while Lane 4 is Green | Current Lane 4 green phase is promoted to emergency mode | Not tested |
| T14 | Emergency over manual | Select manual Lane 1, then scan authorized RFID tag | Emergency is served first; manual Lane 1 request resumes afterward | Not tested |
| T15 | Density request | Create at least two IR events on a red lane | Qualifying lane is served after safe transition when no higher priority request is pending | Not tested |
| T16 | Normal sequence | Clear all requests | L1 → L2 → L3 → L4 order is observed | Not tested |
| T17 | Blynk status | Observe V0–V16 during operation | Values match actual controller state and mode | Not tested |
| T18 | RFID node loss | Power off RFID transmitter | V15 changes to Offline after configured heartbeat timeout | Not tested |
| T19 | Blynk/cloud loss | Keep local AP on but disconnect internet/cloud | Main local traffic logic and ESP-NOW continue; dashboard becomes unavailable | Not tested |
| T20 | Local AP loss | Disable the shared Wi-Fi AP | Main local modes continue; RFID ESP-NOW link is unavailable under current topology | Not tested |
| T21 | Queue full | Generate more than the configured pending event limit in a controlled test | Main returns negative ACK when queue capacity is reached; behavior recorded | Not tested |
| T22 | Duplicate event | Simulate repeated packet with the same event ID | Receiver ACKs the duplicate without incrementing its queue again while it remains the last accepted ID | Not tested |

## 4. Performance measurement plan

Do not claim a percentage improvement without a repeatable test. For a meaningful comparison:

1. Build a fixed baseline scenario and an upgraded scenario.
2. Use the same number and pattern of model vehicles in each run.
3. Define the start/end of waiting time consistently.
4. Run multiple trials for every traffic pattern.
5. Record per-lane wait time, total completed vehicle passages, emergency request-to-green latency, missed/false RFID reads and IR false counts.
6. Report average, median, spread and number of trials.
7. Keep raw measurements (CSV) in a versioned results folder, excluding private credentials.

Suggested metrics:

| Metric | Definition |
|---|---|
| Average wait time | Mean time a model vehicle waits before its lane receives Green |
| Maximum wait time | Longest measured vehicle waiting time |
| Emergency request-to-green latency | Time from authorized tag read to Lane 4 Green activation |
| RFID acceptance rate | Authorized scans accepted / total authorized scan attempts |
| False acceptance rate | Unauthorized tags accepted / total unauthorized attempts |
| IR event-count error | Difference between observed sensor event count and manually counted model vehicle passages |
| Throughput | Model vehicles passing a defined point per unit time |
| ESP-NOW delivery success | Emergency events acknowledged / event attempts |

## 5. Evidence to save for GitHub

- Clear photo of the complete prototype.
- Close-up photo of the main ESP32 and LED/IR wiring.
- Close-up photo of the RC522/second ESP32 node.
- Blynk dashboard screenshots with credentials/token hidden.
- Serial Monitor output showing an authorized UID, event ID, ACK and main-controller receipt (hide or mask actual UID if desired).
- Short video showing emergency preemption and return to normal operation.
- CSV test measurements and a brief test protocol.

## 6. Test report template

Copy this block for each test session:

```text
Test ID:
Date/time:
Hardware revision:
Firmware commit/hash:
Arduino-ESP32 core:
Library versions:
Initial signal state:
Input/action:
Expected behavior:
Observed behavior:
Pass / Fail:
Serial Monitor evidence file:
Photo/video evidence:
Notes / corrective action:
```

## 7. Release gate

Before calling system “hardware verified”, complete at least T01–T18 and attach evidence. Before making a quantitative performance claim, complete the measurement plan and publish the raw anonymized data plus test conditions. The code package itself should not be described as hardware-tested until those steps have been completed.
