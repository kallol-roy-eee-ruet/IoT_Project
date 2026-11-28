/*
  SMART TRAFFIC MANAGEMENT SYSTEM 2.0
  Main controller: ESP32 + Blynk + 4 IR sensors + 12 LEDs + ESP-NOW receiver

  PRIORITY (highest to lowest):
    1. RFID Emergency Vehicle (fixed approach: LANE 4)
    2. Manual operator override (Blynk V4-V7; one lane at a time)
    3. IR density preemption (red lane vehicleCount >= 2)
    4. Normal sequential cycle (L1 -> L2 -> L3 -> L4)

  IMPORTANT:
  - Written for Arduino-ESP32 core 3.x (ESP-NOW receive callback API).
  - Replace Wi-Fi/Blynk placeholders and both MAC addresses before upload.
  - The transmitter and receiver must use the SAME PMK and LMK bytes.
  - Both ESP32s join the SAME 2.4 GHz Wi-Fi AP so they use the same channel.
  - Prototype only. This is not certified for public-road traffic control.
*/

#define BLYNK_TEMPLATE_ID   "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "IoT-Based Smart Traffic Management System"
#define BLYNK_AUTH_TOKEN    "YOUR_NEW_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <string.h>

// ---------------------- USER CONFIGURATION ----------------------
const char* WIFI_SSID     = "YOUR_2G_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Replace with the RFID TRANSMITTER ESP32's STA MAC address.
// It is printed in the transmitter Serial Monitor after Wi-Fi connects.
uint8_t RFID_TX_MAC[6] = {0x24, 0x6F, 0x28, 0xAA, 0xBB, 0xCC};

// These are demonstration keys only. Replace with your own random 16-byte
// values, and keep the exact same bytes in BOTH sketches.
static const uint8_t ESPNOW_PMK[16] = {
  0x53, 0x54, 0x4D, 0x32, 0x50, 0x4D, 0x4B, 0x21,
  0x32, 0x30, 0x32, 0x36, 0x21, 0x21, 0x21, 0x21
};
static const uint8_t ESPNOW_LMK[16] = {
  0x53, 0x54, 0x4D, 0x32, 0x4C, 0x4D, 0x4B, 0x21,
  0x4C, 0x41, 0x4E, 0x45, 0x34, 0x21, 0x21, 0x21
};

// Four-lane prototype: the single RC522 is installed at Lane 4.
const uint8_t EMERGENCY_LANE_INDEX = 3; // zero-based: 3 means Lane 4

// ---------------------- TIMING PARAMETERS -----------------------
const uint32_t NORMAL_GREEN_MS       = 5000;
const uint32_t DENSITY_GREEN_MS      = 5000;
const uint32_t EMERGENCY_GREEN_MS    = 10000; // demonstration timeout
const uint32_t YELLOW_DURATION_MS    = 5000;  // retained from your original code
const uint32_t ALL_RED_CLEARANCE_MS  = 2000;  // prototype clearance interval
const uint32_t IR_DEBOUNCE_MS        = 80;
const uint32_t BLYNK_PUSH_INTERVAL_MS = 1000;
const uint32_t RFID_NODE_TIMEOUT_MS  = 10000;
const uint8_t  DENSITY_THRESHOLD     = 2;
const uint8_t  MAX_QUEUED_EMERGENCIES = 5;

// ---------------------- EXISTING HARDWARE PINS ------------------
const uint8_t NUM_LANES = 4;
const uint8_t greenLedPins[NUM_LANES]  = {2, 5, 18, 19};
const uint8_t yellowLedPins[NUM_LANES] = {21, 22, 23, 25};
const uint8_t redLedPins[NUM_LANES]    = {32, 33, 27, 26};
const uint8_t irPins[NUM_LANES]        = {13, 12, 14, 15};

