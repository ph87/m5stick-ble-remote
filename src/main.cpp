#include <Arduino.h>
#include <BleKeyboard.h>
#include <BLEDevice.h>
#include <M5Unified.h>

BleKeyboard bleKeyboard("Page Remote", "M5Stack", 100);
void sendPrev() {
  if (!bleKeyboard.isConnected()) return;
  bleKeyboard.press(KEY_UP_ARROW);
  delay(8);
  bleKeyboard.release(KEY_UP_ARROW);
}

void sendNext() {
  if (!bleKeyboard.isConnected()) return;
  bleKeyboard.press(KEY_DOWN_ARROW);
  delay(8);
  bleKeyboard.release(KEY_DOWN_ARROW);
}

void setup() {
  auto cfg = M5.config();
  cfg.internal_imu = false;
  cfg.internal_rtc = false;
  cfg.internal_mic = false;
  cfg.internal_spk = false;
  cfg.output_power = false;
  cfg.clear_display = false;
  M5.begin(cfg);

  M5.Display.setBrightness(0);
  M5.Display.sleep();

  Serial.begin(115200);
  setCpuFrequencyMhz(80);

  bleKeyboard.begin();

  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->setMinInterval(0x100);
  pAdv->setMaxInterval(0x200);

  Serial.println("BLE page controller booted.");
  Serial.println("BtnA = NEXT(Down), BtnB = PREV(Up)");
}

void loop() {
  M5.update();

#if defined(ARDUINO_M5STACK_STICKC_PLUS2)
  if (M5.BtnA.wasPressed()) sendNext(); // physical A
  if (M5.BtnB.wasPressed()) sendPrev(); // physical B
#else
  if (M5.BtnA.wasPressed()) sendNext();
  if (M5.BtnB.wasPressed()) sendPrev();
#endif
  delay(50);
}
