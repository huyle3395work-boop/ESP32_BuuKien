#include <Arduino.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <string.h>
#include <HX711.h>
#include <WiFi.h>
#include <MQTT.h>
#include <Preferences.h>
#include <math.h>
#include <stdlib.h>
#include <ctype.h>

// ==================================================
// ESP32_BuuKien MINI (1 Conveyor / 3 Servos SG90 / 3 IR / OLED 0.96" / 3 Classes)
// Board: ESP32 DevKit V1 (30-pin) / DevKitC v4
// Safe non-strapping GPIO assignment (no GPIO5 / GPIO15 / GPIO12 used).
// ==================================================

// HX711 + Load Cell 5kg (independent weighing platform)
#define HX_DT  19
#define HX_SCK 23

// OLED 0.96" SSD1306 I2C (3.3V native, no level shifter required)
#define OLED_SDA 21
#define OLED_SCL 22
const uint8_t OLED_ADDRESS = 0x3C;
const int OLED_WIDTH  = 128;
const int OLED_HEIGHT = 64;
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
bool oledAvailable = false;

// 3 IR Sensors at sorting stations (input-only pins: external 10k bias required)
#define IR_BIN1_PIN 34 // Station 1: LIGHT diverter
#define IR_BIN2_PIN 35 // Station 2: NORMAL diverter
#define IR_BIN3_PIN 36 // VP — Station 3: OVERLOAD end-of-belt (no servo)

enum IrIndex {
  IR_IDX_BIN1 = 0,
  IR_IDX_BIN2 = 1,
  IR_IDX_BIN3 = 2,
  IR_COUNT    = 3
};

const uint8_t IR_PINS[IR_COUNT] = {IR_BIN1_PIN, IR_BIN2_PIN, IR_BIN3_PIN};
// Wokwi LDR substitute: HIGH when dark (box present), external 10k pull-down.
// Real active-LOW IR (LM393 / FC-51 at 3.3V): LOW when blocked, HIGH when clear via R1..R3 pull-ups.
#ifdef REAL_HARDWARE
const uint8_t IR_ACTIVE_LEVELS[IR_COUNT] = {LOW, LOW, LOW};
#else
const uint8_t IR_ACTIVE_LEVELS[IR_COUNT] = {HIGH, HIGH, HIGH};
#endif
const unsigned long IR_DEBOUNCE_MS = 30;

// 1 Mini Conveyor Motor (TT Geared DC 3-6V powered from 5V via 3.3V-compatible MOSFET)
#define MOTOR_PIN 13 // Non-strapping pin; hardware must include 10k pull-down & power switch
const uint8_t MOTOR_ON_LEVEL      = HIGH;
const uint8_t MOTOR_OFF_LEVEL     = LOW;
const int MOTOR_PWM_CHANNEL       = 7;    // Dedicated LEDC timer (separate from ESP32Servo ch 0..2)
const int MOTOR_PWM_FREQ          = 1000; // 1 kHz for good low-speed torque on TT DC motor
const int MOTOR_PWM_RES           = 8;    // 8-bit duty (0..255)
const uint8_t MOTOR_PWM_DUTY      = 120;  // ~47% slow conveyor speed (0..255)
const unsigned long MOTOR_KICK_MS = 120;  // Brief kickstart to overcome static belt friction

// 3 Servos (SG90 180 deg)
// Note: Do NOT assume SG90 can push heavy/high-friction boxes; test real sample boxes <= 300g.
#define SERVO_FEEDER_PIN 18 // Pushes parcel from weighing platform onto conveyor
#define SERVO_LIGHT_PIN  16 // RX2 — diverts LIGHT into Bin 1
#define SERVO_NORMAL_PIN 17 // TX2 — diverts NORMAL into Bin 2

enum ServoIndex {
  SERVO_IDX_FEEDER = 0,
  SERVO_IDX_LIGHT  = 1,
  SERVO_IDX_NORMAL = 2,
  SERVO_COUNT      = 3
};

const uint8_t SERVO_PINS[SERVO_COUNT] = {
  SERVO_FEEDER_PIN, SERVO_LIGHT_PIN, SERVO_NORMAL_PIN
};
const int SERVO_REST_ANGLE  = 90;  // Rest angle (FEEDER clear of weighing platform)
const int SERVO_PUSH_ANGLE  = 15;  // Diverter push angle (90 -> 15 = 75 deg diagonal sweep)
const int FEEDER_PUSH_ANGLE = 175; // Feeder push angle (90 -> 175 = 85 deg wide sweep)

// 3 Operator Buttons (active-LOW, internal pull-up): threshold adjustment & safe ERROR reset
#define BTN_PLUS  32
#define BTN_SET   14
#define BTN_MINUS 33


// ==================================================
// HX711 CALIBRATION & MODEL CLASSIFICATION BANDS
// These limits are MODEL classification bands (<=300g sample boxes),
// NOT the maximum capacity of the 5kg Load Cell.
// ==================================================

HX711 scale;
bool scaleCalibrated = false;
// Wokwi 5kg load cell factor = 420.0f.
// Real 5kg Load Cell + HX711 (Gain 128) ~ 420000.0f counts/kg (~420 counts/gram); fine-tune with known 100g/200g weight.
#ifdef REAL_HARDWARE
const float CALIBRATION_FACTOR    = 420000.0f;
#else
const float CALIBRATION_FACTOR    = 420.0f;
#endif

const float SCALE_EMPTY_WEIGHT    = 0.02f;  // < 20g considered empty weighing platform
const float BOX_DETECT_WEIGHT     = 0.03f;  // >= 30g starts automatic weighing
const float OVERLOAD_THRESHOLD    = 0.20f;  // > 0.20kg .. 0.30kg = OVERLOAD (Bin 3)
const float MAX_VALID_WEIGHT      = 0.30f;  // > 0.30kg = ERROR (stop, never feed)
const float MIN_THRESHOLD         = 0.05f;  // Min configurable LIGHT/NORMAL split
const float MAX_THRESHOLD         = 0.19f;  // Max configurable LIGHT/NORMAL split
const float ZERO_NOISE_TOLERANCE  = 0.015f; // < -15g = negative load fault

// Default LIGHT/NORMAL split threshold:
// LIGHT: 0.03 .. threshold (0.10 kg) -> Bin 1
// NORMAL: > threshold .. 0.20 kg     -> Bin 2
// OVERLOAD: > 0.20 .. 0.30 kg        -> Bin 3
float threshold = 0.10f;
bool settingMode = false;


// ==================================================
// WIFI / MQTT / DURABLE NVS COMPLETION OUTBOX
// ==================================================

#ifdef REAL_HARDWARE
// Tạo include/wifi_secrets.h từ wifi_secrets.example.h trên máy nạp.
// File chứa mật khẩu được .gitignore để không đưa thông tin Wi-Fi lên GitHub.
#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#elif __has_include("include/wifi_secrets.h")
#include "include/wifi_secrets.h"
#else
#define WIFI_SSID_REAL ""
#define WIFI_PASSWORD_REAL ""
#endif
const char* WIFI_SSID     = WIFI_SSID_REAL;
const char* WIFI_PASSWORD = WIFI_PASSWORD_REAL;
const bool MQTT_ENABLED   = (WIFI_SSID[0] != '\0');
#else
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const bool MQTT_ENABLED   = true;
#endif
bool wifiConnected = false;
unsigned long lastWifiReconnect = 0;
const char* MQTT_HOST   = "broker.emqx.io";
const int MQTT_PORT     = 1883;
WiFiClient wifiClient;
MQTTClient mqttClient(768);
String mqttClientId;
unsigned long lastMqttReconnect = 0;

const char* COMPLETED_TOPIC = "group19/parcel/completed";
const unsigned long COMPLETED_RETRY_MS = 5000;
Preferences completionStore;
bool completionStoreReady   = false;
bool completionStorageFault = false;
char parcelSessionId[56]    = {};
char currentParcelId[80]    = {};
uint64_t parcelSequence     = 0;
char completedOutbox[384]   = {};
bool completedPending       = false;
bool completedDurable       = false;
bool completedAcked         = false;
bool completedQueuedForParcel = false;
bool parcelGateReturned     = false;
bool bin3Confirmed          = false;
bool completedAttempted     = false;
unsigned long lastCompletedAttemptAt = 0;

const char* VISUAL_TOPIC = "group19/parcel/visual";
const unsigned long VISUAL_HEARTBEAT_MS = 2000;
uint32_t visualSequence = 0;
unsigned long lastVisualAt = 0;
const char* visualStage = "IDLE";
bool visualClassKnown   = false;
bool visualCompleted    = false;
uint8_t visualStation   = 0;