// Existing Blynk datastreams V0-V11.
const uint8_t STATUS_VPIN[NUM_LANES] = {V0, V1, V2, V3};
const uint8_t BTN_VPIN[NUM_LANES]    = {V4, V5, V6, V7};
const uint8_t COUNT_VPIN[NUM_LANES]  = {V8, V9, V10, V11};

// New Blynk datastreams:
// V12 Emergency status, V13 Emergency lane, V14 vehicle type,
// V15 RFID node link, V16 current control mode.

// ---------------------- ESP-NOW PACKET FORMAT -------------------
static const uint32_t ESPNOW_MAGIC = 0x53544D32; // "STM2"
static const uint8_t  ESPNOW_VERSION = 1;

enum PacketType : uint8_t {
  MSG_HEARTBEAT = 1,
  MSG_EMERGENCY = 2,
  MSG_ACK       = 3
};

enum VehicleType : uint8_t {
  VEHICLE_UNKNOWN = 0,
  VEHICLE_AMBULANCE = 1,
  VEHICLE_FIRE_SERVICE = 2
};

struct __attribute__((packed)) EspNowPacket {
  uint32_t magic;
  uint8_t version;
  uint8_t type;
  uint8_t laneId;       // zero-based; Lane 4 = 3
  uint8_t vehicleType;
  uint32_t eventId;
  uint8_t uidLen;
  uint8_t uid[10];
  uint8_t status;       // used by ACK: 1=accepted, 0=rejected
};

// ---------------------- SIGNAL / CONTROL STATES -----------------
enum SignalState : uint8_t { RED_S, YELLOW_S, GREEN_S };
enum SignalPhase : uint8_t { PHASE_ALL_RED, PHASE_GREEN, PHASE_YELLOW };
enum ControlMode : uint8_t {
  MODE_NORMAL,
  MODE_DENSITY,
  MODE_MANUAL,
  MODE_EMERGENCY
};

struct TrafficRequest {
  uint8_t lane;
  ControlMode mode;
};

SignalState laneState[NUM_LANES] = {RED_S, RED_S, RED_S, RED_S};
SignalPhase phase = PHASE_ALL_RED;
ControlMode activeMode = MODE_NORMAL;
int8_t activeLane = -1;
uint8_t normalNextLane = 0;
uint32_t phaseStartMs = 0;
uint32_t phaseDurationMs = ALL_RED_CLEARANCE_MS;

// Manual override: one active manual lane at a time. During RFID service,
// this selection is retained and becomes active after the emergency phase.
int8_t manualLane = -1;

// IR counting (same active-low assumption as the original firmware).
uint16_t vehicleCount[NUM_LANES] = {0, 0, 0, 0};
int lastIrState[NUM_LANES] = {HIGH, HIGH, HIGH, HIGH};
bool irTriggered[NUM_LANES] = {false, false, false, false};
uint32_t lastIrChangeMs[NUM_LANES] = {0, 0, 0, 0};

// Emergency event queue. The demo has one RFID reader at Lane 4.
uint8_t emergencyQueueCount = 0;
bool emergencyInProgress = false;
uint8_t lastEmergencyVehicleType = VEHICLE_UNKNOWN;
String lastEmergencyVehicleLabel = "NONE";
uint32_t lastAcceptedEventId = 0;

// ESP-NOW receive ring buffer. The callback only copies packets; all
// application logic is processed later in loop().
static const uint8_t RX_QUEUE_SIZE = 8;
EspNowPacket rxQueue[RX_QUEUE_SIZE];
volatile uint8_t rxHead = 0;
volatile uint8_t rxTail = 0;
portMUX_TYPE rxMux = portMUX_INITIALIZER_UNLOCKED;
uint32_t lastRfidHeartbeatMs = 0;
uint32_t droppedRxPackets = 0;

// Blynk timer.
uint32_t lastBlynkPushMs = 0;
uint32_t lastBlynkReconnectMs = 0;
bool espNowReady = false;
bool espNowStackInitialized = false;
bool espNowPmkReady = false;
bool espNowCallbackRegistered = false;

