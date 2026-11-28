# 11 — Project History and Evidence

## 1. Original course project

The baseline prototype was documented as **“IOT Based Smart Traffic System”** for RUET Department of Electrical & Electronic Engineering, course EEE 3100 — Electronics Shop Practice.

The course report records:

- Project assignment date: 21 April 2026.
- Report submission date: 14 June 2026.
- Baseline hardware cost in the report: BDT 1,439.
- One ESP32 main controller.
- Four IR sensors, 12 LEDs, breadboard/prototype wiring and Blynk IoT dashboard.
- Four-lane signal control, IR detection-event counting and manual Blynk operation.

The baseline report and original source are the basis for the V1 firmware in `firmware/legacy_v1/`. Credentials have been replaced with placeholders in the repository copy. The original class report is not copied into this public kit because it contains student identifiers; its technical design information is summarized here.

## 2. Version progression

| Version | Main additions | Status description |
|---|---|---|
| V1 — baseline | Single ESP32, 4 IR sensors, 12 LEDs, Blynk manual control and density preemption | Original course prototype |
| V2 — RFID/ESP-NOW extension | Separate RFID ESP32, RC522 at Lane 4, ESP-NOW message/ACK, emergency-over-manual priority, expanded Blynk telemetry | Firmware/documentation integration package; physical verification still required |

## 3. Baseline hardware map

| Component | Count |
|---|---:|
| ESP32 | 1 |
| IR sensor | 4 |
| Red LED | 4 |
| Yellow LED | 4 |
| Green LED | 4 |
| Total traffic LEDs | 12 |

The V2 package adds one ESP32, one RC522 reader and compatible RFID cards/tags. The current course-report cost total does not include those added components.

## 4. Reported performance figures and their status

The EEE3100 report includes the following values:

| Figure in the original report | How it is treated in this repository |
|---|---|
| Average waiting time: 40 seconds (traditional) vs 20 seconds (proposed) | Report-stated result; raw trial data and measurement protocol are not included in the supplied report |
| Waiting time reduction: about 50% | Derived from the two report-stated values; not independently reproduced here |
| Vehicle detection accuracy: above 95% | Report-stated value; sample size, ground-truth method and confusion counts are not provided in the supplied material |
| Signal adaptability: 95%; overall efficiency: 90% | Report-stated values; operational definitions and raw data are not supplied |
| Cloud synchronization latency: less than 1.5 seconds | Report-stated value; raw timestamp logs and test conditions are not supplied |

These numbers must not be presented as independently verified benchmarks for the current GitHub V2 release. To publish measured performance, run the controlled tests in [Testing and Validation](08-testing-and-validation.md) and include raw data and a reproducible method.

## 5. Important report-to-code differences

The original report and actual supplied baseline firmware are not identical in every implementation detail. For example:

- The report's conclusion describes adaptive green intervals bounded by 10–45 seconds, while the supplied V1 firmware constants set normal green and yellow intervals to 5 seconds each.
- The report describes vehicle density in broad terms, whereas the supplied code increments a counter on a debounced active-low IR activation edge. One sensor per lane does not directly measure the full queue length.
- The V2 firmware uses 5-second normal/density green, 5-second yellow, 2-second all-red clearance and 10-second emergency green demonstration settings.

For reproducibility, the checked-in source code and its constants should be treated as the implementation reference. Historical report claims are kept separate from measured V2 test results.

## 6. What counts as evidence

Strong evidence for a project portfolio includes:

1. Full prototype photographs with clearly visible four-lane signals.
2. A close-up of the main controller and IR sensors.
3. A close-up of the RC522/second ESP32 transmitter.
4. Serial logs showing UID detection, authorization, ESP-NOW transmission, ACK and main-controller emergency activation.
5. A video showing the signal transition and recovery to the pending/normal mode.
6. A test matrix with dates, firmware commit, software versions and pass/fail results.
7. Raw measurements for any quantitative performance claim.

Do not use illustrative diagrams or code-source descriptions as substitutes for actual hardware test evidence.
