/*
  SMART TRAFFIC MANAGEMENT SYSTEM 2.0
  RFID transmitter node: ESP32 + MFRC522 RC522 + encrypted ESP-NOW

  The RFID reader is installed at Lane 4.
  Only UIDs in AUTHORIZED_TAGS are allowed to create emergency requests.
  The transmitter retries an emergency packet until the main controller ACKs it.

  IMPORTANT:
  - Written for Arduino-ESP32 core 3.x.
  - Replace Wi-Fi credentials, main-controller MAC and both ESP-NOW keys.
  - The main controller and this transmitter must use the same 2.4 GHz AP,
    same ESP-NOW PMK/LMK and matching MAC addresses.
*/

#include <WiFi.h>
#include <SPI.h>
#include <MFRC522.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <string.h>

// ---------------------- USER CONFIGURATION ----------------------
const char* WIFI_SSID     = "YOUR_2G_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Replace with the MAIN TRAFFIC CONTROLLER ESP32's STA MAC address.
// It is printed in the main controller Serial Monitor after Blynk connects.
uint8_t MAIN_RX_MAC[6] = {0x24, 0x6F, 0x28, 0x11, 0x22, 0x33};

// These 16-byte demonstration keys must exactly match the main sketch.
// Replace both arrays with your own random 16-byte values on BOTH boards.
static const uint8_t ESPNOW_PMK[16] = {
  0x53, 0x54, 0x4D, 0x32, 0x50, 0x4D, 0x4B, 0x21,
  0x32, 0x30, 0x32, 0x36, 0x21, 0x21, 0x21, 0x21
};
static const uint8_t ESPNOW_LMK[16] = {
  0x53, 0x54, 0x4D, 0x32, 0x4C, 0x4D, 0x4B, 0x21,
  0x4C, 0x41, 0x4E, 0x45, 0x34, 0x21, 0x21, 0x21
};

// RC522 wiring for a common ESP32 DevKit / VSPI setup.
static const uint8_t RFID_SS_PIN   = 27; // RC522 SDA/SS
static const uint8_t RFID_RST_PIN  = 22;
static const uint8_t RFID_SCK_PIN  = 18;
static const uint8_t RFID_MISO_PIN = 19;
static const uint8_t RFID_MOSI_PIN = 23;

static const uint8_t EMERGENCY_LANE_INDEX = 3; // Lane 4, zero-based
static const uint32_t HEARTBEAT_INTERVAL_MS = 3000;
static const uint32_t EVENT_RETRY_INTERVAL_MS = 600;

// ---------------------- AUTHORIZED RFID UID LIST ----------------
// 1) Upload the sketch once and scan your card/tag.
// 2) Read its UID in Serial Monitor (e.g. 04A1B2C3).
// 3) Replace these sample strings with your REAL UID values.
// 4) Use uppercase hexadecimal, with no spaces or colons.
// The sample UIDs below are placeholders and will not match your cards.
struct AuthorizedTag {
  const char* uidHex;
  uint8_t vehicleType;
  const char* vehicleLabel;
};

enum VehicleType : uint8_t {
  VEHICLE_UNKNOWN = 0,
  VEHICLE_AMBULANCE = 1,
  VEHICLE_FIRE_SERVICE = 2
};

AuthorizedTag AUTHORIZED_TAGS[] = {
  {"DEADBEEF", VEHICLE_AMBULANCE, "AMBULANCE"},
  {"A1B2C3D4", VEHICLE_FIRE_SERVICE, "FIRE SERVICE"}
};
const size_t AUTHORIZED_TAG_COUNT = sizeof(AUTHORIZED_TAGS) / sizeof(AUTHORIZED_TAGS[0]);

// ---------------------- ESP-NOW PACKET FORMAT -------------------
static const uint32_t ESPNOW_MAGIC = 0x53544D32; // "STM2"
static const uint8_t  ESPNOW_VERSION = 1;

enum PacketType : uint8_t {
  MSG_HEARTBEAT = 1,
  MSG_EMERGENCY = 2,
  MSG_ACK       = 3
};

struct __attribute__((packed)) EspNowPacket {
  uint32_t magic;
  uint8_t version;
  uint8_t type;
  uint8_t laneId;
  uint8_t vehicleType;
  uint32_t eventId;
  uint8_t uidLen;
  uint8_t uid[10];
  uint8_t status;
};

MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);

