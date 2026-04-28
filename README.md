# m5stick-ble-remote

This firmware turns your M5Stick device into a BLE keyboard remote for XTEINK eink readers:
- `BtnA` sends `Down Arrow` (next page)
- `BtnB` sends `Up Arrow` (previous page)
- Screen stays off after boot

Compatibility note:
- Confirmed working on: M5Stick S3 + XTEINK X3.
- Confirmed working on: M5StickC Plus2 + XTEINK X3.
- XTEINK X4 is not tested yet, but it should work if X4 accepts the same BLE HID arrow-key input.

## 1) Build & Flash

Prerequisite: PlatformIO (VSCode extension or CLI).

```bash
pio run -t upload
```

Optional serial monitor:

```bash
pio device monitor -b 115200
```

## 2) Pair with X3

1. Power on your M5Stick device with this firmware.
2. On X3, open Bluetooth settings and search devices.
3. Pair with `Page Remote`.
4. Open an ebook and test button paging.

## 3) Arduino CLI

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
