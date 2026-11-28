# 10 — Safety, Limitations and Security

## 1. Intended use

This repository documents an educational tabletop prototype. It is suitable for learning, controlled demonstrations and further research. It is **not** a certified traffic signal controller and must not be used to control public-road traffic, real intersections or emergency vehicles.

## 2. Safety limitations

### Signal timing

The current code uses 5 seconds of green for normal/density service, 5 seconds of yellow and 2 seconds of all-red clearance. The emergency phase is 10 seconds of green. These are prototype parameters inherited/selected for demonstration. Real signal timing depends on approach speed, geometry, conflict points, pedestrian movement, vehicle clearance, local standards and a professional traffic-engineering study.

### No pedestrian phase

The prototype has no pedestrian pushbutton, walk/don't-walk indicator, clearance interval or pedestrian conflict logic.

### No independent conflict monitor

The design does not include redundant output monitoring, a certified conflict monitor, independent red-light enforcement or hardware safety interlocks. The software state machine is not a substitute for safety-rated signal control equipment.

### Emergency clearance is time-based

The Lane 4 emergency green phase ends after a fixed 10-second demonstration timeout. The system does not detect that the model ambulance has cleared the intersection. A second reader or exit sensor and a carefully designed maximum-time fallback are needed for a more complete demonstration.

### One RFID reader, one approach

The RC522 is located at Lane 4 only. The current code has a fixed Lane 4 emergency lane constant. Other approaches cannot request RFID preemption without a redesign.

## 3. Sensing limitations

### IR sensing

One IR sensor per lane registers activation edges, not continuous queue length. Closely following vehicles, stopped vehicles, alignment, ambient light, dust and module characteristics can affect counts. Use “IR detection-event count” rather than “accurate vehicle queue length” unless tested.

### RC522 sensing range

RC522/MFRC522 is a close-range 13.56 MHz reader. In this model it should be treated as a tag reader requiring close presentation. It is not suitable for identifying a moving ambulance from several metres away. A real approach-detection system would require a suitable longer-range RFID technology and a complete RF/system design.

## 4. Security limitations

### RFID UID is not a secret credential

A UID allow-list can demonstrate authorization logic, but UID-only checking does not prove the identity of a vehicle. Some tags can be cloned or emulated. A real system requires cryptographic tag/device authentication and protected key management.

### Transmitter is trusted

The current receiver checks the configured transmitter MAC, encrypted ESP-NOW peer and packet fields. The transmitter performs the UID allow-list check. The main controller does not independently authenticate the UID with a second credential store. Compromise of the transmitter therefore compromises the emergency-request trust boundary.

### Replay protection is basic

The main firmware remembers only the last accepted event ID. A robust system should use a persistent or bounded recent-event cache, sequence numbers and freshness checks.

### Static demo keys

The firmware contains demonstration PMK/LMK arrays. Replace them with random 16-byte keys and keep them private. Never use the published examples as production keys.

### Wi-Fi and Blynk credentials

The uploaded previously shared source sketch contained real credentials. The public repository copy has those values replaced with placeholders. Rotate any previously exposed Wi-Fi password and Blynk token before reuse. Never commit credentials, real encryption keys or private UID lists.

## 5. Communication availability

Blynk is not in the emergency message path, but the current code uses a shared local Wi-Fi access point to get both ESP32 boards onto the same Wi-Fi channel. The distinction is:

- Blynk/cloud outage with local AP still up: local control and ESP-NOW can continue; cloud dashboard/manual control is unavailable.
- Local AP outage: local main-controller modes continue, but the current ESP-NOW emergency link is unavailable.

A future AP-independent fixed-channel ESP-NOW setup could remove this particular AP dependency, but would require explicit channel configuration and testing on both boards.

## 6. Known software limitations in the checked-in current firmware

1. Emergency queue is a count, not a full FIFO of per-event records.
2. Only the last accepted event ID is retained for duplicate detection.
3. Queue-full rejection is acknowledged negatively; the transmitter clears the pending event after any matching ACK, including a negative ACK.
4. The transmitter pauses heartbeat while waiting for an emergency ACK. A prolonged pending request can make Blynk V15 show Offline even while the node is powered and retrying.
5. Manual mode can hold a lane green indefinitely until released.
6. A manual request can remain queued during emergency service; the latest ON selection wins.
7. No priority aging/fairness policy prevents density requests from repeatedly delaying normal cycle service.
8. The current firmware and wiring have not yet been verified on the target physical hardware in this documentation package. Follow the test plan and record the actual software versions.

## 7. Safe demonstration checklist

- Use LEDs and a tabletop model only.
- Use low-voltage regulated supplies.
- Confirm RC522 is on 3.3 V and all ESP32 input pins stay within allowed logic levels.
- Test one subsystem at a time.
- Keep hands clear of exposed wiring while powered.
- Do not connect this prototype to mains-powered traffic equipment.
- Demonstrate emergency preemption only after validating the transition sequence and confirming no two model approaches show Green simultaneously.

## 8. Responsible release language

Recommended wording: “A tabletop prototype demonstrating RFID-triggered emergency preemption using two ESP32 nodes and ESP-NOW.”

Avoid unsupported wording such as “road-ready”, “guaranteed ambulance priority”, “real-time city traffic control”, or “95% accurate” unless separately validated with a documented test method and suitable evidence.
