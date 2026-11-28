/*
 * ====================================================================
 *  Smart Traffic Management System – ESP32 + Blynk
 * ====================================================================
 *  PRIORITY LOGIC:
 *    P1 → Manual ON/OFF via Blynk Button (highest)
 *    P2 → Density-based preemption (IR count >= 2)
 *    P3 → Normal timed cycle (lowest)
 *
 *  BLYNK VIRTUAL PIN MAP (from dashboard image):
 * ┌─────────────┬──────┬────────────────────────────────────┐
 * │ Widget      │ VPin │ Direction                          │
 * ├─────────────┼──────┼────────────────────────────────────┤
 * │ Lane 1 Btn  │  V4  │ Blynk → ESP32  (Switch: 1=ON, 0=OFF)│
 * │ Lane 2 Btn  │  V5  │ Blynk → ESP32                      │
 * │ Lane 3 Btn  │  V6  │ Blynk → ESP32                      │
 * │ Lane 4 Btn  │  V7  │ Blynk → ESP32                      │
 * │ Lane 1 Str  │  V0  │ ESP32 → Blynk  (RED/YELLOW/GREEN)  │
 * │ Lane 2 Str  │  V1  │ ESP32 → Blynk                      │
 * │ Lane 3 Str  │  V2  │ ESP32 → Blynk                      │
 * │ Lane 4 Str  │  V3  │ ESP32 → Blynk                      │
 * │ Count 01    │  V8  │ ESP32 → Blynk  (vehicle count)     │
 * │ Count 02    │  V9  │ ESP32 → Blynk                      │
 * │ Count 03    │ V10  │ ESP32 → Blynk                      │
 * │ Count 04    │ V11  │ ESP32 → Blynk                      │
 * └─────────────┴──────┴────────────────────────────────────┘
 *
 *  HARDWARE PINS:
 *    GREEN  LEDs  → GPIO: 2, 5, 18, 19
 *    YELLOW LEDs  → GPIO: 21, 22, 23, 25
 *    RED    LEDs  → GPIO: 32, 33, 27, 26
 *    IR Sensors   → GPIO: 13, 12, 14, 15
 * ====================================================================
 */

/* ── Blynk Credentials (MUST be before any Blynk include) ─────────── */
#define BLYNK_TEMPLATE_ID    "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME  "Smart Traffic System Using IoT"
#define BLYNK_AUTH_TOKEN     "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT          Serial

/* ── Libraries ─────────────────────────────────────────────────────── */
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>   // Library: "Blynk" by Volodymyr Shymanskyy

/* ── WiFi Credentials ──────────────────────────────────────────────── */
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

/* ── Timing Constants (ms) ─────────────────────────────────────────── */
const unsigned long GREEN_DURATION_MS      = 5000;
const unsigned long YELLOW_DURATION_MS     = 5000;
const unsigned long ALL_RED_DELAY_MS       = 2000;   // safety gap before preemption
const unsigned long DEBOUNCE_MS            = 80;
const unsigned long BLYNK_PUSH_INTERVAL_MS = 1000;   // update Blynk every 1 sec

/* ── Lane Hardware Config ───────────────────────────────────────────── */
const uint8_t NUM_LANES = 4;

const uint8_t greenLedPins[NUM_LANES]  = { 2,  5, 18, 19};
const uint8_t yellowLedPins[NUM_LANES] = {21, 22, 23, 25};
const uint8_t redLedPins[NUM_LANES]    = {32, 33, 27, 26};
const uint8_t irPins[NUM_LANES]        = {13, 12, 14, 15};

/* ── Virtual Pin Arrays ─────────────────────────────────────────────── */
const int BTN_VPIN[NUM_LANES]    = {V4,  V5,  V6,  V7 };  // Manual buttons
const int STATUS_VPIN[NUM_LANES] = {V0,  V1,  V2,  V3 };  // Status strings
const int COUNT_VPIN[NUM_LANES]  = {V8,  V9,  V10, V11};  // Vehicle counts

