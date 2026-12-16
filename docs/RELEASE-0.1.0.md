First stable release of **M5 StopWatch Modular**, firmware for M5Stack StopWatch C152 with an Android 9+ companion.

Both firmware and app report **0.1.0** (Android version code **4**).

## Download and install

- **Android:** download `m5-stopwatch-modular-0.1.0.apk` from Assets and open it on your phone. It is a **signed, non-debuggable release APK**. If the repository is private, sign into GitHub first.
- **Previous debug APK users:** this release has a new dedicated signing certificate. Export app settings and copy app-local files you want to keep, uninstall the old debug app, then install this release. Uninstalling deletes the phone app's local data; watch data is unaffected. Future official releases use this same release key for normal updates.
- **M5 firmware:** use the `-factory.bin` at address `0x0` only for first installation after a private backup. For an existing matching Modular installation using app0, use `-firmware.bin` at `0x10000` to preserve settings and files. Never factory-flash an ordinary update.
- Full copyable instructions: [COMMANDS.md](https://github.com/alepasx/m5-stopwatch-modular/blob/v0.1.0/docs/COMMANDS.md). `INSTALL.txt` is also attached.

## Included

- Modular launcher with 16 pages in the normal build, editable page order and startup page, four layouts and three status styles.
- Editable portfolio badge, image/GIF upload and full-screen QR.
- Clock faces, stopwatch/laps/CSV, timer, weekly alarms and Focus/Pomodoro.
- Voice notes, local transfer/playback/share and optional offline transcription.
- Home Assistant/MQTT and phone relay; generic media controls for phone, USB-C and HA.
- USB Bridge mouse/keyboard/media control and Bluetooth/USB-C presentation remote.
- GPIO Workbench: I/O, pulses, PWM/servo, ADC plots, I2C scanner, NeoPixel and UART. Default Safe-Off on page exit; optional explicit background mode. GPIO logic is 3.3V only.
- Badge storage/stack fixes, first-boot storage initialization, bundled Microclick sound pack and power LED disabled.

## Known limits

- Battery percentage is approximate and can fluctuate, especially during charging or changing load. Runtime and current draw have not been measured. No battery calibration or charger settings change is included.
- **Key/FIDO is excluded from normal firmware and launcher.** The separate LAB build remains an experimental, test-account-only authenticator.
- Actual PC Bluetooth presentation pairing, external GPIO signals, USB Bridge user testing and remaining phone/Home Assistant integrations still require physical validation. A stable release label does not certify those uncompleted checks. See [STATUS.md](https://github.com/alepasx/m5-stopwatch-modular/blob/v0.1.0/docs/STATUS.md).
- No companion OTA updater or Play Store distribution.

## Built with and verification

Pinned PIOArduino 55.03.37 / Arduino-ESP32 3.3.7, M5Unified 0.2.27, M5GFX 0.2.34, ArduinoJson 7.4.2; Kotlin/Jetpack Compose, Android SDK 35 and JDK 21.

Local validation covers all three firmware builds, sanitized C++ model/catalog tests, Python regressions, 17 Android tests, debug/release lint and APK builds, native library alignment and release APK signature verification. Existing C152 test firmware was flashed with hash verification; this release has not been newly flashed as part of packaging.

Attached `BUILD-INFO.json` records the source commit/build configuration; `APK-CERTIFICATE.txt` records the public signing certificate; `SHA256SUMS` verifies all attached files. Private signing keys, `.env`, device backups and personal content are excluded.
