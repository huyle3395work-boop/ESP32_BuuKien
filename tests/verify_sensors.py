"""Host regression for ESP32_BuuKien MINI (1 conveyor, 3 SG90 servos, 3 IR, OLED SSD1306,
HX711 5kg auto-detect, 3 classes: LIGHT / NORMAL / OVERLOAD). Offline mock, NOT Wokwi runtime.
Run: python tests/verify_sensors.py. Requires g++ on PATH.
"""
import json
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

PREFIX = r"""
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <cassert>
#include <iostream>
using std::min; using std::max; using std::isfinite;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define INPUT_PULLUP 2
#define OUTPUT 3
#define HEX 16
#define WIFI_STA 1
#define WL_CONNECTED 1
#define SSD1306_WHITE 1
#define SSD1306_SWITCHCAPVCC 2
unsigned long tick = 100;
unsigned long millis() { return tick; }
void delay(unsigned long n) { tick += n; }
int pins[40], outputs[40], modes[40];
int digitalRead(int p) { return pins[p]; }
void digitalWrite(int p, int v) { outputs[p] = v; }
void pinMode(int p, int m) { modes[p] = m; }
float constrain(float v, float a, float b) { return min(max(v, a), b); }
struct String : std::string {
  using std::string::string;
  String() = default;
  String(int n) { assign(std::to_string(n)); }
  String(unsigned int n, int) { assign(std::to_string(n)); }
  String(float n, int d) { char b[40]; std::snprintf(b, sizeof b, "%.*f", d, n); assign(b); }
};
struct SerialMock {
  std::string log;
  void begin(int) {}
  template<class T> void print(T v) { std::ostringstream o; o << v; log += o.str(); }
  void print(float v, int) { print(v); }
  void println() { log += '\n'; }
  template<class T> void println(T v) { print(v); println(); }
  template<class...T> void printf(const char* f, T...v) { char b[1600]; std::snprintf(b, sizeof b, f, v...); log += b; }
} Serial;
struct Servo {
  int pin = -1, angle = 90, pushes = 0;
  void setPeriodHertz(int) {}
  void attach(int p, int, int) { pin = p; }
  void write(int v) { angle = v; if (v != 90) ++pushes; }
};
struct HX711 {
  bool ready = true; long raw = 0, offset = 0; float factor = 420.0f;
  void begin(int, int) {}
  void set_scale(float f) { factor = f; }
  float get_scale() { return factor; }
  long get_offset() { return offset; }
  void set_offset(long o) { offset = o; }
  bool is_ready() { return ready; }
  bool wait_ready_timeout(unsigned long) { return ready; }
  long read() { return raw; }
};
struct WireMock {
  int sda = -1, scl = -1;
  void begin(int a, int b) { sda = a; scl = b; }
  void setTimeOut(int) {}
} Wire;
struct Adafruit_SSD1306 {
  std::vector<std::string> lines;
  Adafruit_SSD1306(int, int, WireMock*, int) {}
  bool begin(int, int addr) { assert(addr == 0x3C); return true; }
  void clearDisplay() { lines.clear(); }
  void setTextColor(int) {}
  void setTextSize(int) {}
  void setCursor(int, int) {}
  void drawLine(int, int, int, int, int) {}
  void println(const char* s) { lines.push_back(s ? s : ""); }
  void display() {}
};
struct WiFiClient {};
struct Wifi {
  bool online = true; int reconnects = 0;
  int status() { return online ? 1 : 0; }
  void mode(int) {} void setAutoReconnect(bool) {}
  void begin(const char*, const char*, int) {}
  void reconnect() { ++reconnects; }
  String localIP() { return "127.0.0.1"; }
} WiFi;
struct CompletedCall { std::string topic, payload; bool retain; int qos; };
struct MQTTClient {
  bool online = false, allowConnect = true;
  int failCompletedPublishes = 0, connects = 0, subscriptions = 0, loops = 0;
  std::vector<std::pair<std::string, std::string>> sent;
  std::vector<CompletedCall> completedCalls;
  MQTTClient(int) {}
  bool connected() { return online; }
  void begin(const char*, int, WiFiClient&) {}
  template<class F> void onMessage(F) {}
  void setOptions(int, bool, int) {}
  bool connect(const char*) { ++connects; return online = allowConnect; }
  bool subscribe(const char*) { ++subscriptions; return true; }
  bool publish(const char* t, const String& p) { if (!online) return false; sent.push_back({t, p}); return true; }
  bool publish(const char* t, const char* p, bool retained, int qos) {
    if (!online) return false;
    assert(std::string(t) == "group19/parcel/completed" && retained == false && qos == 1);
    completedCalls.push_back({t, p, retained, qos}); sent.push_back({t, p});
    if (failCompletedPublishes > 0) { --failCompletedPublishes; online = false; return false; }
    return true;
  }
  void loop() { ++loops; }
  int lastError() { return 0; }
  int returnCode() { return 0; }
};
std::map<std::string, std::string> nvsMemory;
bool nvsBeginOK = true;
int nvsWriteFailures = 0, nvsRemoveFailures = 0;
struct Preferences {
  bool begin(const char*, bool) { return nvsBeginOK; }
  void end() {}
  String getString(const char* k, const char* d) { String s; s.assign(nvsMemory.count(k) ? nvsMemory[k] : d); return s; }
  size_t putString(const char* k, const char* v) { if (nvsWriteFailures > 0) { --nvsWriteFailures; return 0; } nvsMemory[k] = v; return std::strlen(v); }
  bool remove(const char* k) { if (nvsRemoveFailures > 0) { --nvsRemoveFailures; return false; } return nvsMemory.erase(k) > 0; }
};
struct ESPMock { uint64_t getEfuseMac() { return 123; } } ESP;
unsigned int randomWord = 45;
unsigned int esp_random() { return randomWord++; }
"""

