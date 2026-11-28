# 02 — System Architecture

## 1. High-level architecture

The upgraded design separates the lane-side RFID reader from the traffic controller. The main ESP32 remains responsible for all four traffic signals, IR input processing and Blynk. A second ESP32 operates the RC522 reader and sends emergency events to the main ESP32 using ESP-NOW.

```mermaid
flowchart TB
  subgraph L4[Lane 4 emergency approach]
    TAG[RFID tag on model vehicle]
    READER[RC522 / MFRC522]
    TX[RFID ESP32 transmitter]
    TAG --> READER --> TX
  end
  TX <-->|Encrypted ESP-NOW unicast| MAIN[Main ESP32 controller]
  SENSORS[IR sensors: L1 L2 L3 L4] --> MAIN
  MAIN --> LIGHTS[12 signal LEDs]
  MAIN <-->|Wi-Fi / Blynk cloud| DASH[Blynk dashboard]
```

## 2. Node responsibilities

### RFID transmitter node

- Initializes the RC522 using SPI.
- Reads a card/tag UID.
- Compares the UID against `AUTHORIZED_TAGS`.
- Assigns a vehicle type label (ambulance or fire service).
- Creates an emergency packet with Lane 4 as the approach.
- Sends the packet to the configured main-controller MAC using encrypted ESP-NOW unicast.
- Waits for an application ACK and retries the pending event at the configured interval.
- Sends a heartbeat when it is not waiting for an ACK.

### Main controller node

- Initializes the 12 LED outputs and four IR inputs.
- Connects to the local 2.4 GHz Wi-Fi access point.
- Initializes Blynk and ESP-NOW after Wi-Fi connection.
- Receives ESP-NOW packets in a lightweight callback and queues them for processing in `loop()`.
- Checks packet header, sender MAC, event type, Lane 4 identifier and basic field ranges.
- Acknowledges emergency requests and keeps a pending emergency request count.
- Runs the signal state machine and arbitrates the four priority levels.
- Sends lane states, counts, emergency information, link state and active mode to Blynk.

## 3. Data flow

```mermaid
sequenceDiagram
  participant Tag as RFID tag
  participant TX as RFID ESP32
  participant RX as Main ESP32
  participant Signal as Lane signal LEDs
  participant Cloud as Blynk
  Tag->>TX: UID presented to RC522
  TX->>TX: Compare UID with allow-list
  alt UID authorized
    TX->>RX: Encrypted ESP-NOW emergency packet
    RX->>RX: Validate sender and packet; queue request
    RX-->>TX: Application ACK (accepted/rejected)
    RX->>Signal: Yellow → all red → Lane 4 green
    RX->>Cloud: Emergency status and Lane 4 mode
  else UID not authorized
    TX->>TX: Reject locally; no emergency packet
  end
```

## 4. Network topology and channel dependency

The current code makes both ESP32 boards join the same 2.4 GHz access point. The peer records use channel `0`, meaning the current station channel is used when configured. This is a deliberate simplifying choice for the demonstration. Configure the router to use a stable channel and do not assume the link will work if the two boards are associated with different APs/channels.

The emergency packet is not sent through Blynk. However, because the current firmware depends on the shared AP to establish/synchronize the ESP-NOW channel, loss of the local AP interrupts the RFID wireless link. Internet/Blynk cloud loss is a different failure: if the local AP remains active, the direct ESP-NOW link can still operate.

## 5. Electrical separation

- RC522 SPI wiring is local to the RFID ESP32 only.
- The main ESP32 and RFID ESP32 exchange data wirelessly; no inter-board UART or GPIO wire is used.
- Each board needs a stable power source.
- RC522 must be powered from 3.3 V.
- Signal LED grounds and IR module grounds connect to the main-controller GND as required by their local circuit.

## 6. Startup behavior

1. Main controller configures traffic pins and starts in all-red clearance.
2. Main controller joins the local Wi-Fi AP.
3. Once connected, it initializes ESP-NOW and attempts Blynk connection periodically.
4. RFID transmitter initializes RC522 and joins the same AP.
5. Once associated, it initializes ESP-NOW and registers the main-controller peer.
6. RFID transmitter sends periodic heartbeat packets.
7. Main controller updates the RFID link status based on the heartbeat timeout.

## 7. Degraded operation

| Failure | Expected behavior from current source |
|---|---|
| Blynk cloud unavailable, local Wi-Fi AP still connected | Local traffic logic and ESP-NOW can continue; dashboard/manual cloud control is unavailable |
| RFID transmitter powered off | Main controller continues local manual/density/normal control; Blynk link status eventually shows Offline |
| Local Wi-Fi AP unavailable | Local main-controller logic continues, but current ESP-NOW link is not available; Blynk also unavailable |
| RC522/tag read failure | No emergency packet is created |
| Unknown RFID UID | Transmitter rejects it locally |
| ESP-NOW packet invalid or wrong source | Main controller drops it without creating an emergency request |

## 8. Architecture growth

To expand to more emergency approaches, add one RFID transmitter node per approach (or another appropriate reader/network design), use unique lane IDs, and replace the single emergency-lane constant with validated per-node lane configuration. A proper multi-node implementation also needs per-node keys, event queues, arbitration between simultaneous emergencies, and collision/conflict rules. Those capabilities are not implemented in this version.