// ---------------------- BASIC OUTPUT HELPERS --------------------
void setLaneState(uint8_t lane, SignalState s) {
  if (lane >= NUM_LANES) return;
  laneState[lane] = s;
  digitalWrite(greenLedPins[lane],  (s == GREEN_S)  ? HIGH : LOW);
  digitalWrite(yellowLedPins[lane], (s == YELLOW_S) ? HIGH : LOW);
  digitalWrite(redLedPins[lane],    (s == RED_S)    ? HIGH : LOW);
}

void allRed() {
  for (uint8_t i = 0; i < NUM_LANES; i++) setLaneState(i, RED_S);
}

void setupTrafficPins() {
  for (uint8_t i = 0; i < NUM_LANES; i++) {
    pinMode(greenLedPins[i], OUTPUT);
    pinMode(yellowLedPins[i], OUTPUT);
    pinMode(redLedPins[i], OUTPUT);
    pinMode(irPins[i], INPUT_PULLUP);
  }
  allRed();
  const uint32_t now = millis();
  for (uint8_t i = 0; i < NUM_LANES; i++) {
    lastIrState[i] = digitalRead(irPins[i]);
    lastIrChangeMs[i] = now;
  }
}

void beginYellowTransition() {
  if (phase == PHASE_YELLOW) return; // do not restart the yellow timer

  if (activeLane < 0) {
    allRed();
    phase = PHASE_ALL_RED;
    phaseStartMs = millis();
    phaseDurationMs = ALL_RED_CLEARANCE_MS;
    return;
  }

  setLaneState((uint8_t)activeLane, YELLOW_S);
  phase = PHASE_YELLOW;
  phaseStartMs = millis();
  phaseDurationMs = YELLOW_DURATION_MS;
  Serial.printf("[SAFETY] Lane %d GREEN/RED transition -> YELLOW\n", activeLane + 1);
}

void enterAllRedClearance() {
  allRed();
  phase = PHASE_ALL_RED;
  phaseStartMs = millis();
  phaseDurationMs = ALL_RED_CLEARANCE_MS;
  Serial.println("[SAFETY] All lanes RED: clearance interval started");
}

void startGreen(uint8_t lane, ControlMode mode) {
  if (lane >= NUM_LANES) return;

  allRed();
  setLaneState(lane, GREEN_S);
  activeLane = (int8_t)lane;
  activeMode = mode;
  phase = PHASE_GREEN;
  phaseStartMs = millis();

  switch (mode) {
    case MODE_EMERGENCY:
      phaseDurationMs = EMERGENCY_GREEN_MS;
      emergencyInProgress = true;
      if (emergencyQueueCount > 0) emergencyQueueCount--;
      lastEmergencyVehicleLabel = (lastEmergencyVehicleType == VEHICLE_FIRE_SERVICE)
                                  ? "FIRE SERVICE" : "AMBULANCE";
      Serial.printf("[RFID ] EMERGENCY GREEN -> Lane %d (%s)\n",
                    lane + 1, lastEmergencyVehicleLabel.c_str());
      break;
    case MODE_MANUAL:
      phaseDurationMs = UINT32_MAX; // hold until operator switches it OFF
      Serial.printf("[MANUAL] Lane %d GREEN (manual request)\n", lane + 1);
      break;
    case MODE_DENSITY:
      phaseDurationMs = DENSITY_GREEN_MS;
      vehicleCount[lane] = 0;
      Serial.printf("[DENSITY] Lane %d GREEN (density request)\n", lane + 1);
      break;
    default:
      phaseDurationMs = NORMAL_GREEN_MS;
      vehicleCount[lane] = 0;
      Serial.printf("[CYCLE ] Lane %d GREEN (normal cycle)\n", lane + 1);
      break;
  }
}