enum class ParcelClass { LIGHT, NORMAL, OVERLOAD };
enum class SystemState { IDLE, WEIGHING, FEEDING, SORTING, SORTED, ERROR };
enum class FeederPhase { NONE, PUSHING, RETURNING, WAITING_CLEAR };
enum class GatePhase {
  NONE,
  STOPPING_BELT, // Motor stopped on target IR_BIN1/2; wait inertia settle before push
  PUSHING,       // Servo LIGHT/NORMAL holding push angle
  RETURNING,     // Servo returning to 90 deg
  WAITING_CLEAR, // Confirm parcel left diverter IR_BIN1/2
  BIN3_PASSING,  // OVERLOAD detected at IR_BIN3; wait for IR_BIN3 clear
  BIN3_STOPPING  // Brief drop clearance before stopping motor
};

void publishParcel(float weight, ParcelClass parcelClass);
void updateConveyor(unsigned long now);
void publishVisualEvent(const char* event, int station = -1);
void updateVisualTelemetry();
void stopMotor();
void restAllServos();


// ==================================================
// TIMING & TIMEOUT CONSTANTS (100% non-blocking millis())
// ==================================================

const unsigned long BOX_DETECT_DEBOUNCE_MS   = 100;   // Continuous >= 0.03kg before entering WEIGHING
const unsigned long SCALE_SETTLE_MS          = 0;     // Stability timer starts immediately & resets on >5g change
const unsigned long WEIGHT_MAX_AGE_MS        = 300;
const unsigned long STABLE_TIMEOUT_MS        = 3000;  // Max time without fresh HX711 samples
const unsigned long MAX_UNSTABLE_WEIGHING_MS = 15000; // Max continuous oscillation time before fault
const unsigned long BOX_REMOVE_DEBOUNCE_MS   = 200;   // Return cleanly to IDLE if parcel lifted before 1s lock
const unsigned long FEEDER_STEP_MS          = 12;    // Smooth feeder speed: 1 deg / 12ms (~1.0s gentle wide push)
const unsigned long DIVERTER_PUSH_STEP_MS   = 7;     // Smooth diverter push: 1 deg / 7ms (~0.52s for 75 deg)
const unsigned long DIVERTER_RETURN_STEP_MS = 10;    // Smooth diverter return: 1 deg / 10ms (~0.75s)
const unsigned long FEEDER_PUSH_MS          = 300;   // Hold after feeder reaches push angle
const unsigned long FEEDER_RETURN_MS        = 150;   // Settle after feeder returns to rest (90 deg)
const unsigned long FEEDER_TIMEOUT_MS       = 6000;  // Max time for box to leave weighing platform
const unsigned long TARGET_IR_TIMEOUT_MS    = 20000; // Max time to reach IR_BIN1..3 (slow belt)
const unsigned long MOTOR_STOP_SETTLE_MS    = 250;   // Unused when belt runs continuously
const unsigned long SERVO_HOLD_MS           = 600;   // Hold after diverter reaches 75 deg diagonal angle
const unsigned long SERVO_RETURN_MS         = 200;   // Settle after diverter returns to rest
const unsigned long BIN3_DROP_MS            = 200;   // Post-IR_BIN3 clear run before motor OFF
const unsigned long SENSOR_CLEAR_TIMEOUT_MS = 10000; // Stuck IR timeout
const unsigned long SORTED_DISPLAY_MS       = 1000;
const unsigned long OLED_REFRESH_MS         = 250;
const bool WEIGHT_DEBUG_ENABLED             = true;
const unsigned long WEIGHT_LOG_INTERVAL_MS  = 500;


// ==================================================
// SCALE STABILITY WINDOW & RUNTIME STATE
// ==================================================

const float STABLE_TOLERANCE = 0.005f; // 5g window for 30g-300g mini boxes
const int STABLE_REQUIRED    = 4; // Minimum fresh samples; time is checked separately
const unsigned long STABLE_TIME_MS = 1000; // Continuous stable window

float latestWeight = 0.0f;
float previousWeight = 0.0f;
bool hasWeight = false;
unsigned long weightUpdatedAt = 0;
uint32_t weightSampleId = 0;
uint32_t lastCheckedSampleId = 0;
bool hxReady = false;
bool hasRawSample = false;
long lastRawSample = 0;
float lastMeasuredWeight = NAN;
unsigned long lastWeightLogAt = 0;
unsigned long cycleValidSamples = 0;
unsigned long cycleCheckedSamples = 0;
unsigned long cycleStabilityResets = 0;
const char* stabilityReason = "IDLE";

int stableCount = 0;
float stableMin = 0.0f;
float stableMax = 0.0f;
float stableWeightSum = 0.0f;
unsigned long stableWeightSamples = 0;
unsigned long stableStartedAt = 0;
ParcelClass currentClass = ParcelClass::LIGHT;
bool hasParcelResult = false;
const char* sensorFault = nullptr;
const char* cycleError = nullptr;
float parcelWeight = 0.0f;
float cycleThreshold = 0.10f;

Servo servos[SERVO_COUNT];
int servoCurrentAngle[SERVO_COUNT] = {SERVO_REST_ANGLE, SERVO_REST_ANGLE, SERVO_REST_ANGLE};
int servoTargetAngle[SERVO_COUNT]  = {SERVO_REST_ANGLE, SERVO_REST_ANGLE, SERVO_REST_ANGLE};
unsigned long servoStepIntervalMs[SERVO_COUNT] = {FEEDER_STEP_MS, DIVERTER_PUSH_STEP_MS, DIVERTER_PUSH_STEP_MS};
unsigned long servoLastStepAt[SERVO_COUNT] = {0, 0, 0};
bool motorRunning  = false;
bool feederActive  = false;
bool gateActive    = false;
bool gateReturning = false;
bool readyForParcel = false;

SystemState systemState = SystemState::IDLE;
FeederPhase feederPhase = FeederPhase::NONE;
GatePhase gatePhase     = GatePhase::NONE;
unsigned long stateStartedAt   = 0;
unsigned long phaseStartedAt   = 0;
unsigned long boxPresentSince  = 0;
unsigned long boxEmptySince    = 0;
unsigned long servoActivatedAt = 0;
unsigned long lastOledRefresh  = 0;
unsigned long buttonNoticeAt   = 0;
const char* buttonNotice       = nullptr;
bool savedVisible = false;
unsigned long savedAt = 0;
bool weighingSettled = false;


// ==================================================
// MOTOR & SERVO SAFE ACTUATION
// ==================================================

bool motorKickActive = false;
unsigned long motorKickStartedAt = 0;

void writeMotorDuty(uint8_t duty) {
  ledcWrite(MOTOR_PWM_CHANNEL, duty);
}

void setMotor(bool on) {
  if (motorRunning == on) return;
  motorRunning = on;
  if (on) {
    motorKickActive = true;
    motorKickStartedAt = millis();
    writeMotorDuty(255);
    Serial.printf("[MOTOR] ON (GPIO%d PWM=%u/255 after %lums kick)\n",
                  MOTOR_PIN, MOTOR_PWM_DUTY, MOTOR_KICK_MS);
  } else {
    motorKickActive = false;
    writeMotorDuty(0);
    Serial.printf("[MOTOR] OFF (GPIO%d PWM=0)\n", MOTOR_PIN);
  }
}

void updateMotor(unsigned long now) {
  if (motorRunning && motorKickActive && now - motorKickStartedAt >= MOTOR_KICK_MS) {
    motorKickActive = false;
    writeMotorDuty(MOTOR_PWM_DUTY);
  }
}

void stopMotor() {
  const bool wasRunning = motorRunning;
  motorRunning = false;
  motorKickActive = false;
  writeMotorDuty(0);
  if (wasRunning) Serial.println("[MOTOR] STOPPED (SAFE OFF)");
}

void setServoTarget(int idx, int angle, unsigned long stepMs) {
  if (idx < 0 || idx >= SERVO_COUNT) return;
  servoTargetAngle[idx] = constrain(angle, 0, 180);
  servoStepIntervalMs[idx] = stepMs;
}

bool servoAtTarget(int idx) {
  if (idx < 0 || idx >= SERVO_COUNT) return true;
  return servoCurrentAngle[idx] == servoTargetAngle[idx];
}

void updateServos(unsigned long now) {
  for (int i = 0; i < SERVO_COUNT; ++i) {
    if (servoCurrentAngle[i] == servoTargetAngle[i]) continue;
    if (now - servoLastStepAt[i] < servoStepIntervalMs[i]) continue;
    servoLastStepAt[i] = now;
    if (servoCurrentAngle[i] < servoTargetAngle[i]) ++servoCurrentAngle[i];
    else --servoCurrentAngle[i];
    servos[i].write(servoCurrentAngle[i]);
  }
}

void restAllServos() {
  setServoTarget(SERVO_IDX_FEEDER, SERVO_REST_ANGLE, FEEDER_STEP_MS);
  setServoTarget(SERVO_IDX_LIGHT,  SERVO_REST_ANGLE, DIVERTER_RETURN_STEP_MS);
  setServoTarget(SERVO_IDX_NORMAL, SERVO_REST_ANGLE, DIVERTER_RETURN_STEP_MS);
  feederActive  = false;
  gateActive    = false;
  gateReturning = false;
  feederPhase   = FeederPhase::NONE;
  gatePhase     = GatePhase::NONE;
}


