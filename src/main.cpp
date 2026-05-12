#include <Arduino.h>
#include <BleKeyboard.h>
#include <BLEDevice.h>
#include <M5Unified.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>

BleKeyboard bleKeyboard("Page Remote", "M5Stack", 100);

static constexpr uint32_t kIdleSleepMs = 5 * 60 * 1000;
static constexpr gpio_num_t kStickS3BtnAGpio = GPIO_NUM_11;
static constexpr gpio_num_t kStickS3BtnBGpio = GPIO_NUM_12;

uint32_t lastActivityMs = 0;

void markActivity() {
  lastActivityMs = millis();
}

void prepareSleep() {
  M5.Display.setBrightness(0);
  M5.Display.sleep();
  BLEDevice::deinit(false);
}

void enterDeepSleep() {
  prepareSleep();

#if defined(CONFIG_IDF_TARGET_ESP32S3)
  const uint64_t wakeMask = (1ULL << kStickS3BtnAGpio) | (1ULL << kStickS3BtnBGpio);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup(wakeMask, ESP_EXT1_WAKEUP_ANY_LOW));
  ESP_ERROR_CHECK(rtc_gpio_pullup_dis(kStickS3BtnAGpio));
  ESP_ERROR_CHECK(rtc_gpio_pullup_dis(kStickS3BtnBGpio));
  ESP_ERROR_CHECK(rtc_gpio_pulldown_en(kStickS3BtnAGpio));
  ESP_ERROR_CHECK(rtc_gpio_pulldown_en(kStickS3BtnBGpio));
  while (!digitalRead(static_cast<uint8_t>(kStickS3BtnAGpio))
      || !digitalRead(static_cast<uint8_t>(kStickS3BtnBGpio))) {
    delay(10);
  }
  esp_deep_sleep_start();
#else
  M5.Power.deepSleep(0, false);
#endif
}

void sendPrev() {
  if (!bleKeyboard.isConnected()) return;
  markActivity();
  bleKeyboard.press(KEY_UP_ARROW);
  delay(8);
  bleKeyboard.release(KEY_UP_ARROW);
}

void sendNext() {
  if (!bleKeyboard.isConnected()) return;
  markActivity();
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
  markActivity();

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

  if (millis() - lastActivityMs >= kIdleSleepMs) {
    enterDeepSleep();
  }
  delay(50);
}