// ---------------------- REQUEST ARBITRATION ---------------------
int8_t findDensityLane() {
  int8_t selected = -1;
  uint16_t highestCount = DENSITY_THRESHOLD - 1;

  for (uint8_t i = 0; i < NUM_LANES; i++) {
    if (laneState[i] == RED_S && vehicleCount[i] >= DENSITY_THRESHOLD &&
        vehicleCount[i] > highestCount) {
      highestCount = vehicleCount[i];
      selected = (int8_t)i;
    }
  }
  return selected;
}

TrafficRequest chooseNextRequest() {
  TrafficRequest request;

  // Priority 1: autonomous RFID emergency request.
  if (emergencyQueueCount > 0) {
    request.lane = EMERGENCY_LANE_INDEX;
    request.mode = MODE_EMERGENCY;
    return request;
  }

  // Priority 2: manual operator override.
  if (manualLane >= 0 && manualLane < (int8_t)NUM_LANES) {
    request.lane = (uint8_t)manualLane;
    request.mode = MODE_MANUAL;
    return request;
  }

  // Priority 3: highest observed red-lane vehicle count.
  const int8_t densityLane = findDensityLane();
  if (densityLane >= 0) {
    request.lane = (uint8_t)densityLane;
    request.mode = MODE_DENSITY;
    return request;
  }

  // Priority 4: resume the normal sequence.
  request.lane = normalNextLane;
  request.mode = MODE_NORMAL;
  return request;
}

void updateTrafficController() {
  const uint32_t now = millis();

  if (phase == PHASE_YELLOW) {
    if ((uint32_t)(now - phaseStartMs) >= phaseDurationMs) {
      enterAllRedClearance();
    }
    return;
  }

  if (phase == PHASE_ALL_RED) {
    if ((uint32_t)(now - phaseStartMs) >= phaseDurationMs) {
      const TrafficRequest request = chooseNextRequest();
      startGreen(request.lane, request.mode);
    }
    return;
  }

  // We are currently in GREEN.
  if (activeMode == MODE_EMERGENCY) {
    // A second emergency event remains queued and is served after this phase.
    if ((uint32_t)(now - phaseStartMs) >= phaseDurationMs) {
      emergencyInProgress = false;
      Serial.println("[RFID ] Emergency green timeout complete; safe release sequence");
      beginYellowTransition();
    }
    return; // no lower-priority request can interrupt emergency green
  }

  // RFID request preempts manual, density, and normal operation.
  if (emergencyQueueCount > 0) {
    if (activeLane == (int8_t)EMERGENCY_LANE_INDEX) {
      // Lane 4 is already green: convert the current green phase to emergency.
      activeMode = MODE_EMERGENCY;
      phaseStartMs = now;
      phaseDurationMs = EMERGENCY_GREEN_MS;
      emergencyInProgress = true;
      if (emergencyQueueCount > 0) emergencyQueueCount--;
      lastEmergencyVehicleLabel = (lastEmergencyVehicleType == VEHICLE_FIRE_SERVICE)
                                  ? "FIRE SERVICE" : "AMBULANCE";
      Serial.println("[RFID ] Lane 4 already GREEN; emergency priority applied without lane change");
    } else {
      beginYellowTransition();
    }
    return;
  }

  // Manual request outranks density and normal operation.
  if (manualLane >= 0) {
    if (activeLane == manualLane) {
      activeMode = MODE_MANUAL; // same lane is already green; no needless transition
      phaseDurationMs = UINT32_MAX;
      return;
    }
    if (activeMode != MODE_MANUAL || activeLane != manualLane) {
      beginYellowTransition();
      return;
    }
  }

  // Manual mode is released: return through yellow + all-red.
  if (activeMode == MODE_MANUAL && manualLane < 0) {
    beginYellowTransition();
    return;
  }

  if (activeMode == MODE_NORMAL) {
    const int8_t densityLane = findDensityLane();
    if (densityLane >= 0) {
      if (densityLane == activeLane) {
        activeMode = MODE_DENSITY;
        phaseStartMs = now;
        phaseDurationMs = DENSITY_GREEN_MS;
        vehicleCount[densityLane] = 0;
      } else {
        beginYellowTransition();
      }
      return;
    }

    if ((uint32_t)(now - phaseStartMs) >= phaseDurationMs) {
      normalNextLane = (uint8_t)((activeLane + 1) % NUM_LANES);
      beginYellowTransition();
    }
    return;
  }

  if (activeMode == MODE_DENSITY &&
      (uint32_t)(now - phaseStartMs) >= phaseDurationMs) {
    beginYellowTransition();
  }
}