// ==================================================
// STATE / CLASS HELPERS & NVS PARCEL EVENTS
// ==================================================

bool cycleBusy() {
  return systemState == SystemState::WEIGHING ||
         systemState == SystemState::FEEDING ||
         systemState == SystemState::SORTING ||
         systemState == SystemState::SORTED;
}

const char* stateName(SystemState state) {
  switch (state) {
    case SystemState::IDLE:     return "IDLE";
    case SystemState::WEIGHING: return "WEIGHING";
    case SystemState::FEEDING:  return "FEEDING";
    case SystemState::SORTING:  return "SORTING";
    case SystemState::SORTED:   return "SORTED";
    case SystemState::ERROR:    return "ERROR";
  }
  return "ERROR";
}

const char* className(ParcelClass parcelClass) {
  switch (parcelClass) {
    case ParcelClass::LIGHT:    return "LIGHT";
    case ParcelClass::NORMAL:   return "NORMAL";
    case ParcelClass::OVERLOAD: return "OVERLOAD";
  }
  return "LIGHT";
}

bool validParcelWeight(float weight) {
  return isfinite(weight) && weight >= BOX_DETECT_WEIGHT && weight <= MAX_VALID_WEIGHT;
}

ParcelClass classifyWeight(float weight) {
  // Only called after validParcelWeight().
  if (weight <= cycleThreshold) return ParcelClass::LIGHT;
  if (weight <= OVERLOAD_THRESHOLD) return ParcelClass::NORMAL;
  return ParcelClass::OVERLOAD;
}

bool scaleIsEmpty() {
  return hasWeight && !sensorFault && latestWeight < SCALE_EMPTY_WEIGHT;
}

void initializeParcelEvents() {
  snprintf(parcelSessionId, sizeof(parcelSessionId), "esp32-%012llx-%08lx%08lx%08lx%08lx",
           static_cast<unsigned long long>(ESP.getEfuseMac() & 0xffffffffffffULL),
           static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()),
           static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()));
  parcelSequence = 0;
  visualSequence = 0;
  visualStage = "IDLE";
  visualClassKnown = visualCompleted = false;
  visualStation = 0;
  currentParcelId[0] = '\0';
  completedQueuedForParcel = false;
  parcelGateReturned = false;
  bin3Confirmed = false;
  completedPending = completedDurable = completedAcked = completedAttempted = false;
  completedOutbox[0] = '\0';
  completionStoreReady = completionStore.begin("parcel-mini", false);
  completionStorageFault = !completionStoreReady;
  if (!completionStoreReady) {
    Serial.println("[MQTT] NVS unavailable: new parcels blocked to protect completion events.");
    return;
  }
  const String saved = completionStore.getString("completed", "");
  if (saved.length() >= sizeof(completedOutbox)) {
    completionStorageFault = true;
    Serial.println("[MQTT] Invalid outbox size: new parcels blocked.");
    return;
  }
  if (MQTT_ENABLED && saved.length() > 0) {
    snprintf(completedOutbox, sizeof(completedOutbox), "%s", saved.c_str());
    completedPending = completedDurable = true;
    visualStage = "RECOVERING";
    Serial.println("[MQTT] Recovered completed outbox from NVS; saved parcel_id will be reused.");
  }
}

bool assignParcelId() {
  if (!completionStoreReady || completionStorageFault || completedPending ||
      parcelSequence == UINT64_MAX) return false;
  const int length = snprintf(currentParcelId, sizeof(currentParcelId), "%s-%llu",
                              parcelSessionId, static_cast<unsigned long long>(++parcelSequence));
  if (length < 0 || static_cast<size_t>(length) >= sizeof(currentParcelId)) return false;
  completedQueuedForParcel = false;
  parcelGateReturned = false;
  bin3Confirmed = false;
  visualClassKnown = visualCompleted = false;
  visualStation = 0;
  Serial.printf("[PARCEL] Started ID=%s\n", currentParcelId);
  return true;
}

bool persistCompletedOutbox() {
  if (!completionStoreReady) return false;
  const size_t length = strlen(completedOutbox);
  completedDurable = length > 0 && completionStore.putString("completed", completedOutbox) == length;
  completionStorageFault = !completedDurable;
  if (!completedDurable) Serial.println("[MQTT] NVS write failed: retrying before publish.");
  return completedDurable;
}

bool queueCompletedEvent() {
  if (completedPending || currentParcelId[0] == '\0') return false;
  const int length = snprintf(completedOutbox, sizeof(completedOutbox),
      "{\"event\":\"SORTED\",\"parcel_id\":\"%s\",\"weight\":%.9g,\"class\":\"%s\",\"threshold\":%.9g,\"bin\":%d}",
      currentParcelId, static_cast<double>(parcelWeight), className(currentClass),
      static_cast<double>(cycleThreshold), static_cast<int>(currentClass) + 1);
  if (length < 0 || static_cast<size_t>(length) >= sizeof(completedOutbox)) return false;
  completedPending = true;
  completedDurable = completedAcked = completedAttempted = false;
  completedQueuedForParcel = true;
  persistCompletedOutbox();
  return true;
}

void serviceCompletedOutbox() {
  if (!completedPending || systemState != SystemState::SORTED ||
      feederActive || gateActive || gateReturning) return;
  const unsigned long now = millis();
  if (completedAttempted && now - lastCompletedAttemptAt < COMPLETED_RETRY_MS) return;
  if (!completedDurable) {
    completedAttempted = true;
    lastCompletedAttemptAt = now;
    if (!persistCompletedOutbox()) return;
  }
  if (!completedAcked) {
    if (!MQTT_ENABLED || WiFi.status() != WL_CONNECTED || !mqttClient.connected()) return;
    completedAttempted = true;
    lastCompletedAttemptAt = now;
    if (!mqttClient.publish(COMPLETED_TOPIC, completedOutbox, false, 1)) {
      Serial.println("[MQTT] Completed event not acknowledged; saved payload/ID retained.");
      return;
    }
    completedAcked = true;
    Serial.println("[MQTT] Completed event published");
  }
  if (!completionStore.remove("completed")) {
    completedAttempted = true;
    lastCompletedAttemptAt = now;
    Serial.println("[MQTT] PUBACK received but NVS clear failed; holding saved event.");
    return;
  }
  completedPending = completedDurable = completedAcked = false;
  completedOutbox[0] = '\0';
}

void setSystemState(SystemState state) {
  systemState = state;
  stateStartedAt = millis();
  if (MQTT_ENABLED && mqttClient.connected()) {
    mqttClient.publish("group19/parcel/status", stateName(state));
  }
  if (state == SystemState::IDLE) publishVisualEvent("IDLE");
}

void logWeightDiagnostics(const char* event, bool force = false) {
  if (!WEIGHT_DEBUG_ENABLED) return;
  const unsigned long now = millis();
  if (!force && now - lastWeightLogAt < WEIGHT_LOG_INTERVAL_MS) return;
  lastWeightLogAt = now;
  const unsigned long elapsed = systemState == SystemState::WEIGHING ? now - stateStartedAt : 0;
#ifdef REAL_HARDWARE
  Serial.printf(
      "[HX711] event=%s state=%s motor=%d feeder=%d ready=%d cal=%d "
      "raw=%ld delta=%ld weight=%.4fkg valid=%d stable=%d/%d stable_ms=%lu/%lu "
      "ir_pin=[%d,%d,%d] stability=%s fault=%s\n",
      event, stateName(systemState), motorRunning ? 1 : 0, feederActive ? 1 : 0,
      hxReady, scaleCalibrated, lastRawSample,
      scaleCalibrated ? (lastRawSample - scale.get_offset()) : 0L,
      lastMeasuredWeight, hasWeight,
      stableCount, STABLE_REQUIRED,
      stableCount > 0 ? now - stableStartedAt : 0UL, STABLE_TIME_MS,
      digitalRead(IR_BIN1_PIN), digitalRead(IR_BIN2_PIN), digitalRead(IR_BIN3_PIN),
      stabilityReason, sensorFault ? sensorFault : "NONE");
#else
  Serial.printf(
      "[HX711] event=%s state=%s motor=%d feeder=%d ready=%d cal=%d "
      "weight=%.4fkg valid=%d stable=%d/%d stable_ms=%lu/%lu win=%.4fkg samples=%lu elapsed=%lums "
      "stability=%s fault=%s\n",
      event, stateName(systemState), motorRunning ? 1 : 0, feederActive ? 1 : 0,
      hxReady, scaleCalibrated, lastMeasuredWeight, hasWeight,
      stableCount, STABLE_REQUIRED,
      stableCount > 0 ? now - stableStartedAt : 0UL, STABLE_TIME_MS,
      stableMax - stableMin, cycleValidSamples,
      elapsed, stabilityReason, sensorFault ? sensorFault : "NONE");
#endif
}


