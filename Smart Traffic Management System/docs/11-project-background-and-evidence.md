# 11 — Project Background, Course Context and Evidence

## 1. Course-project context

The supplied course report is titled **“IOT Based Smart Traffic System”** and was prepared for **EEE 3100 — Electronics Shop Practice**, Department of Electrical & Electronic Engineering, Rajshahi University of Engineering & Technology. The report records an assignment date of 21 April 2026 and submission date of 14 June 2026.

The project was independently developed by **Kallol Kumar Roy**. The listed project financing was self-funded, and the reported cost of the original hardware build was BDT 1,439. The current repository presents the original four-lane prototype and its subsequent RFID/ESP-NOW enhancement as one continuous individual project.

## 2. Original design basis retained in the integrated system

The course report describes a four-lane traffic-control model built around one ESP32, four IR sensors, twelve traffic LEDs and a Blynk dashboard. It includes lane-status monitoring, manual lane control and density-based signal selection. The integrated repository retains these functions and adds the Lane 4 RFID emergency-request path using a second ESP32 and ESP-NOW. This is one consolidated project description; the original course design is documented as its engineering background, not as a separate downloadable project.

### Original hardware list and reported cost

| Component in course report | Quantity | Reported total (BDT) |
|---|---:|---:|
| ESP32 | 1 | 540 |
| IR sensor | 4 | 240 |
| LEDs | 12 | 24 |
| Connecting wire | 50 | 100 |
| Vero board | 1 | 30 |
| Breadboard | 2 | 220 |
| PVC board | 1 | 60 |
| Tape | 1 | 25 |
| Glue gun | 1 | 200 |
| **Total** |  | **1,439** |

This is the cost recorded for the original course-project hardware list. It excludes the additional RFID ESP32, RC522 reader and RFID tags, and is not a current market quotation or the total cost of the complete integrated system.

### Main ESP32 pin mapping recorded in the report

| Signal | Lane 1 | Lane 2 | Lane 3 | Lane 4 |
|---|---:|---:|---:|---:|
| Green LED | GPIO 2 | GPIO 5 | GPIO 18 | GPIO 19 |
| Yellow LED | GPIO 21 | GPIO 22 | GPIO 23 | GPIO 25 |
| Red LED | GPIO 32 | GPIO 33 | GPIO 27 | GPIO 26 |
| IR sensor output | GPIO 13 | GPIO 12 | GPIO 14 | GPIO 15 |

Use the detailed [Hardware and Wiring](03-hardware-and-wiring.md) guide and confirm the actual board wiring before powering the circuit.

## 3. Blynk datastreams retained and extended

| Virtual pin | Function |
|---|---|
| V0–V3 | Lane 1–4 signal status |
| V4–V7 | Lane 1–4 manual controls |
| V8–V11 | Lane 1–4 IR detection-event counts |
| V12 | Emergency status |
| V13 | Emergency lane |
| V14 | Emergency vehicle label |
| V15 | RFID node link status |
| V16 | Active control mode |

The first twelve datastreams are recorded in the original course report. V12–V16 are added for the integrated emergency subsystem.

## 4. Performance figures stated in the course report

The supplied report states the following values. The raw trial data, sample sizes, ground-truth method and measurement protocol needed to independently reproduce these values were not included in the supplied report. Therefore, they are recorded here as **report-stated figures**, not as verified results of the integrated system.

| Report-stated parameter | Value in report | Evidence status in this repository |
|---|---|---|
| Average waiting time | Traditional: 40 s; proposed: 20 s | Report-stated; raw trial data not supplied |
| Waiting-time reduction | Approximately 50% | Arithmetic derived from report-stated values; not independently reproduced |
| Vehicle detection accuracy | Above 95% | Report-stated; no sample size or confusion matrix supplied |
| Traffic awareness | 95% | Report-stated; metric definition/data not supplied |
| Emergency handling | 95% | Report-stated; metric definition/data not supplied |
| Signal adaptability | 95% | Report-stated; metric definition/data not supplied |
| Overall efficiency | 90% | Report-stated; metric definition/data not supplied |
| Cloud synchronization latency | Less than 1.5 s | Report-stated; timestamp logs/test conditions not supplied |

Do not put these values in a CV, abstract or GitHub badge as independently validated achievements. To establish a result, publish the test method, trial count, raw anonymized data, calculation and environmental conditions.

## 5. Implementation details that must be described accurately

- One IR sensor per lane records detection events; it does not directly measure a complete queue length. In this implementation, the event count is used as a simple lane-demand proxy.
- The supplied course report discusses adaptive green-time ranges, but the integrated firmware uses fixed prototype timing constants documented in [Control Logic](05-control-logic.md). The code is the reference for the current implementation.
- The RC522 is a short-range reader for tabletop demonstrations. It does not detect a moving ambulance several metres away.
- The emergency green interval is a 10-second demonstration timeout. It does not confirm vehicle clearance.
- The complete integrated hardware has to be tested on the actual boards before it can be described as fully validated.

## 6. Evidence to add before using the repository in an academic application

1. Photograph of the complete four-lane prototype.
2. Clear photographs of the main ESP32, IR sensors and signal LEDs.
3. Photograph of the second ESP32 and RC522 reader at Lane 4.
4. Serial logs showing tag UID detection, authorization decision, ESP-NOW transmission, ACK and main-controller reception.
5. A continuous video showing RFID detection, signal transition, emergency green and safe return to normal operation.
6. Completed test matrix with dates, firmware commit, board model and software/library versions.
7. Raw measurement data for any performance claim.

Do not present illustrative diagrams, source-code inspection or untested expected behaviour as physical test evidence.