// ---------------------- IR SENSOR PROCESSING --------------------
void checkIR() {
  const uint32_t now = millis();

  for (uint8_t i = 0; i < NUM_LANES; i++) {
    if (laneState[i] != RED_S) continue;

    const int reading = digitalRead(irPins[i]);
    if (reading != lastIrState[i]) {
      lastIrChangeMs[i] = now;
      lastIrState[i] = reading;
    }

    if ((uint32_t)(now - lastIrChangeMs[i]) > IR_DEBOUNCE_MS) {
      if (reading == LOW && !irTriggered[i]) {
        irTriggered[i] = true;
        if (vehicleCount[i] < 65535) vehicleCount[i]++;
        Serial.printf("[IR    ] Lane %d vehicle count = %u\n", i + 1, vehicleCount[i]);
      } else if (reading == HIGH && irTriggered[i]) {
        irTriggered[i] = false;
      }
    }
  }
}

// ---------------------- ESP-NOW RECEIVE / ACK -------------------
void onEspNowReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (info == nullptr || data == nullptr || len != (int)sizeof(EspNowPacket)) return;
  if (memcmp(info->src_addr, RFID_TX_MAC, 6) != 0) return; // sender MAC allow-list

  const uint8_t nextHead = (uint8_t)((rxHead + 1) % RX_QUEUE_SIZE);
  portENTER_CRITICAL(&rxMux);
  if (nextHead == rxTail) {
    droppedRxPackets++;
    portEXIT_CRITICAL(&rxMux);
    return; // sender will retry an emergency packet because it receives no ACK
  }
  memcpy(&rxQueue[rxHead], data, sizeof(EspNowPacket));
  rxHead = nextHead;
  portEXIT_CRITICAL(&rxMux);
}

void sendEmergencyAck(uint32_t eventId, bool accepted) {
  EspNowPacket ack = {};
  ack.magic = ESPNOW_MAGIC;
  ack.version = ESPNOW_VERSION;
  ack.type = MSG_ACK;
  ack.eventId = eventId;
  ack.status = accepted ? 1 : 0;
  const esp_err_t result = esp_now_send(RFID_TX_MAC,
                                        reinterpret_cast<const uint8_t*>(&ack),
                                        sizeof(ack));
  if (result != ESP_OK) {
    Serial.printf("[ESP-NOW] ACK send error: %d\n", (int)result);
  }
}

void processEspNowQueue() {
  while (true) {
    EspNowPacket packet;
    bool available = false;

    portENTER_CRITICAL(&rxMux);
    if (rxTail != rxHead) {
      memcpy(&packet, &rxQueue[rxTail], sizeof(EspNowPacket));
      rxTail = (uint8_t)((rxTail + 1) % RX_QUEUE_SIZE);
      available = true;
    }
    portEXIT_CRITICAL(&rxMux);

    if (!available) break;
    if (packet.magic != ESPNOW_MAGIC || packet.version != ESPNOW_VERSION) continue;

    if (packet.type == MSG_HEARTBEAT) {
      lastRfidHeartbeatMs = millis();
      continue;
    }

    if (packet.type == MSG_EMERGENCY) {
      bool accepted = false;
      const bool validVehicle = (packet.vehicleType == VEHICLE_AMBULANCE ||
                                 packet.vehicleType == VEHICLE_FIRE_SERVICE);
      const bool validUidLength = (packet.uidLen >= 4 && packet.uidLen <= 10);
      const bool validLane = (packet.laneId == EMERGENCY_LANE_INDEX);

      if (validVehicle && validUidLength && validLane && packet.eventId != 0) {
        if (packet.eventId == lastAcceptedEventId) {
          accepted = true; // duplicate retry: ACK again, do not enqueue twice
        } else if (emergencyQueueCount < MAX_QUEUED_EMERGENCIES) {
          emergencyQueueCount++;
          lastAcceptedEventId = packet.eventId;
          lastEmergencyVehicleType = packet.vehicleType;
          lastEmergencyVehicleLabel = (packet.vehicleType == VEHICLE_FIRE_SERVICE)
                                      ? "FIRE SERVICE" : "AMBULANCE";
          accepted = true;
          Serial.printf("[RFID ] Authorized emergency request received for Lane 4. Queue=%u\n",
                        emergencyQueueCount);
        }
      }
      sendEmergencyAck(packet.eventId, accepted);
      if (!accepted) Serial.println("[RFID ] Emergency packet rejected (invalid data or queue full)");
    }
  }
}

