#include <Arduino.h>
#include <M5Unified.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLEHIDDevice.h>
#include <HIDTypes.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>

static constexpr uint8_t REPORT_ID_KEYBOARD = 1;
static constexpr uint32_t IDLE_SLEEP_MS = 5 * 60 * 1000;
static constexpr gpio_num_t STICKS3_BTN_A_GPIO = GPIO_NUM_11;
static constexpr gpio_num_t STICKS3_BTN_B_GPIO = GPIO_NUM_12;

BLEHIDDevice *hid;
BLECharacteristic *inputKeyboard;
bool bleConnected = false;
uint32_t lastActivityMs = 0;

void markActivity() {
  lastActivityMs = millis();
}

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    bleConnected = true;
    pServer->getAdvertising()->stop();
    markActivity();
  }
  void onDisconnect(BLEServer *pServer) override {
    bleConnected = false;
    pServer->startAdvertising();
  }
};

void prepareSleep() {
  M5.Display.setBrightness(0);
  M5.Display.sleep();
  BLEDevice::deinit(false);
}

void enterDeepSleep() {
  prepareSleep();

#if defined(CONFIG_IDF_TARGET_ESP32S3)
  const uint64_t wakeMask = (1ULL << STICKS3_BTN_A_GPIO) | (1ULL << STICKS3_BTN_B_GPIO);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup(wakeMask, ESP_EXT1_WAKEUP_ANY_LOW));
  ESP_ERROR_CHECK(rtc_gpio_pullup_dis(STICKS3_BTN_A_GPIO));
  ESP_ERROR_CHECK(rtc_gpio_pullup_dis(STICKS3_BTN_B_GPIO));
  ESP_ERROR_CHECK(rtc_gpio_pulldown_en(STICKS3_BTN_A_GPIO));
  ESP_ERROR_CHECK(rtc_gpio_pulldown_en(STICKS3_BTN_B_GPIO));
  while (!digitalRead(static_cast<uint8_t>(STICKS3_BTN_A_GPIO))
      || !digitalRead(static_cast<uint8_t>(STICKS3_BTN_B_GPIO))) {
    delay(10);
  }
  esp_deep_sleep_start();
#else
  M5.Power.deepSleep(0, false);
#endif
}

void sendKeyboard(uint8_t keycode) {
  if (!bleConnected) return;
  markActivity();
  uint8_t report[8] = {0, 0, keycode, 0, 0, 0, 0, 0};
  inputKeyboard->setValue(report, sizeof(report));
  inputKeyboard->notify();
  delay(8);
  uint8_t releaseReport[8] = {0};
  inputKeyboard->setValue(releaseReport, sizeof(releaseReport));
  inputKeyboard->notify();
}

// Mapping:
// BtnA -> NEXT page (Down Arrow)
// BtnB -> PREV page (Up Arrow)
void doNextAction() { sendKeyboard(0x51); } // HID Down Arrow
void doPrevAction() { sendKeyboard(0x52); } // HID Up Arrow

void setupBle() {
  BLEDevice::init("Page Remote");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  hid = new BLEHIDDevice(server);
  inputKeyboard = hid->inputReport(REPORT_ID_KEYBOARD);

  hid->manufacturer()->setValue("M5Stack");
  hid->pnp(0x02, 0xe502, 0xa111, 0x0210);
  hid->hidInfo(0x00, 0x01);

  const uint8_t reportMap[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
    0x85, REPORT_ID_KEYBOARD,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
    0x95, 0x06, 0x75, 0x08,
    0x15, 0x00, 0x26, 0xE7, 0x00,
    0x05, 0x07, 0x19, 0x00, 0x29, 0xE7,
    0x81, 0x00,
    0xC0
  };

  hid->reportMap((uint8_t *)reportMap, sizeof(reportMap));
  hid->startServices();

  BLESecurity *security = new BLESecurity();
  security->setAuthenticationMode(ESP_LE_AUTH_NO_BOND);

  BLEAdvertising *advertising = server->getAdvertising();
  advertising->setAppearance(HID_KEYBOARD);
  advertising->addServiceUUID(hid->hidService()->getUUID());
  advertising->setMinInterval(0x100);  // 160ms (in 0.625ms units)
  advertising->setMaxInterval(0x200);  // 320ms
  advertising->start();
  hid->setBatteryLevel(100);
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

  // Display off
  M5.Display.setBrightness(0);
  M5.Display.sleep();

  setCpuFrequencyMhz(80);

  Serial.begin(115200);
  markActivity();
  setupBle();
}

void loop() {
  M5.update();

  // Verified mapping on M5StickC Plus2 by on-device debug:
  // physical A -> M5.BtnA, physical B -> M5.BtnB
#if defined(ARDUINO_M5STACK_STICKC_PLUS2)
  if (M5.BtnA.wasPressed()) doNextAction(); // physical A
  if (M5.BtnB.wasPressed()) doPrevAction(); // physical B
#else
  if (M5.BtnA.wasPressed()) doNextAction();
  if (M5.BtnB.wasPressed()) doPrevAction();
#endif

  if (millis() - lastActivityMs >= IDLE_SLEEP_MS) {
    enterDeepSleep();
  }

  delay(50);
}