// ==================================================
// DEBOUNCED BUTTONS & 3 IR SENSORS
// ==================================================

struct DebouncedInput {
  uint8_t pin;
  bool raw = HIGH;
  bool stable = HIGH;
  bool released = false;
  unsigned long changedAt = 0;

  explicit DebouncedInput(uint8_t inputPin) : pin(inputPin) {}

  bool pressed(unsigned long now) {
    released = false;
    const bool value = digitalRead(pin);
    if (value != raw) {
      raw = value;
      changedAt = now;
    }
    if (stable != raw && now - changedAt >= 20) {
      stable = raw;
      released = stable == HIGH;
      return stable == LOW;
    }
    return false;
  }
};

DebouncedInput plusButton(BTN_PLUS);
DebouncedInput minusButton(BTN_MINUS);
DebouncedInput setButton(BTN_SET);

struct DebouncedSensor {
  uint8_t pin;
  uint8_t activeLevel;
  bool rawActive = false;
  bool active = false;
  bool initialized = false;
  bool armed = false;
  unsigned long changedAt = 0;

  DebouncedSensor(uint8_t inputPin, uint8_t level) : pin(inputPin), activeLevel(level) {}

  void begin() {
    pinMode(pin, INPUT); // GPIO34/35/36 are input-only; external bias resistor required.
    rawActive = active = digitalRead(pin) == activeLevel;
    changedAt = millis();
    initialized = false;
    armed = false;
  }

  bool detected(unsigned long now) {
    const bool value = digitalRead(pin) == activeLevel;
    if (value != rawActive) {
      rawActive = value;
      changedAt = now;
    }
    if (now - changedAt < IR_DEBOUNCE_MS) return false;
    if (!initialized) {
      initialized = true;
      active = rawActive;
      armed = !active;
      return false;
    }
    if (active == rawActive) return false;
    active = rawActive;
    if (!active) {
      armed = true;
      return false;
    }
    const bool event = armed;
    armed = false;
    return event;
  }

  bool clear() const { return initialized && !active && !rawActive; }
};

DebouncedSensor irSensors[IR_COUNT] = {
  {IR_BIN1_PIN, IR_ACTIVE_LEVELS[IR_IDX_BIN1]},
  {IR_BIN2_PIN, IR_ACTIVE_LEVELS[IR_IDX_BIN2]},
  {IR_BIN3_PIN, IR_ACTIVE_LEVELS[IR_IDX_BIN3]}
};

bool allSensorsClear() {
  for (int i = 0; i < IR_COUNT; ++i) {
    if (!irSensors[i].clear()) return false;
  }
  return true;
}


// ==================================================
// VISUAL TELEMETRY (1 Conveyor, 3 Bins, 3 Servos, 3 IRs)
// ==================================================

void publishVisualEvent(const char* event, int station) {
  if (station >= 0 && station <= 3) visualStation = static_cast<uint8_t>(station);
  if (strcmp(event, "SNAPSHOT") != 0 && strcmp(event, "IR_PASS") != 0) visualStage = event;
  if (!MQTT_ENABLED || WiFi.status() != WL_CONNECTED || !mqttClient.connected()) return;
  char weight[24] = "null";
  if (visualClassKnown || (hasWeight && latestWeight <= MAX_VALID_WEIGHT)) {
    snprintf(weight, sizeof(weight), "%.9g",
             static_cast<double>(visualClassKnown ? parcelWeight : latestWeight));
  }
  char reason[64] = {};
  const char* source = systemState == SystemState::ERROR && cycleError ? cycleError : "";
  for (size_t i = 0; source[i] && i + 1 < sizeof(reason); ++i) {
    const char c = source[i];
    reason[i] = c == '"' || c == '\\' || static_cast<unsigned char>(c) < 32 ? ' ' : c;
  }
  char payload[640];
  const int length = snprintf(payload, sizeof(payload),
      "{\"schema\":\"mini-3bin\",\"parcel_id\":\"%s\",\"boot_id\":\"%s\",\"seq\":%lu,\"uptime_ms\":%lu,"
      "\"event\":\"%s\",\"stage\":\"%s\",\"state\":\"%s\",\"class\":\"%s\",\"bin\":%d,"
      "\"weight\":%s,\"threshold\":%.9g,\"station\":%u,\"motor\":%s,\"feeder_active\":%s,"
      "\"gate_active\":%s,\"completed\":%s,\"ready\":%s,\"ir\":[%s,%s,%s],\"reason\":\"%s\"}",
      currentParcelId, parcelSessionId, static_cast<unsigned long>(++visualSequence), millis(),
      event, visualStage, stateName(systemState),
      visualClassKnown ? className(currentClass) : "UNKNOWN",
      visualClassKnown ? static_cast<int>(currentClass) + 1 : 0, weight,
      static_cast<double>(cycleBusy() ? cycleThreshold : threshold),
      static_cast<unsigned int>(visualStation),
      motorRunning ? "true" : "false", feederActive ? "true" : "false",
      gateActive ? "true" : "false", visualCompleted ? "true" : "false",
      readyForParcel ? "true" : "false",
      irSensors[IR_IDX_BIN1].active ? "true" : "false",
      irSensors[IR_IDX_BIN2].active ? "true" : "false",
      irSensors[IR_IDX_BIN3].active ? "true" : "false", reason);
  if (length > 0 && static_cast<size_t>(length) < sizeof(payload)) {
    mqttClient.publish(VISUAL_TOPIC, payload);
  }
  lastVisualAt = millis();
}

void updateVisualTelemetry() {
  if (millis() - lastVisualAt >= VISUAL_HEARTBEAT_MS) publishVisualEvent("SNAPSHOT");
}


// ==================================================
// OLED 0.96" SSD1306 DISPLAY (128x64)
// ==================================================

void drawOledLines(const char* l0, const char* l1, const char* l2, const char* l3) {
  if (!oledAvailable) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);  display.println(l0);
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);
  display.setCursor(0, 16); display.println(l1);
  display.setCursor(0, 32); display.println(l2);
  display.setCursor(0, 48); display.println(l3);
  display.display();
  lastOledRefresh = millis();
}

void showSystem() {
  char l0[32], l1[32], l2[32], l3[32];
  const unsigned long now = millis();
  const float shownT = cycleBusy() ? cycleThreshold : threshold;
  snprintf(l0, sizeof(l0), "MINI SORTER  M:%d", motorRunning ? 1 : 0);

  if (buttonNotice && now - buttonNoticeAt < 1000) {
    snprintf(l1, sizeof(l1), "%s", buttonNotice);
    snprintf(l2, sizeof(l2), "State: %s", stateName(systemState));
    snprintf(l3, sizeof(l3), "T:%.2fkg (0.05-0.19)", threshold);
  } else if (completionStorageFault) {
    snprintf(l1, sizeof(l1), "OUTBOX NVS ERROR");
    snprintf(l2, sizeof(l2), "New box blocked");
    snprintf(l3, sizeof(l3), "Check flash/restart");
  } else if (completedPending) {
    snprintf(l1, sizeof(l1), "SORTED MQTT WAIT");
    snprintf(l2, sizeof(l2), "Saved in NVS");
    snprintf(l3, sizeof(l3), "Retrying publish...");
  } else if (systemState == SystemState::ERROR) {
    snprintf(l1, sizeof(l1), "ERROR STOP (M:0)");
    snprintf(l2, sizeof(l2), "%.21s", cycleError ? cycleError : "FAULT");
    snprintf(l3, sizeof(l3), "Press SET to reset");
  } else {
    if (hasParcelResult || hasWeight) {
      snprintf(l1, sizeof(l1), "W:%.3fkg  T:%.2f",
               hasParcelResult ? parcelWeight : latestWeight, shownT);
    } else {
      snprintf(l1, sizeof(l1), "W:--- kg   T:%.2f", shownT);
    }
    if (hasParcelResult) {
      snprintf(l2, sizeof(l2), "%s -> BIN %d",
               className(currentClass), static_cast<int>(currentClass) + 1);
      snprintf(l3, sizeof(l3), "State: %s", stateName(systemState));
    } else {
      snprintf(l2, sizeof(l2), "State: %s", stateName(systemState));
      snprintf(l3, sizeof(l3), "%s",
               systemState == SystemState::IDLE && !readyForParcel
               ? "Clear scale & 3 IR" : "Place box 30-300g");
    }
  }
  drawOledLines(l0, l1, l2, l3);
}