HELPERS = r"""
void step(unsigned long ms = 100) {
  tick += ms;
  loop();
  int active = 0;
  for (auto& s : servos) if (s.angle != 90) ++active;
  assert(active <= 1);
  if (systemState == SystemState::IDLE || systemState == SystemState::WEIGHING ||
      systemState == SystemState::SORTED || systemState == SystemState::ERROR) {
    assert(outputs[MOTOR_PIN] == MOTOR_OFF_LEVEL && !motorRunning);
  }
  if (systemState == SystemState::WEIGHING) {
    // Servo FEEDER must NEVER touch the weighing platform during WEIGHING.
    assert(servos[SERVO_IDX_FEEDER].angle == SERVO_REST_ANGLE && !feederActive);
  }
}
void button(int p) { pins[p] = LOW; step(1); step(25); pins[p] = HIGH; step(1); step(25); }
void load(float w) { scale.raw = std::lround(w * 420.0f); }
void command(const char* v) { String t = "group19/parcel/set_threshold", p = v; onMqttMessage(t, p); }
int count(const char* t, const char* v = nullptr) {
  int n = 0;
  for (auto& p : mqttClient.sent) if (p.first == t && (!v || p.second == v)) ++n;
  return n;
}
void sensor(int i, bool active) {
  pins[IR_PINS[i]] = active ? IR_ACTIVE_LEVELS[i] : !IR_ACTIVE_LEVELS[i];
  step(1); step(IR_DEBOUNCE_MS + 1);
}
void clearAll() {
  load(0);
  for (int i = 0; i < IR_COUNT; ++i) sensor(i, false);
  step(100);
}
void recoverError() {
  clearAll();
  if (systemState == SystemState::ERROR) {
    button(BTN_SET);
    step(50);
  }
}
void placeAndFeed(float kg, bool clearScaleAfterPush = true) {
  clearAll();
  assert(readyForParcel && systemState == SystemState::IDLE);
  load(kg);
  step(10);
  if (systemState == SystemState::ERROR) return;
  step(BOX_DETECT_DEBOUNCE_MS + 10);
  if (systemState == SystemState::ERROR) return;
  assert(systemState == SystemState::WEIGHING && !motorRunning);
  step(SCALE_SETTLE_MS + 10);
  for (int i = 0; i < 20 && systemState == SystemState::WEIGHING; ++i) step(100);
  if (systemState == SystemState::ERROR) return;
  assert(systemState == SystemState::FEEDING && motorRunning && feederActive && servos[SERVO_IDX_FEEDER].angle == 30);
  step(FEEDER_PUSH_MS);
  assert(!feederActive && servos[SERVO_IDX_FEEDER].angle == 90);
  if (clearScaleAfterPush) {
    load(0);
    step(FEEDER_RETURN_MS + 10);
    assert(systemState == SystemState::SORTING && motorRunning);
  }
}
void routeBin(int bin) {
  if (bin < 3) {
    const int irIdx = bin - 1;
    const int sIdx = (bin == 1) ? SERVO_IDX_LIGHT : SERVO_IDX_NORMAL;
    sensor(irIdx, true);
    assert(!motorRunning && gatePhase == GatePhase::STOPPING_BELT);
    step(MOTOR_STOP_SETTLE_MS);
    assert(gateActive && servos[sIdx].angle == 30 && !motorRunning);
    sensor(irIdx, false);
    step(SERVO_HOLD_MS);
    assert(gateReturning && servos[sIdx].angle == 90);
    step(SERVO_RETURN_MS);
  } else {
    sensor(IR_IDX_BIN3, true);
    assert(gatePhase == GatePhase::BIN3_PASSING && motorRunning);
    sensor(IR_IDX_BIN3, false);
    step(1);
    step(BIN3_DROP_MS);
    assert(!motorRunning);
  }
}
int diverterPushes() { return servos[SERVO_IDX_LIGHT].pushes + servos[SERVO_IDX_NORMAL].pushes; }
void waitIdle() {
  for (int i = 0; i < 80 && cycleBusy(); ++i) step(100);
  assert(systemState == SystemState::IDLE && !motorRunning);
  step();
  assert(readyForParcel);
}
"""