/* ── State Machine ──────────────────────────────────────────────────── */
enum SignalState { RED_S, YELLOW_S, GREEN_S };

SignalState   laneState[NUM_LANES];
uint8_t       currentGreenIndex  = 0;
unsigned long stateStartMillis   = 0;
unsigned long stateDurationMs    = GREEN_DURATION_MS;

/* ── Priority 1: Manual Override Flags ─────────────────────────────── */
// manualActive[i] = true  → Lane i is held GREEN by user via Blynk
bool manualActive[NUM_LANES] = {false, false, false, false};

/* ── Priority 2: IR Vehicle Counting ────────────────────────────────── */
unsigned int  vehicleCount[NUM_LANES]       = {0, 0, 0, 0};
int           lastIrState[NUM_LANES]        = {HIGH, HIGH, HIGH, HIGH};
bool          irTriggered[NUM_LANES]        = {false, false, false, false};
unsigned long lastIrChangeMillis[NUM_LANES] = {0, 0, 0, 0};

/* ── Priority 2: Preemption State ───────────────────────────────────── */
bool    inPreemption    = false;
bool    preemptionReady = false;
uint8_t preemptedLane   = 0;

/* ── Blynk Push Timer ───────────────────────────────────────────────── */
unsigned long lastBlynkPush = 0;


/* =====================================================================
 *  UTILITY FUNCTIONS
 * ===================================================================== */

/* Apply LED outputs for one lane */
void setLaneState(uint8_t lane, SignalState s) {
    laneState[lane] = s;
    digitalWrite(greenLedPins[lane],  (s == GREEN_S)  ? HIGH : LOW);
    digitalWrite(yellowLedPins[lane], (s == YELLOW_S) ? HIGH : LOW);
    digitalWrite(redLedPins[lane],    (s == RED_S)    ? HIGH : LOW);
}

/* Set all lanes RED */
void allRed() {
    for (uint8_t i = 0; i < NUM_LANES; i++) setLaneState(i, RED_S);
}

/* Check if any lane is manually held */
bool anyManualActive() {
    for (uint8_t i = 0; i < NUM_LANES; i++)
        if (manualActive[i]) return true;
    return false;
}

/* Get index of first active manual lane (returns 0xFF if none) */
uint8_t getActiveManualLane() {
    for (uint8_t i = 0; i < NUM_LANES; i++)
        if (manualActive[i]) return i;
    return 0xFF;
}

/* Initialize pins */
void setupPins() {
    for (uint8_t i = 0; i < NUM_LANES; i++) {
        pinMode(greenLedPins[i],  OUTPUT);
        pinMode(yellowLedPins[i], OUTPUT);
        pinMode(redLedPins[i],    OUTPUT);
        pinMode(irPins[i],        INPUT_PULLUP);
    }
    allRed();
}

/* Start/resume normal cycle from given lane */
void startNormalCycle(uint8_t lane) {
    currentGreenIndex = lane;
    stateStartMillis  = millis();
    stateDurationMs   = GREEN_DURATION_MS;
    inPreemption      = false;
    preemptionReady   = false;

    for (uint8_t i = 0; i < NUM_LANES; i++)
        setLaneState(i, (i == lane) ? GREEN_S : RED_S);

    vehicleCount[lane] = 0;
    Serial.printf("[CYCLE ] Normal cycle → Lane %d GREEN\n", lane + 1);
}


/* =====================================================================
 *  PRIORITY 1 – MANUAL BLYNK BUTTON HANDLERS
 *  Widget mode: SWITCH (sends 1 on press, 0 on release/toggle off)
 * ===================================================================== */

