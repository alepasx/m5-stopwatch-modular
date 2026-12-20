Test prerelease for the USB remote pointer. **v1.0.0 remains the latest stable release.** Firmware/app version: **1.1.0-beta.1**, Android version code **7**.

## What changed

- Android **Tools → USB** now sends compact mouse packets on the existing authenticated BLE fast channel, instead of requesting USB status and a complete JSON reply for each drag event. Fractional movement is accumulated; pending movement is bounded and expires. Reliable click, keyboard and scroll controls remain available.
- Optional **Air mouse** uses the phone's gyroscope. Hold the pointing area while rotating; release to reposition. Choose remote grip (screen facing up) or upright grip, adjust sensitivity and use Stop/recenter. Gyroscope-free phones keep the touchpad. Sensors/stream stop when the USB page is paused or closed.
- Firmware drops stale BLE-queued motion and coalesces movement into one expiring report, keeping reliable key/click press/release reports separate and prioritized.
- GATT writes are serialized between binary motion and JSON chunks; mouse packets do not wait for JSON replies. Queued movement expires during congestion, and cancelled JSON requests finish their line before allowing another request.

## Install and try

Download the signed `m5-stopwatch-modular-1.1.0-beta.1.apk` under Assets. It uses the official release certificate and updates v1.0.0 without uninstalling. A previous debug-key app still needs data export and a one-time uninstall before switching certificates.

The new APK already works with the fast mouse characteristic in v1.0.0 firmware; install matching beta firmware for the watch-side queue/expiry improvements. For an existing matching Modular installation using app0, flash `m5-stopwatch-modular-1.1.0-beta.1-firmware.bin` at **0x10000** to preserve NVS and LittleFS. The factory image at **0x0** is only for a first installation from another firmware, after backup. Attached INSTALL.txt has the complete commands.

Pair the app, connect M5 to the PC with a USB data cable, open **USB Bridge / Ponte USB** on M5, then **Tools → USB** on Android. [Grip instructions and hardware test procedure](https://github.com/alepasx/m5-stopwatch-modular/blob/v1.1.0-beta.1/docs/USB-POINTER.md).

## Validation and limits

Full/minimal/LAB firmware builds, sanitized host models, all nineteen Python firmware regressions, Android **29 tests** with zero failures/skips, debug/release lint and assembly, badge/QR interoperability and native alignment checks pass locally. The new tests cover fractional/coalesced/expired motion, gyro axes/grips/filter reset, API 28/35 GATT serialization, independent JSON replies and cancellation boundaries.

Physical latency, subjective fluidity, axis directions, sensor jitter, battery effect and phone/PC-specific BLE behavior still need real hardware testing. A 16 ms scheduling target is not a measured end-to-end delay. This is a relative gyro air mouse; no optical Wii sensor bar or absolute screen tracking is provided. No hardware flash was performed while preparing this prerelease. Existing battery and LAB-only Key/FIDO limitations remain.
