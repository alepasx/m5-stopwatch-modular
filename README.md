<p align="center"><img src="assets/hero.svg" alt="M5 StopWatch Modular — your watch, your pages, your portfolio" width="100%"></p>
<p align="center">
  <img alt="Version: 0.1.0" src="https://img.shields.io/badge/release-0.1.0-b6e9da">
  <img alt="Android 9+" src="https://img.shields.io/badge/Android-9%2B-b6e9da">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-M5Stack_C152-84b9ff">
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-84b9ff"></a>
</p>
<p align="center"><strong>A personal badge, a useful watch, and a connected home — arranged your way.</strong></p>
<p align="center"><a href="README.it.md">Italiano</a> · <a href="docs/SETUP.md">Get started</a> · <a href="docs/MODULES.md">Build a page</a> · <a href="docs/STATUS.md">Validation status</a></p>

M5 StopWatch Modular is community firmware for the **M5Stack StopWatch C152**, paired with a native **Android 9+** companion. It brings a UserDemo-inspired launcher to the services from StopWatch, with independent native pages, editable layouts and a portfolio badge you can update from your phone.

**This branch is v0.2.0-beta.1**, a test prerelease; v0.1.0 remains the latest stable release.

**Version 0.1.0** is the first stable release, with known limitations: battery percentage is a voltage-based estimate and battery life has not been measured. Key/FIDO is excluded from normal firmware and remains LAB-only. See [validation status](docs/STATUS.md) for physical checks still pending. The illustration above is a design preview; this is not an official M5Stack product.

## Install in a few steps