EspNowPacket pendingEvent = {};
bool eventWaitingForAck = false;
uint32_t lastEventSendMs = 0;
uint32_t lastHeartbeatSendMs = 0;
bool espNowReady = false;
bool espNowStackInitialized = false;
bool espNowPmkReady = false;
bool espNowCallbackRegistered = false;

portMUX_TYPE ackMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool ackReceived = false;
volatile bool ackAccepted = false;
volatile uint32_t ackEventId = 0;

// ---------------------- UID UTILITIES ---------------------------
String uidToHex(const MFRC522::Uid& uid) {
  String value;
  value.reserve(uid.size * 2);
  for (byte i = 0; i < uid.size; i++) {
    if (uid.uidByte[i] < 0x10) value += '0';
    value += String(uid.uidByte[i], HEX);
  }
  value.toUpperCase();
  return value;
}

const AuthorizedTag* findAuthorizedTag(const String& uidHex) {
  for (size_t i = 0; i < AUTHORIZED_TAG_COUNT; i++) {
    if (uidHex.equals(AUTHORIZED_TAGS[i].uidHex)) return &AUTHORIZED_TAGS[i];
  }
  return nullptr;
}

// ---------------------- ESP-NOW CALLBACK ------------------------
void onEspNowReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (info == nullptr || data == nullptr || len != (int)sizeof(EspNowPacket)) return;
  if (memcmp(info->src_addr, MAIN_RX_MAC, 6) != 0) return;

  EspNowPacket packet;
  memcpy(&packet, data, sizeof(packet));
  if (packet.magic != ESPNOW_MAGIC || packet.version != ESPNOW_VERSION ||
      packet.type != MSG_ACK) return;

  portENTER_CRITICAL(&ackMux);
  if (eventWaitingForAck && packet.eventId == pendingEvent.eventId) {
    ackReceived = true;
    ackAccepted = (packet.status == 1);
    ackEventId = packet.eventId;
  }
  portEXIT_CRITICAL(&ackMux);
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
  memcpy(peerInfo.peer_addr, MAIN_RX_MAC, 6);
  memcpy(peerInfo.lmk, ESPNOW_LMK, ESP_NOW_KEY_LEN);
  peerInfo.channel = 0; // use the current STA channel from the shared Wi-Fi AP
  peerInfo.ifidx = WIFI_IF_STA;
  peerInfo.encrypt = true;

  if (!esp_now_is_peer_exist(MAIN_RX_MAC)) {
    const esp_err_t addResult = esp_now_add_peer(&peerInfo);
    if (addResult != ESP_OK) {
      Serial.printf("[ESP-NOW] Add main-controller peer failed: %d\n", (int)addResult);
      return false;
    }
  }

  if (!espNowCallbackRegistered) {
    if (esp_now_register_recv_cb(onEspNowReceive) != ESP_OK) {
      Serial.println("[ESP-NOW] ACK receive callback registration failed");
      return false;
    }
    espNowCallbackRegistered = true;
  }

  uint8_t primary = 0;
  wifi_second_chan_t second;
  if (esp_wifi_get_channel(&primary, &second) == ESP_OK) {
    Serial.printf("[ESP-NOW] Ready. Wi-Fi channel=%u\n", (unsigned)primary);
  }
  Serial.println("[ESP-NOW] Encrypted link configured");
  return true;
}

// ---------------------- PACKET TRANSMISSION ---------------------
void sendHeartbeat() {
  EspNowPacket packet = {};
  packet.magic = ESPNOW_MAGIC;
  packet.version = ESPNOW_VERSION;
  packet.type = MSG_HEARTBEAT;
  packet.laneId = EMERGENCY_LANE_INDEX;
  esp_now_send(MAIN_RX_MAC, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));
}

void sendEmergencyEvent() {
  const esp_err_t result = esp_now_send(MAIN_RX_MAC,
                                        reinterpret_cast<const uint8_t*>(&pendingEvent),
                                        sizeof(pendingEvent));
  if (result == ESP_OK) {
    Serial.printf("[TX    ] Emergency packet sent. Event ID=%lu\n",
                  (unsigned long)pendingEvent.eventId);
  } else {
    Serial.printf("[TX    ] ESP-NOW send error=%d; will retry\n", (int)result);
  }
  lastEventSendMs = millis();
}

