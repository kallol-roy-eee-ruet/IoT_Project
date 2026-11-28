# IoT-Based Smart Traffic Management System with RFID Emergency Vehicle Preemption

A four-lane embedded traffic-signal prototype combining IR-based vehicle-event sensing, Blynk remote monitoring/manual control, and RFID-triggered emergency preemption through encrypted ESP-NOW communication.

> **Educational prototype only.** This system is not a certified road-traffic controller and must never be connected to public-road signals or used to direct real traffic. Its emergency green phase currently ends using a demonstration timeout; the system does not confirm that a vehicle has cleared the intersection.

## Project at a glance

| Item | Integrated system design |
|---|---|
| Intersection model | Four approaches / lanes |
| Main controller | ESP32 development board |
| Vehicle sensing | One active-low IR sensor input per lane; debounced detection-event counting |
| Signal outputs | 12 LEDs: 4 red, 4 yellow, 4 green |
| IoT interface | Blynk monitoring and manual lane selection |
| Emergency identification | RC522 / MFRC522 13.56 MHz RFID reader at Lane 4 |
| Wireless link | Encrypted unicast ESP-NOW between two ESP32 boards |
| Priority order | RFID emergency → manual operator request → IR density request → normal sequential cycle |
| Firmware | Two independent Arduino C++ sketches |

## Project overview

The system was developed as an Electronics Shop Practice course project in the Department of Electrical & Electronic Engineering, Rajshahi University of Engineering & Technology. The original design established four-lane signal control using one ESP32, four IR sensors, twelve LEDs and a Blynk dashboard. The integrated system documented in this repository retains those functions and incorporates a dedicated RFID/ESP-NOW emergency-request subsystem. It is presented as one complete system, not as separate project versions.

The main ESP32 reads the four IR sensors, controls the traffic LEDs, arbitrates signal priorities and communicates with Blynk. A second ESP32 is connected to an RC522 reader located at Lane 4. When an authorized RFID tag is detected, the RFID node sends an encrypted ESP-NOW emergency request directly to the main controller. The emergency request does not travel through Blynk/cloud.

## Main features

- Four-lane traffic signal sequencing: Lane 1 → Lane 2 → Lane 3 → Lane 4.
- IR-based vehicle detection-event counting for each lane. A count threshold of two events on a red lane can request density service.
- Blynk dashboard for lane status, event counts and manual lane selection.
- RC522 RFID tag identification at Lane 4 using a locally configured UID allow-list.
- Separate RFID ESP32 node and encrypted ESP-NOW request/acknowledgement communication.
- Four-level arbitration: emergency RFID, manual, density and normal operation.
- Yellow and all-red transition phases before changing the served lane.
- Blynk telemetry for emergency state, requested lane, vehicle label, RFID-node link and active control mode.

## System architecture

```mermaid
flowchart TB
  subgraph E[Lane 4 emergency approach]
    TAG[Authorized RFID tag] --> RC[RC522 reader] --> TX[RFID ESP32 node]
  end
  TX <-->|Encrypted ESP-NOW| MAIN[Main ESP32 controller]
  IR[Four IR sensors] --> MAIN
  MAIN --> SIG[12 traffic LEDs]
  MAIN <-->|Wi-Fi / Blynk| APP[Blynk dashboard]
```

Both ESP32 boards currently join the same 2.4 GHz Wi-Fi access point so they use the same channel for ESP-NOW. The emergency message is sent directly between the boards; it is not routed through the Blynk cloud. In the current implementation, loss of the local access point also interrupts the ESP-NOW link.

## Repository structure

```text
.
├── README.md
├── firmware/
│   ├── main_controller/
│   │   └── Smart_Traffic_Main_Controller.ino
│   ├── rfid_transmitter/
│   │   └── Smart_Traffic_RFID_Node.ino
│   └── SETUP_AND_CONFIGURATION.md
├── docs/
│   ├── 01-project-overview.md
│   ├── 02-system-architecture.md
│   ├── 03-hardware-and-wiring.md
│   ├── 04-software-setup-and-upload.md
│   ├── 05-control-logic.md
│   ├── 06-esp-now-protocol.md
│   ├── 07-blynk-dashboard.md
│   ├── 08-testing-and-validation.md
│   ├── 09-troubleshooting.md
│   ├── 10-safety-limitations-and-security.md
│   ├── 11-project-background-and-evidence.md
│   ├── 12-roadmap-and-cv-description.md
│   └── references.md
├── assets/
├── CONTRIBUTING.md
├── CHANGELOG.md
├── LICENSE_STATUS.md
├── SECURITY.md
└── .gitignore
```