void showSetting() {
  char l1[32], l2[32];
  snprintf(l1, sizeof(l1), "LIGHT <= %.2f kg", threshold);
  snprintf(l2, sizeof(l2), "NORM  <= %.2f kg", OVERLOAD_THRESHOLD);
  drawOledLines("SET THRESHOLD", l1, l2, "+/- 0.01  SET=SAVE");
}

void showSaved() {
  char l1[32];
  snprintf(l1, sizeof(l1), "T = %.2f kg", threshold);
  drawOledLines("THRESHOLD SAVED", l1, "Ready when clear", "");
}

void showButtonNotice(const char* notice) {
  buttonNotice = notice;
  buttonNoticeAt = millis();
  showSystem();
}

void logThresholdUpdate() {
  Serial.printf("[THRESHOLD] updated: %.2f kg (LIGHT<=%.2f, NORMAL<=%.2f, OVERLOAD<=%.2f)\n",
                threshold, threshold, OVERLOAD_THRESHOLD, MAX_VALID_WEIGHT);
}


// ==================================================
// HX711 READING & STABILITY CHECK
// ==================================================

void updateWeight() {
  hxReady = scale.is_ready();
  if (!scaleCalibrated) {
    sensorFault = "TARE FAILED";
    return;
  }
  const unsigned long now = millis();
  if (hasWeight && now - weightUpdatedAt > WEIGHT_MAX_AGE_MS) {
    hasWeight = false;
    stableCount = 0;
    stableStartedAt = 0;
    stabilityReason = "STALE SAMPLE";
  }
  if (!hxReady) return;

  const long raw = scale.read();
  float value = (static_cast<float>(raw) - scale.get_offset()) / scale.get_scale();
  hasRawSample = true;
  lastRawSample = raw;
  lastMeasuredWeight = value;
  sensorFault = nullptr;
  if (raw == 0x7fffffL || raw == -0x800000L || !isfinite(value)) {
    sensorFault = "ADC / SCALE FAULT";
  } else if (value < -ZERO_NOISE_TOLERANCE) {
    sensorFault = "NEGATIVE LOAD";
  }
  if (sensorFault) {
    hasWeight = false;
    stableCount = 0;
    stableStartedAt = 0;
    stabilityReason = "INVALID SENSOR READING";
    return;
  }
  if (value < 0.0f) value = 0.0f;

  latestWeight = value;
  weightUpdatedAt = now;
  hasWeight = true;
  ++weightSampleId;
  if (systemState == SystemState::WEIGHING && weighingSettled) ++cycleValidSamples;
}

bool checkStableWeight(unsigned long now) {
  if (!hasWeight || now - weightUpdatedAt > WEIGHT_MAX_AGE_MS) {
    stableCount = 0;
    stableStartedAt = 0;
    stabilityReason = hasWeight ? "STALE SAMPLE" : "NO VALID SAMPLE";
    return false;
  }
  if (weightSampleId == lastCheckedSampleId) return false;
  lastCheckedSampleId = weightSampleId;
  ++cycleCheckedSamples;

  const bool outsideWindow = latestWeight < stableMax - STABLE_TOLERANCE ||
                             latestWeight > stableMin + STABLE_TOLERANCE;
  if (stableCount == 0 || outsideWindow) {
    if (stableCount == 0) stabilityReason = "FIRST SAMPLE";
    else {
      stabilityReason = "UNSTABLE WINDOW";
      ++cycleStabilityResets;
    }
    stableMin = stableMax = latestWeight;
    stableCount = 1;
    stableStartedAt = now;
    stableWeightSum = latestWeight;
    stableWeightSamples = 1;
  } else {
    stableMin = min(stableMin, latestWeight);
    stableMax = max(stableMax, latestWeight);
    if (stableCount < STABLE_REQUIRED) ++stableCount;
    stableWeightSum += latestWeight;
    ++stableWeightSamples;
    stabilityReason = stableCount >= STABLE_REQUIRED &&
        now - stableStartedAt >= STABLE_TIME_MS ? "STABLE 1S" : "COLLECTING";
  }
  previousWeight = latestWeight;
  return stableCount >= STABLE_REQUIRED && now - stableStartedAt >= STABLE_TIME_MS;
}


// ==================================================
// FAULT HANDLING & STATE MACHINE
// ==================================================

void showWeightError(const char* reason) {
  logWeightDiagnostics(reason, true);
  stopMotor();
  restAllServos();
  hasParcelResult = false;
  readyForParcel = false;
  cycleError = reason;
  stableCount = 0;
  boxPresentSince = 0;
  weighingSettled = false;
  setSystemState(SystemState::ERROR);
  visualCompleted = false;
  publishVisualEvent("ERROR");
  showSystem();
  Serial.printf("Parcel rejected / ERROR: %s\n", reason);
  Serial.println("[SAFETY] Motor STOPPED, all 3 servos at 90 deg; errored box NOT fed onto belt.");
  Serial.println("[SAFETY] Clear scale & all 3 IR sensors, then press SET to recover to IDLE.");
}

void startFeeding(float weight) {
  if (!validParcelWeight(weight)) {
    showWeightError("BOX LOAD <0.03kg");
    return;
  }
  logWeightDiagnostics("WEIGHT ACCEPTED", true);
  parcelWeight = weight;
  currentClass = classifyWeight(weight);
  const int targetIrIndex = static_cast<int>(currentClass); // 0=BIN1, 1=BIN2, 2=BIN3
  if (!irSensors[targetIrIndex].clear()) {
    showWeightError("TARGET IR BLOCKED");
    return;
  }
  hasParcelResult = true;
  visualClassKnown = true;
  savedVisible = false;
  restAllServos();

  // Ensure conveyor motor is ON & smoothly push parcel off weighing platform with Servo FEEDER.
  setMotor(true);
  setServoTarget(SERVO_IDX_FEEDER, FEEDER_PUSH_ANGLE, FEEDER_STEP_MS);
  feederActive = true;
  feederPhase = FeederPhase::PUSHING;
  phaseStartedAt = millis();
  setSystemState(SystemState::FEEDING);
  publishVisualEvent("CLASSIFIED", 0);
  publishVisualEvent("FEEDER_PUSH", 0);
  Serial.printf("[WEIGHT] %.3f kg\n", weight);
  Serial.printf("[CLASS] %s -> BIN %d\n", className(currentClass),
                static_cast<int>(currentClass) + 1);
  Serial.printf("[FEEDER] SMOOTH PUSH -> angle=%d (%lums/deg), Motor ON\n",
                FEEDER_PUSH_ANGLE, FEEDER_STEP_MS);
  publishParcel(weight, currentClass);
  showSystem();
}

void finishSorting() {
  if (completedPending) return;
  setMotor(true);
  restAllServos();
  hasParcelResult = false;
  readyForParcel = false;
  stableCount = 0;
  boxPresentSince = 0;
  weighingSettled = false;
  setSystemState(SystemState::IDLE);
  showSystem();
}

void completeParcel() {
  if (systemState != SystemState::SORTING || !hasParcelResult || completedQueuedForParcel) return;
  if (currentClass == ParcelClass::OVERLOAD) {
    if (!bin3Confirmed) return;
  } else {
    if (!parcelGateReturned || gateActive || gateReturning) return;
  }
  if (MQTT_ENABLED) {
    if (!queueCompletedEvent()) {
      completionStorageFault = true;
      showWeightError("EVENT OUTBOX ERROR");
      return;
    }
  } else {
    completedQueuedForParcel = true;
  }
  Serial.printf("[PARCEL] Completed ID=%s\n", currentParcelId);
  if (currentClass == ParcelClass::OVERLOAD) {
    Serial.println("[SORT] COMPLETE bin=3 (IR_BIN3 end-station detected & cleared; no in-bin drop sensor)");
  } else {
    Serial.printf("[SORT] COMPLETE bin=%d (diverter sensor cleared; chute entry not directly sensed)\n",
                  static_cast<int>(currentClass) + 1);
  }
  setSystemState(SystemState::SORTED);
  visualCompleted = true;
  publishVisualEvent("SORTED");
  showSystem();
}

