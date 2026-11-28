# IoT-Based Smart Traffic Management System

**A four-lane ESP32 traffic-signal prototype with IR-based vehicle-event counting, Blynk monitoring/manual control, and RFID emergency-vehicle preemption over ESP-NOW.**

> **Prototype and research project only.** This repository is not a certified road-traffic controller and must not be connected to public-road signals or used to direct real traffic. The emergency phase currently uses a demonstration timeout, not verified vehicle-clearance detection.

## At a glance

| Item | Current implementation |
|---|---|
| Traffic intersection | Four-lane tabletop prototype |
| Main controller | ESP32 DevKit / ESP32-WROOM family (board-specific pinout must be checked) |
| Vehicle sensing | One active-low IR sensor per lane; edge-event counting |
| Signal outputs | 12 LEDs: red, yellow and green for each lane |
| IoT interface | Blynk dashboard for lane status, counts and manual override |
| Emergency detection | RC522 / MFRC522 13.56 MHz RFID reader at Lane 4 |
| Wireless link | Encrypted unicast ESP-NOW between two ESP32 boards |
| Priority order | RFID emergency → manual operator request → IR density request → normal cycle |
| Firmware | Arduino C++ sketches; main controller and RFID transmitter are separate programs |

## What it does

- Cycles four traffic approaches in a normal sequential mode.
- Counts debounced IR sensor activation edges while a lane is red; a count threshold can request a density-priority green phase.
- Exposes lane status, counts and four manual lane switches through Blynk.
- Reads an RFID tag at Lane 4, checks its UID against an allow-list on a second ESP32, and sends an emergency request to the main controller using encrypted ESP-NOW unicast.
- Applies a four-level request hierarchy and transitions through yellow and all-red phases before changing the active lane.
- Shows emergency state and RFID-node heartbeat status on additional Blynk datastreams.

## System architecture

```mermaid
flowchart TB
    subgraph L4[Lane 4 RFID approach]
        TAG[Authorized RFID tag]
        RC522[RC522 reader]
        TX[RFID ESP32 transmitter]
        TAG --> RC522 --> TX
    end
    TX <-->|Encrypted ESP-NOW| MAIN[Main ESP32 traffic controller]
    IR[4 IR sensors] --> MAIN
    MAIN --> LED[12 traffic LEDs]
    MAIN <-->|Wi-Fi / Blynk cloud| APP[Blynk dashboard]
```

The current firmware makes both ESP32 boards join the same 2.4 GHz Wi-Fi access point so they operate on the same channel. The emergency message itself travels directly between the boards via ESP-NOW; it does not pass through Blynk. If internet/Blynk is unavailable but the local access point remains operational, local control and ESP-NOW may continue. If the local access point is lost, the current ESP-NOW setup is also unavailable, although the main controller's local IR/manual/normal logic continues.

## Repository map

```text
.
├── README.md
├── firmware/
│   ├── legacy_v1/
│   │   └── Smart_Traffic_System_V1.ino
│   └── v2/
│       ├── main_controller/
│       │   └── Main_Traffic_Controller_RFID_ESP_NOW.ino
│       ├── rfid_transmitter/
│       │   └── RFID_Transmitter_RC522_ESP_NOW.ino
│       └── SETUP_NOTES.md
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
│   ├── 11-project-history-and-evidence.md
│   ├── 12-roadmap-and-cv-description.md
│   └── references.md
├── CONTRIBUTING.md
├── CHANGELOG.md
├── LICENSE_STATUS.md
├── SECURITY.md
└── .gitignore
```

## Quick start

1. Read [Project Overview](docs/01-project-overview.md) and [System Architecture](docs/02-system-architecture.md).
2. Wire the existing main ESP32 and the separate RC522 transmitter using [Hardware and Wiring](docs/03-hardware-and-wiring.md).
3. Install the required Arduino libraries and configure credentials/MAC addresses using [Software Setup and Upload](docs/04-software-setup-and-upload.md).
4. Upload the main-controller sketch, then the RFID-transmitter sketch, and complete the two-way MAC-address configuration described in the setup guide.
5. Replace the sample RFID UIDs with the UIDs read from your own tags.
6. Configure Blynk V0–V16 using [Blynk Dashboard](docs/07-blynk-dashboard.md).
7. Test one subsystem at a time using [Testing and Validation](docs/08-testing-and-validation.md).

## Documentation index

| Document | Contents |
|---|---|
| [01 — Project Overview](docs/01-project-overview.md) | Purpose, scope, features, requirements and terminology |
| [02 — System Architecture](docs/02-system-architecture.md) | Hardware blocks, data flow and deployment topology |
| [03 — Hardware and Wiring](docs/03-hardware-and-wiring.md) | BOM, pin maps, RC522 SPI wiring, power and assembly |
| [04 — Software Setup and Upload](docs/04-software-setup-and-upload.md) | Arduino IDE, board package, libraries, secrets, MAC setup and upload order |
| [05 — Control Logic](docs/05-control-logic.md) | Priority arbitration, signal-state machine, timings and edge cases |
| [06 — ESP-NOW Protocol](docs/06-esp-now-protocol.md) | Packet structure, ACK/retry, heartbeat, channel and security model |
| [07 — Blynk Dashboard](docs/07-blynk-dashboard.md) | Virtual pins, widget types and monitoring semantics |
| [08 — Testing and Validation](docs/08-testing-and-validation.md) | Bench test plan, pass criteria and evidence log template |
| [09 — Troubleshooting](docs/09-troubleshooting.md) | Common hardware, RFID, Wi-Fi, ESP-NOW and Blynk failures |
| [10 — Safety, Limitations and Security](docs/10-safety-limitations-and-security.md) | Prototype limits, fail-safe concerns and credential handling |
| [11 — Project History and Evidence](docs/11-project-history-and-evidence.md) | Original EEE3100 prototype, reported results and evidence caveats |
| [12 — Roadmap and CV Description](docs/12-roadmap-and-cv-description.md) | Future work, portfolio summary and CV wording |
| [References](docs/references.md) | Technical documentation and library sources |

## Important implementation notes

- The main-controller sketch is written for the Arduino-ESP32 **3.x** callback API. The exact board package and library versions used for final hardware verification should be recorded in the validation log.
- The RC522 is a close-range reader intended here for a tabletop demonstration. It is not suitable for detecting a moving ambulance from several metres away.
- The RFID allow-list is checked on the transmitter. The receiver additionally checks the configured sender MAC, encrypted peer transport, packet structure and Lane 4 identifier. UID allow-listing alone is not strong vehicle authentication.
- The main firmware uses a maximum queue counter for emergency requests; it does not retain a complete per-event FIFO history. See the protocol and limitations documents.
- No public-road safety certification or measured field performance is claimed.

## Baseline project and upgraded version

The original course prototype used one ESP32, four IR sensors, 12 LEDs and Blynk. Version 2 adds a second ESP32 with an RC522 reader at Lane 4 and encrypted ESP-NOW request/acknowledgement messaging. The baseline sketch is included under `firmware/legacy_v1/` with Wi-Fi and Blynk credentials replaced by placeholders.

## Maintainer

Repository documentation and V2 integration package maintained by **Kallol Kumar Roy**. The original EEE3100 prototype was developed as a group course project; update the team acknowledgements and contributor credits before public release if all contributors have agreed to be named.

## License

No reuse license has been selected for this repository yet. See [LICENSE_STATUS.md](LICENSE_STATUS.md). Public visibility on GitHub does not itself grant permission to reuse the project code or documentation.