1. Download the APK and firmware from [release v0.2.0-beta.1](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v0.2.0-beta.1), under **Assets**. Sign into GitHub if the repository is private.
2. **Back up the M5 before your first installation.** With Python and a USB data cable, install esptool, then flash the downloaded image:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install esptool==5.1.2
mkdir -p backups
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 read-flash 0 0x1000000 backups/original-flash.bin
# First installation from another firmware ONLY:
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x0 m5-stopwatch-modular-0.2.0-beta.1-factory.bin
```

For an **existing Modular installation** using the matching partition table and app0, update with the firmware-only file instead; this preserves NVS and LittleFS:

```sh
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x10000 m5-stopwatch-modular-0.2.0-beta.1-firmware.bin
```

Replace the port with your own. On Windows use `.venv\Scripts\python.exe`. If reset/connection fails, see the [1200-baud download and reboot commands](docs/COMMANDS.md#usb-download-mode-quirk-and-reboot). Do not use the factory image for an ordinary update. Storage and the sound pack initialize automatically on first boot.

3. On Android 9+, download **`m5-stopwatch-modular-0.2.0-beta.1.apk`**, open it, and allow installation from your browser. This is a **signed, non-debuggable release APK**. Its private release key is kept outside Git; the public certificate fingerprint is attached to the release. Switching from the previous debug APK requires exporting app data and uninstalling the old app first; later official release APKs can update normally.
4. Open **System → Phone** on the watch, enable pairing, then connect from the app and enter the displayed code.

Full commands, recovery, signing, source builds and publishing are in [COMMANDS.md](docs/COMMANDS.md); the release also includes `INSTALL.txt`, `BUILD-INFO.json` and `SHA256SUMS`.

## Make it yours

- **Arrange your pages:** enable, hide and reorder compiled modules; choose the startup page. Settings survive a reboot.
- **Introduce yourself:** edit your name, two lines, image and portfolio URL; preview the circular card and switch to a full-screen QR. Your badge works without an active phone connection.
- **Keep time:** six clock faces, stopwatch with up to 100 stored laps and CSV export, timer, weekly alarms and Focus/Pomodoro.
- **Connect your home & media:** Home Assistant favorites, MQTT discovery/blueprints, dimmable lights, generic phone/USB-C/HA media control (Spotify, VLC, YouTube, YT Music) and optional phone bridge over HTTPS.
- **Capture ideas:** voice recording, local playback/downloads, sharing and optional offline transcription using an imported Vosk model.
- **Control a computer:** Bluetooth/USB-C presentation remote, USB-C PC media keys, plus USB mouse, scrolling and keyboard input from Android. Supports US and Italian layouts.
- **Explore the hardware:** GPIO Workbench (I/O, PWM/servo, ADC plots, I2C scanner, NeoPixel and UART), IMU, audio spectrum and lucky wheel. GPIO logic is 3.3V; outputs and Grove 5V switch off on page exit unless BG is enabled.
- **Keep personal data private:** ignored local `.env`, synthetic examples, private Android storage and Keystore-protected credentials. No project cloud account.

Native firmware pages require a rebuild to add new code. Enabling or hiding an existing page, or changing your badge, does not. System recovery remains accessible. FIDO is retained only as an explicit experimental LAB build.

## Build from source

You need a C152, a USB data cable, Python/PlatformIO and an Android phone running **9 or newer**. Firmware builds pin PIOArduino, M5Unified, M5GFX, ArduinoJson and LVGL. Android uses Kotlin, Compose and a checked-in Gradle wrapper.

```sh
# From this repository's root
python3 -m venv .venv
.venv/bin/python -m pip install platformio==6.2.0
.venv/bin/pio run -d firmware -e stopwatch
```

**Before the first installation, back up your flash.** Partition layouts differ between upstream projects. See [Setup](docs/SETUP.md) for backup, flashing, storage initialization, pairing and recovery. Do not erase or upload a filesystem as an ordinary update.

Build Android with an installed JDK 21 and Android SDK 35:

```sh
cd android
./gradlew assembleDebug
```

For development builds, the locally debug-signed APK is `android/app/build/outputs/apk/debug/app-debug.apk`. For a Linux machine without the toolchain, [the setup helper](tools/setup_android.py) installs pinned tools in the user's cache. The SDK installer presents its license terms. No personal `.env` is packaged in an APK or public firmware.

On the M5, open **System → Phone**, enable pairing and enter the displayed code in Android's pairing dialog. Then use **Pages**, **Badge**, **Tools** and **Settings** in the companion.

## v0.2.0 beta test build

Download the signed APK and matching firmware from [v0.2.0-beta.1](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v0.2.0-beta.1). This beta is separate from stable v0.1.0.

The `feature/gpio-buzzer` branch expands **GPIO → TEST** on the watch and **Tools → GPIO** on Android: common-anode/cathode RGB LEDs, external-fixture resistance/diode measurements, named light/temperature/humidity sensor drivers and IR receive/transmit. It also includes the buzzer and on-screen power menu. These additions require matching firmware/app builds and external hardware verification; they are not in the published v0.1.0 binaries. See [wiring, supported sensors and limitations](docs/TEST-BOARD.md). The branch also adds an IMU level/acceleration view and power/RAM diagnostics; [the firmware audit](docs/FIRMWARE-AUDIT.md) lists fixes, calibration, test results and outstanding hardware measurements.

## Built with

ESP32-S3 / Arduino-ESP32 **3.3.7** through pinned PIOArduino **55.03.37**, M5Unified **0.2.27**, M5GFX **0.2.34** and ArduinoJson **7.4.2**. The companion uses **Kotlin, Jetpack Compose, Android SDK 35 and JDK 21**, with Android **9+** support. Native pages use M5GFX; the pinned upstream tree retains its LVGL dependency. Exact build configuration and source commit accompany the release in `BUILD-INFO.json`.

## Built for extension

```text
firmware/src/core/        Page lifecycle and M5GFX launcher
firmware/src/modules/     Independent native pages
firmware/src/services/    Shared time, alarms and badge settings
firmware/include/        Portable models and compiled-page catalog
android/app/src/main/    Android UI, BLE, transfers and phone bridge
protocol/                Wire contract and examples
firmware/home_assistant/ MQTT blueprints
```

To add a native page, implement `modular::Page` in its own folder, register its factory and add its catalog entry. Existing StopWatch views remain available through compatibility routes. Background services keep running when you leave a page. See [Modules](docs/MODULES.md) for a complete example and build-time exclusions.

## Verify and contribute

```sh
python3 tools/verify.py --firmware
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
```

[CI](../../actions) builds firmware and Android and runs portable checks. A successful build does not certify Bluetooth, battery life, audio quality or your Home Assistant installation. Read [Contributing](CONTRIBUTING.md), [Privacy](docs/PRIVACY.md) and [Status](docs/STATUS.md) before publishing reports or artifacts.

## Roadmap

- [x] Generated page catalog, lifecycle registry and optional native modules
- [x] Android BLE client, page settings and editable portfolio badge
- [x] Native timer/stopwatch/alarms, Home Assistant bridge, note transfer and USB controls
- [ ] Physical C152 + Android pairing, radio/audio and power measurements
- [ ] Real Home Assistant/media integration validation
- [ ] Signed release artifacts and broader device testing

## Credits and license

Built on [skfallin/StopWatch](https://github.com/skfallin/StopWatch) and inspired by [M5Stack's UserDemo](https://github.com/m5stack/M5StopWatch-UserDemo). The DIY Badge project informed behavior; its original unlicensed code/assets are not included.

Original contributions are MIT licensed. Imported code retains its notices. See [upstream provenance](docs/UPSTREAM.md), [third-party notices](docs/THIRD_PARTY.md) and [LICENSE](LICENSE). M5Stack remains its owner's trademark.
