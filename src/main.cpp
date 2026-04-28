#include <Arduino.h>
#include <BleKeyboard.h>

// M5StickC PLUS2 / M5Stick S3 button pins
// BtnA: front button, BtnB: side button
static constexpr int BTN_A_PIN = 37;
static constexpr int BTN_B_PIN = 39;

// Debounce and repeat behavior
static constexpr uint32_t DEBOUNCE_MS = 35;
static constexpr uint32_t REPEAT_START_MS = 500;
static constexpr uint32_t REPEAT_INTERVAL_MS = 180;

BleKeyboard bleKeyboard("X3 Page Controller", "M5Stack", 100);

struct ButtonState {
  int pin;
  bool stableLevel;
  bool lastRawLevel;
  uint32_t lastEdgeMs;
  bool repeating;
  uint32_t pressedAtMs;
  uint32_t lastRepeatMs;
};

ButtonState btnA{BTN_A_PIN, true, true, 0, false, 0, 0};
ButtonState btnB{BTN_B_PIN, true, true, 0, false, 0, 0};

bool updateButton(ButtonState &b, uint32_t nowMs) {
  bool raw = digitalRead(b.pin);

  if (raw != b.lastRawLevel) {
    b.lastRawLevel = raw;
    b.lastEdgeMs = nowMs;
  }

  bool changed = false;
  if ((nowMs - b.lastEdgeMs) >= DEBOUNCE_MS && b.stableLevel != b.lastRawLevel) {
    b.stableLevel = b.lastRawLevel;
    changed = true;

    if (!b.stableLevel) {
      b.pressedAtMs = nowMs;
      b.lastRepeatMs = nowMs;
      b.repeating = false;
    } else {
      b.repeating = false;
    }
  }

  return changed;
}

void sendPageUp() {
  if (!bleKeyboard.isConnected()) return;
  bleKeyboard.press(KEY_PAGE_UP);
  delay(8);
  bleKeyboard.release(KEY_PAGE_UP);
}

void sendPageDown() {
  if (!bleKeyboard.isConnected()) return;
  bleKeyboard.press(KEY_PAGE_DOWN);
  delay(8);
  bleKeyboard.release(KEY_PAGE_DOWN);
}

void handleRepeat(ButtonState &b, uint32_t nowMs, void (*action)()) {
  if (b.stableLevel) return;  // not pressed

  if (!b.repeating && (nowMs - b.pressedAtMs) >= REPEAT_START_MS) {
    b.repeating = true;
    b.lastRepeatMs = nowMs;
    action();
    return;
  }

  if (b.repeating && (nowMs - b.lastRepeatMs) >= REPEAT_INTERVAL_MS) {
    b.lastRepeatMs = nowMs;
    action();
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BTN_A_PIN, INPUT_PULLUP);
  pinMode(BTN_B_PIN, INPUT_PULLUP);

  bleKeyboard.begin();

  Serial.println("BLE page controller booted.");
  Serial.println("BtnA = Page Up, BtnB = Page Down");
}

void loop() {
  uint32_t now = millis();

  bool aChanged = updateButton(btnA, now);
  bool bChanged = updateButton(btnB, now);

  if (aChanged && !btnA.stableLevel) {
    sendPageUp();
  }
  if (bChanged && !btnB.stableLevel) {
    sendPageDown();
  }

  handleRepeat(btnA, now, sendPageUp);
  handleRepeat(btnB, now, sendPageDown);

  delay(5);
}