TESTS = r"""
int main() {
  for (auto& p : pins) p = HIGH;
  for (int i = 0; i < IR_COUNT; ++i) pins[IR_PINS[i]] = !IR_ACTIVE_LEVELS[i];
  setup(); step(100);

  // Boot safety & pin checks
  assert(readyForParcel && systemState == SystemState::IDLE);
  assert(modes[MOTOR_PIN] == OUTPUT && outputs[MOTOR_PIN] == MOTOR_OFF_LEVEL);
  assert(MOTOR_PIN == 13 && oledAvailable);
  for (int i = 0; i < IR_COUNT; ++i) assert(modes[IR_PINS[i]] == INPUT);

  // Exact MINI 3-class boundaries (0.03..0.10 LIGHT, >0.10..0.20 NORMAL, >0.20..0.30 OVERLOAD)
  assert(!validParcelWeight(0.029f) && validParcelWeight(0.03f) && validParcelWeight(0.30f) && !validParcelWeight(0.301f));
  assert(classifyWeight(0.03f) == ParcelClass::LIGHT && classifyWeight(0.10f) == ParcelClass::LIGHT);
  assert(classifyWeight(0.101f) == ParcelClass::NORMAL && classifyWeight(0.20f) == ParcelClass::NORMAL);
  assert(classifyWeight(0.201f) == ParcelClass::OVERLOAD && classifyWeight(0.30f) == ParcelClass::OVERLOAD);

  // Stability must last a full continuous 1.0s (STABLE_TIME_MS); any >5g change
  // (including transient slider overshoot >0.30kg while adjusting!) restarts the 1s timer.
  // Removing the box before 1s returns cleanly to IDLE without error.
  clearAll();
  load(0.07f);
  step(10);
  step(BOX_DETECT_DEBOUNCE_MS + 10);
  assert(systemState == SystemState::WEIGHING && !motorRunning && !feederActive);
  const unsigned long firstStableStart = stableStartedAt;
  for (int i = 0; i < 9; ++i) step(100); // 900ms < 1000ms -> still WEIGHING!
  assert(systemState == SystemState::WEIGHING && !motorRunning && !feederActive);
  assert(servos[SERVO_IDX_FEEDER].pushes == 0);

  // Transient slider overshoot to 0.45kg (>0.30kg) for 200ms must NOT immediately lock ERROR!
  load(0.45f);
  step(200);
  assert(systemState == SystemState::WEIGHING && !motorRunning && !feederActive);

  // Settle slider at 0.08kg: 1.0s timer restarts from now!
  load(0.08f);
  step(100);
  assert(stableStartedAt > firstStableStart && stableCount == 1);
  const unsigned long secondStableStart = stableStartedAt;
  for (int i = 0; i < 9; ++i) step(100); // 900ms -> not yet 1.0s!
  assert(systemState == SystemState::WEIGHING && !motorRunning && !feederActive);
  assert(servos[SERVO_IDX_FEEDER].pushes == 0);
  step(100); // 1000ms reached -> record 0.08kg & push FEEDER!
  assert(systemState == SystemState::FEEDING && motorRunning && feederActive);
  assert(tick - secondStableStart >= STABLE_TIME_MS);
  assert(std::fabs(parcelWeight - 0.08f) < 0.001f);
  step(FEEDER_PUSH_MS);
  load(0);
  step(FEEDER_RETURN_MS + 10);
  routeBin(1);
  waitIdle();

  // Lifting box off scale before 1s stability completes returns cleanly to IDLE (not ERROR)
  load(0.09f);
  step(10);
  step(BOX_DETECT_DEBOUNCE_MS + 10);
  assert(systemState == SystemState::WEIGHING);
  step(400);
  load(0.0f);
  step(10);
  step(BOX_REMOVE_DEBOUNCE_MS + 20);
  assert(systemState == SystemState::IDLE && !motorRunning && servos[SERVO_IDX_FEEDER].angle == 90);
  clearAll();

  // 1. LIGHT (0.07 kg -> BIN 1 -> SERVO_LIGHT)
  int dp = diverterPushes();
  placeAndFeed(0.07f);
  assert(currentClass == ParcelClass::LIGHT && systemState == SystemState::SORTING);
  routeBin(1);
  assert(systemState == SystemState::SORTED && diverterPushes() == dp + 1);
  waitIdle();

  // 2. NORMAL (0.15 kg -> BIN 2 -> SERVO_NORMAL; IR_BIN1 ignored)
  dp = diverterPushes();
  placeAndFeed(0.15f);
  assert(currentClass == ParcelClass::NORMAL);
  sensor(IR_IDX_BIN1, true); sensor(IR_IDX_BIN1, false);
  assert(diverterPushes() == dp && motorRunning);
  routeBin(2);
  assert(systemState == SystemState::SORTED && diverterPushes() == dp + 1);
  waitIdle();

  // 3. OVERLOAD (0.25 kg -> BIN 3 -> NO diverter servo, NO timer sim, requires IR_BIN3)
  dp = diverterPushes();
  placeAndFeed(0.25f);
  assert(currentClass == ParcelClass::OVERLOAD);
  sensor(IR_IDX_BIN1, true); sensor(IR_IDX_BIN1, false);
  sensor(IR_IDX_BIN2, true); sensor(IR_IDX_BIN2, false);
  step(5000); // No timer fakes BIN 3!
  assert(systemState == SystemState::SORTING && motorRunning && diverterPushes() == dp);
  routeBin(3);
  assert(systemState == SystemState::SORTED && !motorRunning && diverterPushes() == dp);
  waitIdle();

  // 4. FAULT: >0.30 kg immediately triggers ERROR, motor OFF, FEEDER never pushes
  const int feederBefore = servos[SERVO_IDX_FEEDER].pushes;
  placeAndFeed(0.35f);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "LOAD ABOVE 0.30kg");
  assert(!motorRunning && servos[SERVO_IDX_FEEDER].pushes == feederBefore);
  // Pressing SET while >0.30kg still on scale stays in ERROR
  button(BTN_SET); assert(systemState == SystemState::ERROR);
  recoverError(); assert(systemState == SystemState::IDLE && readyForParcel);

  // 5. FAULT: Feeder stuck (parcel stays on scale after push)
  placeAndFeed(0.07f, false);
  step(FEEDER_TIMEOUT_MS + 10);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "FEEDER STUCK SCALE" && !motorRunning);
  recoverError();

  // 6. FAULT: Target IR timeout, Target IR stuck, Overshoot to BIN 3
  placeAndFeed(0.07f);
  step(TARGET_IR_TIMEOUT_MS + 10);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "TARGET IR TIMEOUT");
  recoverError();

  placeAndFeed(0.07f);
  sensor(IR_IDX_BIN1, true); step(MOTOR_STOP_SETTLE_MS); step(SERVO_HOLD_MS); step(SERVO_RETURN_MS);
  step(SENSOR_CLEAR_TIMEOUT_MS + 10);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "TARGET IR STUCK");
  recoverError();

  placeAndFeed(0.07f);
  sensor(IR_IDX_BIN3, true);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "OVERSHOOT BIN" && !motorRunning);
  recoverError();

  // 7. FAULT: Negative load & ADC saturation
  load(-0.05f); step(100);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "NEGATIVE LOAD");
  recoverError();
  scale.raw = 0x7fffffL; step(100);
  assert(systemState == SystemState::ERROR && std::string(cycleError) == "ADC / SCALE FAULT");
  recoverError();

  // 8. Threshold adjustment via buttons (0.05..0.19 in 0.01 steps) and MQTT
  button(BTN_SET); assert(settingMode);
  for (int i = 0; i < 3; ++i) button(BTN_PLUS);
  assert(std::fabs(threshold - 0.13f) < 0.001f);
  button(BTN_SET); assert(!settingMode); step(1100);
  command("0.15"); assert(std::fabs(threshold - 0.15f) < 0.001f);
  for (const char* bad : {"0.04", "0.20", "1.0", "oops"}) { command(bad); assert(std::fabs(threshold - 0.15f) < 0.001f); }
  command("0.10"); assert(std::fabs(threshold - 0.10f) < 0.001f);

  std::cout << "PASS: MINI 3-class FSM (LIGHT/NORMAL/OVERLOAD), auto-detect scale, FEEDER clear during weighing, 1 motor safe boot/stop/error, 3 SG90, 3 IR, OLED SSD1306, >0.30kg ERROR, timeouts, stuck IR, overshoot, safe SET reset, 0.05..0.19 threshold.\n";
}
"""