void createEmergencyEvent(const MFRC522::Uid& uid,
                          const AuthorizedTag& authorizedTag,
                          const String& uidHex) {
  memset(&pendingEvent, 0, sizeof(pendingEvent));
  pendingEvent.magic = ESPNOW_MAGIC;
  pendingEvent.version = ESPNOW_VERSION;
  pendingEvent.type = MSG_EMERGENCY;
  pendingEvent.laneId = EMERGENCY_LANE_INDEX;
  pendingEvent.vehicleType = authorizedTag.vehicleType;
  pendingEvent.eventId = esp_random();
  if (pendingEvent.eventId == 0) pendingEvent.eventId = 1;
  pendingEvent.uidLen = uid.size > sizeof(pendingEvent.uid)
                        ? sizeof(pendingEvent.uid) : uid.size;
  for (uint8_t i = 0; i < pendingEvent.uidLen; i++) {
    pendingEvent.uid[i] = uid.uidByte[i];
  }

  eventWaitingForAck = true;
  portENTER_CRITICAL(&ackMux);
  ackReceived = false;
  ackAccepted = false;
  ackEventId = 0;
  portEXIT_CRITICAL(&ackMux);

  Serial.println("------------------------------------------");
  Serial.println("AUTHORIZED EMERGENCY VEHICLE DETECTED");
  Serial.printf("Vehicle : %s\n", authorizedTag.vehicleLabel);
  Serial.printf("Lane    : %u\n", EMERGENCY_LANE_INDEX + 1);
  Serial.printf("UID     : %s\n", uidHex.c_str());
  Serial.printf("EventID : %lu\n", (unsigned long)pendingEvent.eventId);
  Serial.println("Sending request until main-controller ACK...");
  Serial.println("------------------------------------------");

  if (espNowReady) {
    sendEmergencyEvent();
  } else {
    Serial.println("[TX    ] ESP-NOW not ready yet; event will be sent after Wi-Fi/peer setup.");
    lastEventSendMs = millis();
  }
}

void processAck() {
  bool gotAck = false;
  bool wasAccepted = false;
  uint32_t eventId = 0;

  portENTER_CRITICAL(&ackMux);
  if (ackReceived) {
    gotAck = true;
    wasAccepted = ackAccepted;
    eventId = ackEventId;
    ackReceived = false;
  }
  portEXIT_CRITICAL(&ackMux);

  if (!gotAck) return;

  if (wasAccepted) {
    Serial.printf("[ACK   ] Main controller accepted EventID=%lu\n", (unsigned long)eventId);
  } else {
    Serial.printf("[ACK   ] Main controller REJECTED EventID=%lu. Check lane/UID/config.\n",
                  (unsigned long)eventId);
  }
  eventWaitingForAck = false;
}

// ---------------------- SETUP / MAIN LOOP -----------------------
void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n=== RFID EMERGENCY TRANSMITTER: RC522 + ESP-NOW ===");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("[WIFI ] Connecting to the same 2.4 GHz AP as the main controller.");

  Serial.print("[WIFI ] RFID transmitter STA MAC: ");
  Serial.println(WiFi.macAddress());

  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
  rfid.PCD_Init();
  delay(4);
  rfid.PCD_DumpVersionToSerial();

  Serial.println("[READY] RFID scanning is active; ESP-NOW starts after Wi-Fi joins the AP.");
  Serial.println("[NOTE ] First replace the sample UID strings in AUTHORIZED_TAGS.");
}

void loop() {
  const uint32_t now = millis();

  if (WiFi.status() == WL_CONNECTED && !espNowReady) {
    espNowReady = initEspNow();
  }

  processAck();

  if (eventWaitingForAck) {
    if (espNowReady && (uint32_t)(now - lastEventSendMs) >= EVENT_RETRY_INTERVAL_MS) {
      sendEmergencyEvent();
    }
  } else {
    if (espNowReady && (uint32_t)(now - lastHeartbeatSendMs) >= HEARTBEAT_INTERVAL_MS) {
      sendHeartbeat();
      lastHeartbeatSendMs = now;
    }

    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      const String uidHex = uidToHex(rfid.uid);
      Serial.printf("[RFID  ] Scanned UID: %s\n", uidHex.c_str());

      const AuthorizedTag* tag = findAuthorizedTag(uidHex);
      if (tag != nullptr) {
        createEmergencyEvent(rfid.uid, *tag, uidHex);
      } else {
        Serial.println("[RFID  ] Unknown UID: access denied; no emergency request sent.");
      }

      // Put the card in HALT state to prevent repeated reads while it remains
      // on the antenna. Remove and present it again for a new event.
      rfid.PICC_HaltA();
      rfid.PCD_StopCrypto1();
    }
  }

  delay(10);
}
