# m5stick-ble-remote

This firmware turns your M5Stick device into a BLE keyboard remote for XTEINK eink readers:
- `BtnA` sends `Down Arrow` (next page)
- `BtnB` sends `Up Arrow` (previous page)
- Screen stays off after boot
- Low power: CPU at 80MHz, unused peripherals disabled, slow BLE advertising
- BLE device name: `Page Remote`

Compatibility note:
- Confirmed working on: M5Stick S3 + XTEINK X3 (Arduino + PlatformIO build paths).
- Confirmed working on: M5StickC Plus2 + XTEINK X3 (Arduino + PlatformIO build paths).
- XTEINK X4 is not tested yet, but it should work if X4 accepts the same BLE HID arrow-key input.

## 1) Firmware Paths

This repo contains two firmware entry points:
- Arduino sketch path: `arduino/m5stick_ble_remote/m5stick_ble_remote.ino`
- PlatformIO path: `src/main.cpp`

Both are validated with:
- `BtnA` => next page (`Down Arrow`)
- `BtnB` => previous page (`Up Arrow`)

## 2) Build & Flash (PlatformIO)

Prerequisite: PlatformIO (VSCode extension or CLI).

M5Stick S3 / S3-compatible env:
```bash
pio run -e m5stack-stamps3 -t upload --upload-port /dev/cu.usbmodem3101
```

M5StickC Plus2 test env:
```bash
pio run -e m5stick-c-plus2-test -t upload --upload-port /dev/cu.usbserial-58640016391
```

Optional serial monitor:

```bash
pio device monitor -b 115200
```

## 3) Pair with X3

1. Power on your M5Stick device with this firmware.
2. On X3, open Bluetooth settings and search devices.
3. Pair with `Page Remote`.
4. Open an ebook and test button paging.

## 4) Build & Flash (Arduino CLI)

Compile (M5Stick S3):

```bash
arduino-cli compile --clean -b m5stack:esp32:m5stack_sticks3 ./arduino/m5stick_ble_remote
```

Upload (M5Stick S3):

```bash
arduino-cli upload -p /dev/cu.usbmodem3101 -b m5stack:esp32:m5stack_sticks3 ./arduino/m5stick_ble_remote
```

Compile (M5StickC Plus2):

```bash
arduino-cli compile --clean -b m5stack:esp32:m5stack_stickc_plus2 ./arduino/m5stick_ble_remote
```

Upload (M5StickC Plus2):

```bash
arduino-cli upload -p /dev/cu.usbmodemXXXX -b m5stack:esp32:m5stack_stickc_plus2 ./arduino/m5stick_ble_remote
```