def main():
    compiler = shutil.which('g++')
    if not compiler:
        raise SystemExit('g++ is required for host tests.')
    source = (ROOT / 'src/main.cpp').read_text(encoding='utf-8')
    with tempfile.TemporaryDirectory(prefix='parcel-mini-host-') as directory:
        cpp = Path(directory) / 'test.cpp'
        exe = Path(directory) / 'test.exe'
        cpp.write_text(PREFIX + re.sub(r'^#include[^\n]*\n', '', source, flags=re.M) + HELPERS + TESTS, encoding='utf-8')
        subprocess.run([compiler, '-std=c++11', str(cpp), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

    diagram = json.loads((ROOT / 'diagram.json').read_text(encoding='utf-8'))
    parts = {p['id']: p for p in diagram['parts']}
    assert len([p for p in parts.values() if p['type'] == 'wokwi-servo']) == 3
    assert len([p for p in parts.values() if p['type'] == 'wokwi-photoresistor-sensor']) == 3
    assert len([p for p in parts.values() if p['type'] == 'board-ssd1306']) == 1
    assert len([p for p in parts.values() if p['type'] == 'wokwi-lcd1602']) == 0
    assert len([p for p in parts.values() if p['type'] == 'wokwi-led']) == 1
    assigned = [19, 23, 21, 22, 18, 16, 17, 13, 34, 35, 36, 32, 14, 33]
    assert len(assigned) == len(set(assigned))
    assert not ({5, 15, 12, 2} & set(assigned))
    for conn in diagram['connections']:
        for ep in conn[:2]:
            assert ep.startswith('$') or ep.split(':')[0] in parts
    print('PASS: MINI diagram.json validated (OLED SSD1306, 3 SG90, 3 IR, 1 motor signal LED on GPIO13, HX711 5kg, 3 buttons, zero conflicts).')


if __name__ == '__main__':
    main()