## Documentation guide

| Document | What it contains |
|---|---|
| [Project overview](docs/01-project-overview.md) | Problem, objectives, scope, features and assumptions |
| [System architecture](docs/02-system-architecture.md) | Hardware blocks, communication paths and data flow |
| [Hardware and wiring](docs/03-hardware-and-wiring.md) | Bill of materials, GPIO mapping, RC522 SPI wiring and power notes |
| [Software setup and upload](docs/04-software-setup-and-upload.md) | Arduino IDE, libraries, credentials, MAC setup and upload order |
| [Control logic](docs/05-control-logic.md) | Priority hierarchy, signal states, timing and edge cases |
| [ESP-NOW protocol](docs/06-esp-now-protocol.md) | Packet flow, peer setup, ACK/retry, heartbeat and channel requirements |
| [Blynk dashboard](docs/07-blynk-dashboard.md) | Datastreams V0–V16 and dashboard configuration |
| [Testing and validation](docs/08-testing-and-validation.md) | Test cases, pass criteria and evidence log |
| [Troubleshooting](docs/09-troubleshooting.md) | Common wiring, RFID, Wi-Fi, ESP-NOW and Blynk problems |
| [Safety, limitations and security](docs/10-safety-limitations-and-security.md) | Prototype limitations, threat model and safe-use requirements |
| [Project background and evidence](docs/11-project-background-and-evidence.md) | Original course-project context, reported figures and evidence rules |
| [Roadmap and CV description](docs/12-roadmap-and-cv-description.md) | Future improvements and portfolio wording |
| [References](docs/references.md) | Official technical references and source materials |

## Quick start

1. Read the [Project Overview](docs/01-project-overview.md) and [System Architecture](docs/02-system-architecture.md).
2. Build the circuit using [Hardware and Wiring](docs/03-hardware-and-wiring.md).
3. Follow [Software Setup and Upload](docs/04-software-setup-and-upload.md) and `firmware/SETUP_AND_CONFIGURATION.md`.
4. Upload `Smart_Traffic_Main_Controller.ino` to the main ESP32 and `Smart_Traffic_RFID_Node.ino` to the RFID ESP32.
5. Replace sample UIDs, MAC addresses, Wi-Fi details, Blynk credentials and demo encryption keys locally. Never commit real secrets.
6. Configure Blynk datastreams V0–V16 using the [Blynk guide](docs/07-blynk-dashboard.md).
7. Execute the [test plan](docs/08-testing-and-validation.md) and record actual results before describing the physical system as verified.

## Current implementation parameters

| Parameter | Prototype setting |
|---|---:|
| Normal green | 5 s |
| Yellow transition | 5 s |
| All-red clearance | 2 s |
| Emergency green | 10 s demonstration timeout |
| Density request threshold | 2 detection events on a red lane |
| RFID location | Lane 4 |

These are prototype firmware settings, not certified traffic-engineering timings.

## Implementation and validation status

The repository contains the integrated firmware source and detailed reproduction instructions. Source-level review is not equivalent to a successful compile or physical test. The hardware validation checklist must be completed on the actual boards, with board/core/library versions and evidence recorded. No measured improvement, detection-accuracy percentage or public-road performance is claimed by this repository.

## Project authorship and contribution

This project was independently developed by **Kallol Kumar Roy**. The original four-lane traffic-management prototype and its subsequent RFID-based emergency-vehicle upgrade are presented here as one continuous, individually developed project. The repository consolidates the project background, current hardware design, firmware, configuration instructions, control logic, testing procedures and future development plan. Third-party libraries and referenced resources retain their respective licenses and attribution requirements.

## License

No reuse license has been selected. See [LICENSE_STATUS.md](LICENSE_STATUS.md). Public visibility does not automatically grant reuse permission.