bool initEspNow() {
  if (!espNowStackInitialized) {
    if (esp_now_init() != ESP_OK) {
      Serial.println("[ESP-NOW] Initialization failed");
      return false;
    }
    espNowStackInitialized = true;
  }

  if (!espNowPmkReady) {
    if (esp_now_set_pmk(ESPNOW_PMK) != ESP_OK) {
      Serial.println("[ESP-NOW] PMK setup failed");
      return false;
    }
    espNowPmkReady = true;
  }

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, RFID_TX_MAC, 6);
  memcpy(peerInfo.lmk, ESPNOW_LMK, ESP_NOW_KEY_LEN);
  peerInfo.channel = 0;       // use the current STA channel from the shared Wi-Fi AP
  peerInfo.ifidx = WIFI_IF_STA;
  peerInfo.encrypt = true;

  if (!esp_now_is_peer_exist(RFID_TX_MAC)) {
    const esp_err_t addResult = esp_now_add_peer(&peerInfo);
    if (addResult != ESP_OK) {
      Serial.printf("[ESP-NOW] Add transmitter peer failed: %d\n", (int)addResult);
      return false;
    }
  }

  if (!espNowCallbackRegistered) {
    if (esp_now_register_recv_cb(onEspNowReceive) != ESP_OK) {
      Serial.println("[ESP-NOW] Receive callback registration failed");
      return false;
    }
    espNowCallbackRegistered = true;
  }

  uint8_t primary = 0;
  wifi_second_chan_t second;
  if (esp_wifi_get_channel(&primary, &second) == ESP_OK) {
    Serial.printf("[ESP-NOW] Ready. Wi-Fi channel=%u\n", (unsigned)primary);
  }
  Serial.println("[ESP-NOW] Encrypted peer configured");
  return true;
}

// ---------------------- BLYNK MANUAL CONTROL --------------------
void publishManualButtonStates() {
  if (!Blynk.connected()) return;
  for (uint8_t i = 0; i < NUM_LANES; i++) {
    Blynk.virtualWrite(BTN_VPIN[i], (manualLane == (int8_t)i) ? 1 : 0);
  }
}

void handleManualButton(uint8_t laneIdx, int value) {
  if (laneIdx >= NUM_LANES) return;

  if (value == 1) {
    manualLane = (int8_t)laneIdx; // latest ON selection wins; only one manual lane
    Serial.printf("[MANUAL] Lane %u request queued/selected\n", laneIdx + 1);
  } else if (manualLane == (int8_t)laneIdx) {
    manualLane = -1;
    Serial.printf("[MANUAL] Lane %u request released\n", laneIdx + 1);
  }

  // If an emergency is active, the manual selection is retained but cannot
  // change any signal until the emergency sequence completes.
  publishManualButtonStates();
}

BLYNK_WRITE(V4) { handleManualButton(0, param.asInt()); }
BLYNK_WRITE(V5) { handleManualButton(1, param.asInt()); }
BLYNK_WRITE(V6) { handleManualButton(2, param.asInt()); }
BLYNK_WRITE(V7) { handleManualButton(3, param.asInt()); }

