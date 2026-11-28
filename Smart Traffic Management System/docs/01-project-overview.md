# 01 — Project Overview

## 1. Project title

**IoT-Based Smart Traffic Management System with RFID Emergency Vehicle Preemption**

Short name: **Smart Traffic Management System**

## 2. Project summary

This project is a four-lane tabletop traffic-management prototype built around an ESP32. The system uses one IR sensor per lane to register vehicle-detection events, 12 LEDs to represent traffic signals, and a Blynk IoT dashboard for remote monitoring and manual lane requests. A dedicated emergency-identification subsystem uses a second ESP32 connected to an RC522 RFID reader at Lane 4. When a whitelisted RFID tag is read, the transmitter sends an encrypted ESP-NOW emergency request to the main controller. The main controller arbitrates that request above manual, density-based and normal traffic operation.

The design demonstrates embedded control, sensor interfacing, SPI, wireless device-to-device messaging, IoT monitoring and priority-based state-machine logic. It is an educational prototype, not a production traffic-control product.

## 3. Problem addressed

A fixed-time traffic light gives each approach a predetermined signal interval regardless of the current traffic demand. This can waste green time on a lightly occupied approach while another approach has a queue. A second challenge is giving a model emergency vehicle a higher-priority request without routing the emergency event through an internet/cloud service.

The prototype explores two complementary mechanisms:

- **Demand response:** IR detection events provide a simple lane-demand indicator.
- **Emergency preemption:** a local RFID reader and ESP-NOW link carry an authorized emergency request to the main controller.

## 4. Objectives

1. Demonstrate four-lane signal control using an ESP32.
2. Detect lane-level vehicle events using IR modules.
3. Provide Blynk monitoring and manual lane selection.
4. Add RFID-based emergency-vehicle identification at Lane 4.
5. Deliver the emergency request between two ESP32 boards using ESP-NOW.
6. Give emergency requests higher scheduling priority than manual, density and normal requests.
7. Use explicit yellow and all-red phases during signal changes.
8. Document setup and validation so another developer can reproduce the tabletop prototype.

## 5. Scope

### Included

- Four traffic approaches (Lane 1–Lane 4).
- One main ESP32 controller.
- Four active-low IR input assumptions, one per lane.
- Four red, four yellow and four green LEDs.
- Blynk status/count display and four manual switches.
- One separate RFID ESP32 transmitter.
- One RC522 reader at Lane 4.
- A local UID allow-list for ambulance and fire-service tag labels.
- Encrypted unicast ESP-NOW messaging with application-level ACK and periodic heartbeat.

### Not included in the documented system

- Real moving-vehicle long-range RFID detection.
- Actual vehicle passage confirmation through the intersection.
- Pedestrian signal phases or pedestrian detection.
- Camera-based vehicle detection/classification.
- Multi-intersection coordination.
- Certified conflict monitoring, redundant controllers or public-road deployment.
- A validated traffic-engineering timing plan.

## 6. Feature summary

| Feature | Implementation | Current status |
|---|---|---|
| Four-lane LED signals | 12 LEDs controlled by main ESP32 | Implemented in source; hardware retest required |
| IR demand indication | Debounced low-going edge count on red lanes | Implemented in source; count is a proxy, not verified queue length |
| Normal sequence | L1 → L2 → L3 → L4 | Implemented in source |
| Manual request | Blynk V4–V7; most recent ON selection wins | Implemented in source |
| Density preemption | Red-lane count reaches 2 | Implemented in source |
| RFID emergency request | RC522 at Lane 4, UID allow-list | Implemented in source; actual UID setup required |
| ESP-NOW link | Encrypted unicast with ACK and heartbeat | Implemented in source; hardware test required |
| Blynk emergency telemetry | V12–V16 | Implemented in source; datastream setup required |

## 7. Main design assumptions

- The main board is an ESP32 DevKit with the GPIO mapping listed in the hardware guide. Confirm the exact board and pin labels before wiring.
- The IR modules produce an active-low detection output. If the module is active-high, the input logic must be changed.
- The main and RFID ESP32 boards join the same 2.4 GHz access point to synchronize their Wi-Fi channel for the current ESP-NOW implementation.
- The RFID node is fixed to Lane 4; the packet lane identifier is zero-based `3`.
- The sample UID strings and sample encryption keys in the firmware are placeholders/demo values and must be replaced.
- The emergency green interval is currently a fixed 10-second demonstration timeout.

## 8. Terminology

| Term | Meaning in this project |
|---|---|
| Lane | One of the four model approaches |
| Emergency event | Authorized RFID identification message requesting Lane 4 priority |
| RFID transmitter | Second ESP32 + RC522 node |
| Main controller | ESP32 that controls all 12 signal LEDs and Blynk |
| Density request | Request created when a red lane's IR event count reaches the configured threshold |
| Preemption | Temporary service of a higher-priority request before the ordinary cycle |
| All-red clearance | Prototype interval during which all four lanes are Red |
| UID allow-list | Set of RFID tag UIDs accepted by the transmitter firmware |

## 9. Safety statement

The prototype uses LEDs and a tabletop model. Its timing values, single-reader arrangement, UID-only tag check, and lack of vehicle-clearance sensing are not suitable for real traffic infrastructure. Read [Safety, Limitations and Security](10-safety-limitations-and-security.md) before building or demonstrating the system.