void handleBinDetection(int bin, unsigned long now) {
  // bin is 1..3 corresponding to IR_BIN1..IR_BIN3.
  if (systemState == SystemState::WEIGHING) {
    Serial.printf("[IR_BIN%d] Unexpected activation during WEIGHING\n", bin);
    showWeightError("UNEXPECTED BIN IR");
    return;
  }
  // If parcel cleared the scale and reached IR_BIN1 while feeder was finishing return,
  // finalize feeder return and handle the bin edge cleanly.
  if (systemState == SystemState::FEEDING && hasParcelResult &&
      feederPhase != FeederPhase::PUSHING && scaleIsEmpty()) {
    setServoTarget(SERVO_IDX_FEEDER, SERVO_REST_ANGLE, FEEDER_STEP_MS);
    feederActive = false;
    feederPhase = FeederPhase::NONE;
    setSystemState(SystemState::SORTING);
    Serial.println("[SORTING] Fast arrival during feeder clear: handling bin IR.");
  }
  const int destination = static_cast<int>(currentClass) + 1;
  if (systemState != SystemState::SORTING || !hasParcelResult) {
    Serial.printf("[IR_BIN%d] Detected, ignored: no parcel sorting\n", bin);
    return;
  }
  if (bin < destination) {
    Serial.printf("[IR_BIN%d] Detected, ignored: destination BIN %d\n", bin, destination);
    publishVisualEvent("IR_PASS", bin);
    return;
  }
  if (bin > destination) {
    Serial.printf("[IR_BIN%d] OVERSHOOT: parcel for BIN %d reached BIN %d -> ERROR STOP\n",
                  bin, destination, bin);
    showWeightError("OVERSHOOT BIN");
    return;
  }
  if (gatePhase != GatePhase::NONE) {
    Serial.printf("[IR_BIN%d] Detected, ignored: station already handling this parcel\n", bin);
    return;
  }
  if (bin == 3) {
    // OVERLOAD: no servo; keep motor ON until IR_BIN3 clears then stop.
    Serial.println("[IR_BIN3] OVERLOAD parcel arrived at end station (no servo)");
    gatePhase = GatePhase::BIN3_PASSING;
    phaseStartedAt = now;
    publishVisualEvent("BIN_ARRIVED", 3);
    showSystem();
    return;
  }
  // Bin 1 (LIGHT) or Bin 2 (NORMAL): keep motor running & smoothly sweep SG90 to 75 deg diagonal!
  const int servoIdx = (bin == 1) ? SERVO_IDX_LIGHT : SERVO_IDX_NORMAL;
  Serial.printf("[IR_BIN%d] Parcel arrived at diverter -> smooth servo push (belt stays ON)\n", bin);
  setServoTarget(servoIdx, SERVO_PUSH_ANGLE, DIVERTER_PUSH_STEP_MS);
  gateActive = true;
  gatePhase = GatePhase::PUSHING;
  servoActivatedAt = now;
  publishVisualEvent("BIN_ARRIVED", bin);
  publishVisualEvent("SERVO_PUSH", bin);
  Serial.printf("[SERVO_BIN%d] SMOOTH PUSH -> angle=%d (%lums/deg)\n",
                bin, SERVO_PUSH_ANGLE, DIVERTER_PUSH_STEP_MS);
  showSystem();
}

void updateConveyor(unsigned long now) {
  if (systemState == SystemState::FEEDING) {
    if (feederPhase == FeederPhase::PUSHING) {
      if (!servoAtTarget(SERVO_IDX_FEEDER)) {
        phaseStartedAt = now;
        return;
      }
      if (now - phaseStartedAt >= FEEDER_PUSH_MS) {
        setServoTarget(SERVO_IDX_FEEDER, SERVO_REST_ANGLE, FEEDER_STEP_MS);
        feederActive = false;
        feederPhase = FeederPhase::RETURNING;
        phaseStartedAt = now;
        publishVisualEvent("FEEDER_RETURN", 0);
        Serial.printf("[FEEDER] SMOOTH RETURN -> angle=%d (%lums/deg)\n",
                      SERVO_REST_ANGLE, FEEDER_STEP_MS);
        showSystem();
      }
      return;
    }
    if (feederPhase == FeederPhase::RETURNING) {
      if (!servoAtTarget(SERVO_IDX_FEEDER)) {
        phaseStartedAt = now;
        return;
      }
      if (now - phaseStartedAt >= FEEDER_RETURN_MS) {
        feederPhase = FeederPhase::WAITING_CLEAR;
      } else {
        return;
      }
    }
    if (feederPhase == FeederPhase::WAITING_CLEAR) {
      if (scaleIsEmpty()) {
        feederPhase = FeederPhase::NONE;
        setSystemState(SystemState::SORTING);
        Serial.println("[SORTING] Scale empty, feeder resting -> Motor ON waiting target IR.");
        showSystem();
      } else if (now - stateStartedAt >= FEEDER_TIMEOUT_MS) {
        Serial.println("[FEEDING] TIMEOUT: parcel still detected on weighing platform");
        showWeightError("FEEDER STUCK SCALE");
      }
    }
    return;
  }

  if (systemState == SystemState::SORTING) {
    const int binIndex = static_cast<int>(currentClass); // 0=BIN1, 1=BIN2, 2=BIN3
    if (gatePhase == GatePhase::NONE) {
      if (now - stateStartedAt >= TARGET_IR_TIMEOUT_MS) {
        Serial.printf("[IR_BIN%d] TIMEOUT: no target arrival\n", binIndex + 1);
        showWeightError(currentClass == ParcelClass::OVERLOAD
                        ? "BIN3 IR TIMEOUT" : "TARGET IR TIMEOUT");
      }
      return;
    }

    if (gatePhase == GatePhase::STOPPING_BELT) {
      if (now - phaseStartedAt >= MOTOR_STOP_SETTLE_MS) {
        const int servoIdx = (binIndex == 0) ? SERVO_IDX_LIGHT : SERVO_IDX_NORMAL;
        setServoTarget(servoIdx, SERVO_PUSH_ANGLE, DIVERTER_PUSH_STEP_MS);
        gateActive = true;
        gatePhase = GatePhase::PUSHING;
        servoActivatedAt = now;
        publishVisualEvent("SERVO_PUSH", binIndex + 1);
        Serial.printf("[SERVO_BIN%d] SMOOTH PUSH -> angle=%d (%lums/deg)\n",
                      binIndex + 1, SERVO_PUSH_ANGLE, DIVERTER_PUSH_STEP_MS);
        showSystem();
      }
      return;
    }

    if (gatePhase == GatePhase::PUSHING) {
      const int servoIdx = (binIndex == 0) ? SERVO_IDX_LIGHT : SERVO_IDX_NORMAL;
      if (!servoAtTarget(servoIdx)) {
        servoActivatedAt = now;
        return;
      }
      if (now - servoActivatedAt >= SERVO_HOLD_MS) {
        setServoTarget(servoIdx, SERVO_REST_ANGLE, DIVERTER_RETURN_STEP_MS);
        Serial.printf("[SERVO_BIN%d] SMOOTH RETURN -> angle=%d (%lums/deg)\n",
                      binIndex + 1, SERVO_REST_ANGLE, DIVERTER_RETURN_STEP_MS);
        gateActive = false;
        gateReturning = true;
        gatePhase = GatePhase::RETURNING;
        servoActivatedAt = now;
        publishVisualEvent("SERVO_RETURN", binIndex + 1);
        showSystem();
      }
      return;
    }

    if (gatePhase == GatePhase::RETURNING) {
      const int servoIdx = (binIndex == 0) ? SERVO_IDX_LIGHT : SERVO_IDX_NORMAL;
      if (!servoAtTarget(servoIdx)) {
        servoActivatedAt = now;
        return;
      }
      if (now - servoActivatedAt >= SERVO_RETURN_MS) {
        gatePhase = GatePhase::WAITING_CLEAR;
      } else {
        return;
      }
    }

    if (gatePhase == GatePhase::WAITING_CLEAR) {
      if (irSensors[binIndex].clear()) {
        gateReturning = false;
        gatePhase = GatePhase::NONE;
        parcelGateReturned = true;
        completeParcel();
      } else if (now - servoActivatedAt >= SENSOR_CLEAR_TIMEOUT_MS) {
        showWeightError("TARGET IR STUCK");
      }
      return;
    }

    if (gatePhase == GatePhase::BIN3_PASSING) {
      if (irSensors[IR_IDX_BIN3].clear()) {
        gatePhase = GatePhase::BIN3_STOPPING;
        phaseStartedAt = now;
        Serial.println("[IR_BIN3] Cleared -> brief drop wait (belt stays ON)");
      } else if (now - phaseStartedAt >= SENSOR_CLEAR_TIMEOUT_MS) {
        showWeightError("BIN3 IR STUCK");
      }
      return;
    }

    if (gatePhase == GatePhase::BIN3_STOPPING) {
      if (now - phaseStartedAt >= BIN3_DROP_MS) {
        gatePhase = GatePhase::NONE;
        bin3Confirmed = true;
        completeParcel();
      }
      return;
    }
    return;
  }

  if (systemState == SystemState::SORTED && now - stateStartedAt >= SORTED_DISPLAY_MS) {
    if (completedPending) return;
    if (allSensorsClear() && scaleIsEmpty()) finishSorting();
    else if (now - stateStartedAt >= SENSOR_CLEAR_TIMEOUT_MS) showWeightError("CLEAR IR TIMEOUT");
  }
}


// ==================================================
// WIFI & MQTT
// ==================================================

void printWiFiInfo() {
  Serial.println("WiFi CONNECTED!");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
}