void handleManualButton(uint8_t laneIdx, int value) {

    if (value == 1) {
        /* ---- Manual ON ---- */
        manualActive[laneIdx] = true;

        // Suspend preemption and normal cycle
        inPreemption    = false;
        preemptionReady = false;

        // This lane → GREEN, all others → RED
        for (uint8_t i = 0; i < NUM_LANES; i++)
            setLaneState(i, (i == laneIdx) ? GREEN_S : RED_S);

        Serial.printf("[MANUAL] Lane %d ON  → GREEN forced\n", laneIdx + 1);
    }
    else {
        /* ---- Manual OFF ---- */
        manualActive[laneIdx] = false;
        vehicleCount[laneIdx] = 0;        // reset count on release

        // Set this lane RED immediately
        setLaneState(laneIdx, RED_S);
        Serial.printf("[MANUAL] Lane %d OFF → RED\n", laneIdx + 1);

        if (!anyManualActive()) {
            // No more manual lanes → resume normal cycle
            Serial.println("[MANUAL] All manual OFF → resuming normal cycle");
            startNormalCycle(currentGreenIndex);
        } else {
            // Another lane is still manually active → keep it GREEN
            uint8_t activeLane = getActiveManualLane();
            for (uint8_t i = 0; i < NUM_LANES; i++)
                setLaneState(i, (i == activeLane) ? GREEN_S : RED_S);
            Serial.printf("[MANUAL] Lane %d still manually GREEN\n", activeLane + 1);
        }
    }
}

/* One BLYNK_WRITE macro per virtual pin (required by Blynk library) */
BLYNK_WRITE(V4) { handleManualButton(0, param.asInt()); }
BLYNK_WRITE(V5) { handleManualButton(1, param.asInt()); }
BLYNK_WRITE(V6) { handleManualButton(2, param.asInt()); }
BLYNK_WRITE(V7) { handleManualButton(3, param.asInt()); }


/* =====================================================================
 *  PRIORITY 2 – IR SENSOR VEHICLE COUNTING
 *  Count only when lane is physically RED (not during manual GREEN)
 * ===================================================================== */

void checkIR() {
    unsigned long now = millis();

    for (uint8_t i = 0; i < NUM_LANES; i++) {

        if (laneState[i] != RED_S) continue;   // skip if not RED

        int reading = digitalRead(irPins[i]);

        // Debounce edge detection
        if (reading != lastIrState[i]) {
            lastIrChangeMillis[i] = now;
            lastIrState[i]        = reading;
        }

        if ((now - lastIrChangeMillis[i]) > DEBOUNCE_MS) {
            if (reading == LOW && !irTriggered[i]) {
                irTriggered[i] = true;
                vehicleCount[i]++;
                Serial.printf("[IR    ] Lane %d count = %d\n", i + 1, vehicleCount[i]);
            }
            else if (reading == HIGH && irTriggered[i]) {
                irTriggered[i] = false;
            }
        }
    }
}


/* =====================================================================
 *  PRIORITY 2 – PREEMPTION LOGIC
 *  Skipped entirely if any manual override is active (P1 > P2)
 * ===================================================================== */

void checkPreemption() {
    if (anyManualActive())               return;  // P1 active → skip
    if (inPreemption || preemptionReady) return;  // already handling one

    for (uint8_t i = 0; i < NUM_LANES; i++) {
        if (laneState[i] == RED_S && vehicleCount[i] >= 2) {
            Serial.printf("[PREEMPT] Lane %d hit 2 vehicles → all RED safety gap\n", i + 1);
            allRed();
            inPreemption    = true;
            preemptedLane   = i;
            stateStartMillis = millis();
            stateDurationMs  = ALL_RED_DELAY_MS;
            preemptionReady  = true;
            break;
        }
    }
}