BLYNK_CONNECTED() {
  publishManualButtonStates();
}

// ---------------------- BLYNK DASHBOARD UPDATE ------------------
const char* modeToText(ControlMode mode) {
  switch (mode) {
    case MODE_EMERGENCY: return "RFID EMERGENCY";
    case MODE_MANUAL:    return "MANUAL";
    case MODE_DENSITY:   return "DENSITY";
    default:             return "NORMAL";
  }
}

void updateBlynkDashboard() {
  const uint32_t now = millis();
  if ((uint32_t)(now - lastBlynkPushMs) < BLYNK_PUSH_INTERVAL_MS) return;
  lastBlynkPushMs = now;
  if (!Blynk.connected()) return;

  for (uint8_t i = 0; i < NUM_LANES; i++) {
    String label;
    if (laneState[i] == GREEN_S && activeMode == MODE_EMERGENCY && activeLane == i) {
      label = "EMERGENCY GREEN";
    } else if (laneState[i] == GREEN_S && activeMode == MODE_MANUAL && activeLane == i) {
      label = "MANUAL GREEN";
    } else if (laneState[i] == GREEN_S) {
      label = "GREEN";
    } else if (laneState[i] == YELLOW_S) {
      label = "YELLOW";
    } else {
      label = "RED";
    }
    Blynk.virtualWrite(STATUS_VPIN[i], label);
    Blynk.virtualWrite(COUNT_VPIN[i], vehicleCount[i]);
  }

  String emergencyStatus = emergencyInProgress ? "ACTIVE" :
                           (emergencyQueueCount > 0 ? "QUEUED" : "IDLE");
  String emergencyLane = (emergencyInProgress || emergencyQueueCount > 0) ? "LANE 4" : "-";
  const bool rfidOnline = (lastRfidHeartbeatMs != 0 &&
                           (uint32_t)(now - lastRfidHeartbeatMs) <= RFID_NODE_TIMEOUT_MS);

  Blynk.virtualWrite(V12, emergencyStatus);
  Blynk.virtualWrite(V13, emergencyLane);
  Blynk.virtualWrite(V14, lastEmergencyVehicleLabel);
  Blynk.virtualWrite(V15, rfidOnline ? "ONLINE" : "OFFLINE");
  Blynk.virtualWrite(V16, modeToText(activeMode));
}

// ---------------------- SETUP / MAIN LOOP -----------------------
void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n=== SMART TRAFFIC SYSTEM 2.0: RFID + ESP-NOW ===");

  setupTrafficPins();
  phase = PHASE_ALL_RED;
  phaseStartMs = millis();
  phaseDurationMs = ALL_RED_CLEARANCE_MS;

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  Blynk.config(BLYNK_AUTH_TOKEN); // cloud failure must not block local traffic control
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("[WIFI ] Connecting in the background; local traffic control remains active.");

  Serial.print("[WIFI ] Main controller STA MAC: ");
  Serial.println(WiFi.macAddress());

  Serial.println("[READY] Priority: RFID > Manual > Density > Normal");
  Serial.println("[READY] RFID emergency approach: Lane 4");
}

void loop() {
  const uint32_t now = millis();

  // Wi-Fi is needed to synchronize the ESP-NOW channel with the transmitter.
  // Blynk is optional: if its cloud is unavailable, local traffic logic keeps running.
  if (WiFi.status() == WL_CONNECTED) {
    if (!espNowReady) {
      espNowReady = initEspNow();
    }
    if (Blynk.connected()) {
      Blynk.run();
    } else if ((uint32_t)(now - lastBlynkReconnectMs) >= 10000) {
      lastBlynkReconnectMs = now;
      Blynk.connect(500);
    }
  }

  processEspNowQueue();
  checkIR();
  updateTrafficController();
  updateBlynkDashboard();

  delay(5);
}