void connectWiFi() {
#ifdef REAL_HARDWARE
  if (WIFI_SSID[0] == '\0') {
    wifiConnected = false;
    Serial.println("WiFi SSID empty -> Sorter running in offline mode (set WIFI_SSID for MQTT).");
    return;
  }
#endif
  Serial.print("Connecting WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
#ifdef REAL_HARDWARE
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
#else
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
#endif
  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    Serial.print(".");
    delay(250);
  }
  Serial.println();
  wifiConnected = WiFi.status() == WL_CONNECTED;
  lastWifiReconnect = millis();
  if (wifiConnected) printWiFiInfo();
  else Serial.println("WiFi connection FAILED! Sorter continues offline.");
}

void onMqttMessage(String &topic, String &payload) {
  Serial.printf("[MQTT RX] %s => %s\n", topic.c_str(), payload.c_str());
  if (topic == "group19/parcel/set_threshold") {
    char* end = nullptr;
    const char* start = payload.c_str();
    const float newThreshold = strtof(start, &end);
    while (end && isspace(static_cast<unsigned char>(*end))) ++end;
    if (end != start && end && *end == '\0' && isfinite(newThreshold) &&
        newThreshold >= MIN_THRESHOLD && newThreshold <= MAX_THRESHOLD) {
      threshold = roundf(newThreshold * 100.0f) / 100.0f;
      mqttClient.publish("group19/parcel/threshold", String(threshold, 3));
      logThresholdUpdate();
      if (settingMode) showSetting();
      else if (!savedVisible) showSystem();
    } else {
      Serial.println("Invalid threshold (valid MINI range: 0.05..0.19 kg)!");
    }
  }
}

void connectMQTT() {
  if (!MQTT_ENABLED || WiFi.status() != WL_CONNECTED || mqttClient.connected()) return;
  lastMqttReconnect = millis();
  Serial.print("Connecting MQTT...");
  if (mqttClient.connect(mqttClientId.c_str())) {
    Serial.println(" CONNECTED!");
    mqttClient.subscribe("group19/parcel/set_threshold");
    mqttClient.publish("group19/parcel/threshold", String(threshold, 3));
    mqttClient.publish("group19/parcel/status", stateName(systemState));
    publishVisualEvent("SNAPSHOT");
  } else {
    Serial.printf(" FAILED! err=%d rc=%d\n", mqttClient.lastError(), mqttClient.returnCode());
  }
}

void updateNetwork() {
#ifdef REAL_HARDWARE
  if (WIFI_SSID[0] == '\0') return;
#endif
  const unsigned long now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;
  const bool buttonsQuiet = digitalRead(BTN_SET) == HIGH &&
      digitalRead(BTN_PLUS) == HIGH && digitalRead(BTN_MINUS) == HIGH &&
      setButton.raw == HIGH && plusButton.raw == HIGH && minusButton.raw == HIGH &&
      setButton.stable == HIGH && plusButton.stable == HIGH && minusButton.stable == HIGH &&
      now - setButton.changedAt >= 100 && now - plusButton.changedAt >= 100 &&
      now - minusButton.changedAt >= 100;
  const bool networkSafe = !cycleBusy() || systemState == SystemState::SORTED;
  if (connected != wifiConnected) {
    wifiConnected = connected;
    if (connected) printWiFiInfo();
    else Serial.println("WiFi disconnected. Sorter continues offline.");
  }
  if (!connected) {
    if (networkSafe && !settingMode && buttonsQuiet && now - lastWifiReconnect >= 10000) {
      lastWifiReconnect = now;
      WiFi.reconnect();
    }
    serviceCompletedOutbox();
    return;
  }
  if (!MQTT_ENABLED) return;
  mqttClient.loop();
  if (!mqttClient.connected() && networkSafe && !settingMode && buttonsQuiet &&
      now - lastMqttReconnect >= 5000) {
    connectMQTT();
  }
  serviceCompletedOutbox();
  updateVisualTelemetry();
}

void publishParcel(float weight, ParcelClass parcelClass) {
  if (!MQTT_ENABLED || WiFi.status() != WL_CONNECTED || !mqttClient.connected()) return;
  const bool wOk = mqttClient.publish("group19/parcel/weight", String(weight, 3));
  const bool tOk = mqttClient.publish("group19/parcel/threshold", String(cycleThreshold, 3));
  const bool bOk = mqttClient.publish("group19/parcel/bin", String(static_cast<int>(parcelClass) + 1));
  const bool cOk = mqttClient.publish("group19/parcel/class", className(parcelClass));
  Serial.println(wOk && tOk && bOk && cOk ? "MQTT data published!" : "MQTT parcel publish FAILED!");
}


// ==================================================
// SETUP
// ==================================================

void setup() {
  // SAFE BOOT FIRST: ensure motor is OFF before initializing anything else.
  digitalWrite(MOTOR_PIN, MOTOR_OFF_LEVEL);
  pinMode(MOTOR_PIN, OUTPUT);
  ledcSetup(MOTOR_PWM_CHANNEL, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
  ledcAttachPin(MOTOR_PIN, MOTOR_PWM_CHANNEL);
  ledcWrite(MOTOR_PWM_CHANNEL, 0);
  motorRunning = false;

  Serial.begin(115200);
  Serial.println("[BOOT] MINI Sorter safe motor OFF enforced (GPIO13=LOW)");

  // Attach all 3 SG90 servos to rest angle (FEEDER clear of weighing platform).
  for (int i = 0; i < SERVO_COUNT; ++i) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(SERVO_PINS[i], 500, 2400);
    servoCurrentAngle[i] = SERVO_REST_ANGLE;
    servoTargetAngle[i]  = SERVO_REST_ANGLE;
    servoLastStepAt[i]   = millis();
    servos[i].write(SERVO_REST_ANGLE);
  }

  for (int i = 0; i < IR_COUNT; ++i) irSensors[i].begin();
  pinMode(BTN_PLUS,  INPUT_PULLUP);
  pinMode(BTN_SET,   INPUT_PULLUP);
  pinMode(BTN_MINUS, INPUT_PULLUP);

  // OLED 0.96" SSD1306 (I2C 3.3V native, 0x3C)
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setTimeOut(20);
  oledAvailable = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (oledAvailable) {
    drawOledLines("MINI SORTER", "Booting...", "Motor: OFF", "Keep scale empty");
    Serial.println("OLED SSD1306 READY: 0x3C SDA=21 SCL=22");
  } else {
    Serial.println("OLED SSD1306 not found at 0x3C; continuing headless.");
  }

  // HX711 5kg Load Cell tare FIRST (before 10s WiFi wait, so early slider moves don't corrupt zero!)
  scale.begin(HX_DT, HX_SCK);
  scale.set_scale(CALIBRATION_FACTOR);
  Serial.println("Taring HX711 (keep weighing platform empty)...");
  delay(200);
  if (scale.wait_ready_timeout(1000)) {
    const long zero = scale.read();
    if (zero != 0x7fffffL && zero != -0x800000L) {
      scale.set_offset(zero);
      scaleCalibrated = true;
      Serial.printf("HX711 READY: offset=%ld cal=%.2f\n", zero, CALIBRATION_FACTOR);
    }
  }
  if (!scaleCalibrated) Serial.println("HX711 tare failed!");

  connectWiFi();
  initializeParcelEvents();
  if (MQTT_ENABLED) {
    mqttClientId = "parcel-mini-group19-";
    mqttClientId += String((uint32_t)ESP.getEfuseMac(), HEX);
    mqttClientId += "-" + String(esp_random(), HEX);
    mqttClient.begin(MQTT_HOST, MQTT_PORT, wifiClient);
    mqttClient.onMessage(onMqttMessage);
    mqttClient.setOptions(10, true, 1000);
    connectMQTT();
  }

  if (completionStorageFault) {
    showWeightError("EVENT NVS ERROR");
  } else if (completedPending) {
    setMotor(true);
    restAllServos();
    setSystemState(SystemState::SORTED);
    showSystem();
  } else {
    setMotor(true);
    showSystem();
  }

  Serial.println("========================");
  Serial.println("PARCEL SORTER MINI READY");
#ifdef REAL_HARDWARE
  Serial.printf("[HW CHECK] Mode=REAL_HARDWARE | IR_PIN(34,35,36)=[%d,%d,%d] (1=clear) | BTN(32,14,33)=[%d,%d,%d] (1=idle)\n",
                digitalRead(IR_BIN1_PIN), digitalRead(IR_BIN2_PIN), digitalRead(IR_BIN3_PIN),
                digitalRead(BTN_PLUS), digitalRead(BTN_SET), digitalRead(BTN_MINUS));
#endif
  Serial.printf("Bands: LIGHT 0.03-%.2f | NORMAL <=%.2f | OVERLOAD <=%.2f kg\n",
                threshold, OVERLOAD_THRESHOLD, MAX_VALID_WEIGHT);
  Serial.println("========================");
}


// ==================================================
// MAIN NON-BLOCKING LOOP
// ==================================================