void handlePreemption() {
    if (anyManualActive())                          return;  // P1 active → skip
    if (!inPreemption || !preemptionReady)          return;
    if ((millis() - stateStartMillis) < stateDurationMs) return;

    // Safety gap elapsed → give GREEN to high-density lane
    for (uint8_t i = 0; i < NUM_LANES; i++)
        setLaneState(i, (i == preemptedLane) ? GREEN_S : RED_S);

    vehicleCount[preemptedLane] = 0;
    currentGreenIndex           = preemptedLane;
    stateStartMillis            = millis();
    stateDurationMs             = GREEN_DURATION_MS;
    inPreemption                = false;
    preemptionReady             = false;

    Serial.printf("[PREEMPT] Lane %d GREEN (density override)\n", preemptedLane + 1);
}


/* =====================================================================
 *  PRIORITY 3 – NORMAL SEQUENTIAL CYCLE
 *  Runs only when P1 and P2 are both idle
 *  Cycle: Lane1 GREEN → YELLOW → Lane2 GREEN → YELLOW → ... → Loop
 * ===================================================================== */

void handleNormalCycle() {
    if (anyManualActive())               return;  // P1 active → skip
    if (inPreemption || preemptionReady) return;  // P2 active → skip

    unsigned long now = millis();
    if ((now - stateStartMillis) < stateDurationMs) return;  // timer not done

    if (laneState[currentGreenIndex] == GREEN_S) {
        // GREEN timer expired → switch to YELLOW
        setLaneState(currentGreenIndex, YELLOW_S);
        stateStartMillis = now;
        stateDurationMs  = YELLOW_DURATION_MS;
        Serial.printf("[CYCLE ] Lane %d GREEN → YELLOW\n", currentGreenIndex + 1);
    }
    else if (laneState[currentGreenIndex] == YELLOW_S) {
        // YELLOW timer expired → move to next lane
        setLaneState(currentGreenIndex, RED_S);

        currentGreenIndex = (currentGreenIndex + 1) % NUM_LANES;
        setLaneState(currentGreenIndex, GREEN_S);

        vehicleCount[currentGreenIndex] = 0;      // reset count on GREEN
        stateStartMillis                = now;
        stateDurationMs                 = GREEN_DURATION_MS;

        Serial.printf("[CYCLE ] Lane %d GREEN (normal)\n", currentGreenIndex + 1);
    }
}


/* =====================================================================
 *  BLYNK DASHBOARD UPDATE
 *  Push lane status strings (V0–V3) and counts (V8–V11) every 1 sec
 * ===================================================================== */

void updateBlynkDashboard() {
    if ((millis() - lastBlynkPush) < BLYNK_PUSH_INTERVAL_MS) return;
    lastBlynkPush = millis();

    for (uint8_t i = 0; i < NUM_LANES; i++) {

        /* --- Status string for V0–V3 --- */
        String stateLabel;
        if (manualActive[i]) {
            stateLabel = "MANUAL GREEN";
        } else {
            switch (laneState[i]) {
                case GREEN_S:  stateLabel = "GREEN";  break;
                case YELLOW_S: stateLabel = "YELLOW"; break;
                default:       stateLabel = "RED";    break;
            }
        }
        Blynk.virtualWrite(STATUS_VPIN[i], stateLabel);  // V0–V3

        /* --- Vehicle count for V8–V11 --- */
        Blynk.virtualWrite(COUNT_VPIN[i], vehicleCount[i]);  // V8–V11
    }
}


/* =====================================================================
 *  SETUP
 * ===================================================================== */

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== SMART TRAFFIC SYSTEM (Blynk + 3-Priority) ===");

    setupPins();

    // Blynk.begin() handles WiFi connection internally
    Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);

    startNormalCycle(0);   // begin from Lane 1

    Serial.println("[SETUP ] Ready. Lane 1 GREEN.");
}


/* =====================================================================
 *  MAIN LOOP
 * ===================================================================== */

void loop() {
    Blynk.run();              // handles WiFi + all Blynk communication

    checkIR();                // always running (debounced edge detection)

    // P2 – density preemption
    checkPreemption();
    handlePreemption();

    // P3 – normal timed cycle
    handleNormalCycle();

    // Push data to Blynk dashboard
    updateBlynkDashboard();

    delay(10);
}