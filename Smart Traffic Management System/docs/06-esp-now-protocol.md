# 06 — ESP-NOW Protocol and Communication

## 1. Communication model

The RFID transmitter sends encrypted unicast packets to the main controller's station MAC address. The main controller sends an application-level ACK to the transmitter. The transmitter also sends a heartbeat periodically when it is not waiting for an emergency ACK.

The current firmware uses the ESP-IDF ESP-NOW API exposed through the Arduino-ESP32 3.x framework. The receiver callback performs minimal work: it checks the source address and packet length, copies the packet into a ring buffer, and leaves application processing to `loop()`.

## 2. Shared channel setup

Both boards join the same 2.4 GHz Wi-Fi AP. The peer channel is configured as `0`, which uses the current station channel. This is the simplest configuration for this prototype, but the AP must remain stable and both boards must remain on the same channel.

ESP-NOW can also be operated without an AP by explicitly configuring both devices to the same fixed channel. That alternative is not the current checked-in implementation.

## 3. Packet format

Both sketches define the same packed structure:

| Field | Type | Size | Meaning |
|---|---|---:|---|
| `magic` | `uint32_t` | 4 bytes | Protocol identifier (`STM2`) |
| `version` | `uint8_t` | 1 byte | Packet format version (currently 1) |
| `type` | `uint8_t` | 1 byte | Heartbeat, emergency or ACK |
| `laneId` | `uint8_t` | 1 byte | Zero-based lane; Lane 4 = 3 |
| `vehicleType` | `uint8_t` | 1 byte | Unknown, ambulance or fire service |
| `eventId` | `uint32_t` | 4 bytes | Identifies an emergency event |
| `uidLen` | `uint8_t` | 1 byte | Number of UID bytes |
| `uid` | `uint8_t[10]` | 10 bytes | UID bytes read by RC522 |
| `status` | `uint8_t` | 1 byte | ACK status: 1 accepted, 0 rejected |

The packed structure is 24 bytes in the current source. Both sketches must use the same field order, types, packing and protocol version.

## 4. Message types

| Constant | Value | Direction | Purpose |
|---|---:|---|---|
| `MSG_HEARTBEAT` | 1 | RFID node → main | Report that the RFID node is alive |
| `MSG_EMERGENCY` | 2 | RFID node → main | Request Lane 4 emergency service |
| `MSG_ACK` | 3 | Main → RFID node | Confirm acceptance or rejection of an event |

## 5. Emergency message sequence

```mermaid
sequenceDiagram
  participant TX as RFID transmitter
  participant RX as Main controller
  TX->>RX: MSG_EMERGENCY (eventId)
  RX->>RX: Validate packet and queue capacity
  alt Accepted or duplicate retry
    RX-->>TX: MSG_ACK status=1
  else Invalid or queue full
    RX-->>TX: MSG_ACK status=0
  end
```

The transmitter retries the same pending event at approximately 600 ms intervals while it is waiting for an ACK. Once it receives either an accepted or rejected application ACK for the matching event ID, it clears its pending state. A rejected event is therefore not retried indefinitely by the current code.

## 6. Duplicate handling

The receiver stores `lastAcceptedEventId`. A packet with the same event ID is treated as a duplicate and acknowledged again without incrementing the queue counter. This is intended to handle a repeated transmission when the original ACK was lost.

Current limitation: only the most recently accepted event ID is remembered. A production design should use a bounded recent-event cache or sequence-number window so that delayed/replayed duplicates remain detectable after later events arrive.

## 7. Queue behavior

- `MAX_QUEUED_EMERGENCIES` is 5.
- `emergencyQueueCount` represents the number of pending Lane 4 requests.
- The controller does not store a full independent event record for every queued request.
- Vehicle label metadata is kept in shared “last event” variables; queued events of different vehicle types are not independently represented.
- When the queue is full, the main controller sends a negative ACK. The transmitter clears its pending event after that rejection.

These behaviors are acceptable as documented prototype simplifications, not as a guaranteed emergency dispatch system.

## 8. Heartbeat and link status

- The RFID transmitter attempts to send a heartbeat every 3 seconds when not waiting for an emergency ACK.
- The main controller considers the RFID node online if a heartbeat has arrived within the last 10 seconds.
- Blynk V15 displays `ONLINE` or `OFFLINE`.

Current limitation: heartbeat transmission pauses while the transmitter is waiting for an emergency ACK. If an event remains unacknowledged for longer than the 10-second timeout, the dashboard may show Offline even though the transmitter is powered and retrying. A future revision should send heartbeat independently or report a separate “request pending” status.

## 9. Peer filtering and encryption

The code configures:

- A PMK using `esp_now_set_pmk()`.
- A 16-byte LMK for the encrypted unicast peer.
- The peer MAC address in the sender/receiver configuration.
- `WIFI_IF_STA` as the peer interface.
- `encrypt = true` for the peer.

The receiver also compares the incoming source MAC with the configured RFID transmitter MAC. The transmitter checks the main controller MAC before accepting ACK messages.

**Key management:** The checked-in 16-byte values are example keys. Replace them with independently generated secret values before running your own installation. The matching PMK/LMK bytes must be configured on both devices. Do not publish real keys.

## 10. Trust boundary

The transmitter performs RFID UID allow-list verification. The receiver trusts an encrypted message from the configured RFID transmitter after checking packet structure and field ranges. The receiver does not independently compare the UID against its own allow-list in the current source. This means the RFID transmitter is part of the trusted security boundary.

UID-only allow-listing is not cryptographic authentication of an emergency vehicle. For any real deployment, use a stronger credential/protocol, secure key provisioning, replay protection and a certified vehicle-side device.

## 11. Protocol changes

If packet fields change, update both sketches together and increment `ESPNOW_VERSION`. Consider adding explicit message length, request timestamp/sequence, reader ID, lane configuration, stronger replay tracking, and an event-level queue. Do not silently change the packed structure on only one board.