void loop() {
  updateWeight();
  const unsigned long now = millis();
  updateMotor(now);
  updateServos(now);
  const bool plusPressed  = plusButton.pressed(now);
  const bool minusPressed = minusButton.pressed(now);
  const bool setPressed   = setButton.pressed(now);

  bool irDetected[IR_COUNT];
  for (int i = 0; i < IR_COUNT; ++i) irDetected[i] = irSensors[i].detected(now);
  const bool wasBusy = cycleBusy();

  if (setPressed)   Serial.println("[BUTTON] SET pressed");
  if (plusPressed)  Serial.println("[BUTTON] PLUS pressed");
  if (minusPressed) Serial.println("[BUTTON] MINUS pressed");

  // 1. Update timed conveyor/feeder/gate transitions first.
  updateConveyor(now);

  // 2. Process IR_BIN1..3 arrivals.
  for (int bin = 1; bin <= 3; ++bin) {
    if (irDetected[bin - 1]) handleBinDetection(bin, millis());
  }

  // 3. Arming logic in IDLE: requires all 3 IRs clear + empty scale + clean NVS outbox.
  if (systemState == SystemState::IDLE && readyForParcel && !allSensorsClear()) {
    readyForParcel = false;
    boxPresentSince = 0;
  }
  if (systemState == SystemState::IDLE && !settingMode && !readyForParcel &&
      allSensorsClear() && scaleIsEmpty() &&
      completionStoreReady && !completionStorageFault && !completedPending) {
    readyForParcel = true;
    boxPresentSince = 0;
    Serial.println("[READY] Scale empty & all 3 IR sensors clear");
  }

  // 4. Buttons: instant ERROR recovery (SET) + threshold editing.
  if (systemState == SystemState::ERROR) {
    if (setPressed) {
      if (completionStorageFault) {
        showButtonNotice("NVS FAULT");
      } else {
        if (sensorFault != nullptr && scale.wait_ready_timeout(200)) {
          const long zero = scale.read();
          if (zero != 0x7fffffL && zero != -0x800000L) {
            scale.set_offset(zero);
            scaleCalibrated = true;
            sensorFault = nullptr;
            latestWeight = 0.0f;
            hasWeight = true;
            weightUpdatedAt = millis();
            Serial.printf("[ERROR] Re-tared HX711 on SET reset: offset=%ld\n", zero);
          }
        }
        cycleError = nullptr;
        hasParcelResult = false;
        readyForParcel = false;
        stableCount = 0;
        boxPresentSince = 0;
        weighingSettled = false;
        visualClassKnown = false;
        visualCompleted = false;
        currentParcelId[0] = '\0';
        buttonNotice = nullptr;
        setMotor(true);
        restAllServos();
        setSystemState(SystemState::IDLE);
        Serial.println("[ERROR] Reset by operator (SET) -> IDLE");
        showSystem();
      }
    } else if (plusPressed || minusPressed) {
      showButtonNotice("SET TO RESET ERR");
    }
  } else if (wasBusy && (setPressed || plusPressed || minusPressed)) {
    showButtonNotice("BUSY - WAIT");
  } else if (!settingMode && !setPressed && (plusPressed || minusPressed)) {
    showButtonNotice("PRESS SET FIRST");
  } else if (setPressed && !wasBusy) {
    settingMode = !settingMode;
    buttonNotice = nullptr;
    savedVisible = false;
    stableCount = 0;
    boxPresentSince = 0;
    if (settingMode) {
      readyForParcel = false;
      restAllServos();
      hasParcelResult = false;
      cycleError = nullptr;
      setSystemState(SystemState::IDLE);
      showSetting();
    } else {
      if (MQTT_ENABLED && mqttClient.connected()) {
        mqttClient.publish("group19/parcel/threshold", String(threshold, 3));
      }
      Serial.println("[THRESHOLD] saved");
      showSaved();
      savedVisible = true;
      savedAt = now;
    }
  }

  if (savedVisible && now - savedAt >= 1000) {
    savedVisible = false;
    showSystem();
  }

  if (settingMode) {
    if (plusPressed || minusPressed) {
      const float step = plusPressed ? 0.01f : -0.01f;
      threshold = constrain(roundf((threshold + step) * 100.0f) / 100.0f,
                            MIN_THRESHOLD, MAX_THRESHOLD);
      logThresholdUpdate();
      if (MQTT_ENABLED && mqttClient.connected()) {
        mqttClient.publish("group19/parcel/threshold", String(threshold, 3));
      }
      showSetting();
    }
    updateNetwork();
    return;
  }

  // 5. Automatic box detection via Load Cell in IDLE (FEEDER resting clear of scale).
  if (systemState == SystemState::IDLE && !wasBusy && readyForParcel) {
    if (sensorFault) {
      readyForParcel = false;
      showWeightError(sensorFault);
    } else if (hasWeight && latestWeight >= BOX_DETECT_WEIGHT) {
      if (boxPresentSince == 0) {
        boxPresentSince = now;
      } else if (now - boxPresentSince >= BOX_DETECT_DEBOUNCE_MS) {
        if (!assignParcelId()) {
          readyForParcel = false;
          showWeightError("PARCEL ID ERROR");
          return;
        }
        readyForParcel = false;
        boxPresentSince = 0;
        boxEmptySince = 0;
        savedVisible = false;
        hasParcelResult = false;
        cycleError = nullptr;
        buttonNotice = nullptr;
        cycleThreshold = threshold;
        weighingSettled = (SCALE_SETTLE_MS == 0);
        stableMin = stableMax = latestWeight;
        stableCount = 1;
        stableStartedAt = now;
        stableWeightSum = latestWeight;
        stableWeightSamples = 1;
        previousWeight = latestWeight;
        lastCheckedSampleId = weightSampleId;
        cycleValidSamples = 1;
        cycleCheckedSamples = 1;
        cycleStabilityResets = 0;
        stabilityReason = "COLLECTING";
        restAllServos();
        setSystemState(SystemState::WEIGHING);
        publishVisualEvent("SCALE_DETECT", 0);
        Serial.printf("[SCALE] Parcel on scale (%.3f kg) -> waiting %lums constant weight...\n",
                      latestWeight, STABLE_TIME_MS);
        showSystem();
      }
    } else {
      boxPresentSince = 0;
    }
  }

  // 6. Active WEIGHING state: wait until weight is constant (+/-5g) for 1.0s before recording & pushing!
  if (systemState == SystemState::WEIGHING) {
    const unsigned long wNow = millis();
    if (sensorFault) {
      showWeightError(sensorFault);
    } else if (hasWeight && latestWeight < SCALE_EMPTY_WEIGHT) {
      if (boxEmptySince == 0) {
        boxEmptySince = wNow;
      } else if (wNow - boxEmptySince >= BOX_REMOVE_DEBOUNCE_MS) {
        Serial.println("[SCALE] Parcel removed before 1s stability -> returning to IDLE");
        restAllServos();
        hasParcelResult = false;
        visualClassKnown = false;
        visualCompleted = false;
        currentParcelId[0] = '\0';
        stableCount = 0;
        stableStartedAt = 0;
        boxEmptySince = 0;
        setSystemState(SystemState::IDLE);
        showSystem();
      }
    } else {
      boxEmptySince = 0;
      if (!weighingSettled) {
        if (wNow - stateStartedAt >= SCALE_SETTLE_MS) {
          weighingSettled = true;
          stableCount = 0;
          lastCheckedSampleId = weightSampleId;
          stabilityReason = "WAITING POST-SETTLE SAMPLE";
          logWeightDiagnostics("SCALE SETTLED: START WEIGHING", true);
        }
      } else if ((!hasWeight || wNow - weightUpdatedAt > WEIGHT_MAX_AGE_MS) &&
                 wNow - max(stateStartedAt, weightUpdatedAt) >= STABLE_TIMEOUT_MS) {
        showWeightError(cycleValidSamples <= 1 ? "TIMEOUT: NO HX DATA" : "TIMEOUT: STALE DATA");
      } else if (wNow - stateStartedAt >= MAX_UNSTABLE_WEIGHING_MS) {
        showWeightError(cycleStabilityResets > 0 ? "TIMEOUT: UNSTABLE" : "TIMEOUT: TOO FEW SAMPLES");
      } else if (checkStableWeight(wNow)) {
        const float acceptedWeight = stableWeightSum / stableWeightSamples;
        if (acceptedWeight > MAX_VALID_WEIGHT) {
          showWeightError("LOAD ABOVE 0.30kg");
        } else if (validParcelWeight(acceptedWeight)) {
          startFeeding(acceptedWeight);
        } else {
          showWeightError("BOX LOAD <0.03kg");
        }
      }
    }
  }

  logWeightDiagnostics("PERIODIC");
  if (!savedVisible && millis() - lastOledRefresh >= OLED_REFRESH_MS) showSystem();
  updateNetwork();
}
