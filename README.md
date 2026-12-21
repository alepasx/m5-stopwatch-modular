<p align="center"><img src="assets/hero.png" alt="M5 StopWatch Modular — your watch, your pages, your portfolio" width="100%"></p>
<p align="center">
  <img alt="Version: 1.0.0" src="https://img.shields.io/badge/release-1.0.0-b6e9da">
  <img alt="Android 9+" src="https://img.shields.io/badge/Android-9%2B-b6e9da">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-M5Stack_C152-84b9ff">
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-84b9ff"></a>
</p>
<p align="center"><strong>A personal badge, a useful watch, and a connected home — arranged your way.</strong></p>
<p align="center"><a href="README.it.md">Italiano</a> · <a href="docs/SETUP.md">Get started</a> · <a href="docs/MODULES.md">Build a page</a> · <a href="docs/STATUS.md">Validation status</a></p>

M5 StopWatch Modular is community firmware for the **M5Stack StopWatch C152**, paired with a native **Android 9+** companion. It brings a UserDemo-inspired launcher to the services from StopWatch, with independent native pages, editable layouts and a portfolio badge you can update from your phone.

**Version 1.0.0** brings the modular launcher, Android companion and expanded electronics workbench into the stable channel. Battery percentage remains an approximate voltage-based estimate; battery life has not been measured. Key/FIDO is excluded from normal firmware and remains LAB-only. See [validation status](docs/STATUS.md) for physical checks still pending. The banner above composites a hardware photo with a rendered firmware Home screen; this is not an official M5Stack product.

## Development preview: USB pointer

This branch prepares **1.1.0-beta.1** with a faster USB touchpad and a gyroscope air mouse in Android **Tools → USB**. The latest published stable remains v1.0.0; these changes need real phone/M5/PC latency and sensor testing. See [setup, grips and test procedure](docs/USB-POINTER.md).

## Install in a few steps

1. Download the APK and firmware from [release v1.0.0](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v1.0.0), under **Assets**. Sign into GitHub if the repository is private.
2. **Back up the M5 before your first installation.** With Python and a USB data cable, install esptool, then flash the downloaded image:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install esptool==5.1.2
mkdir -p backups
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 read-flash 0 0x1000000 backups/original-flash.bin
# First installation from another firmware ONLY:
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x0 m5-stopwatch-modular-1.0.0-factory.bin
```

For an **existing Modular installation** using the matching partition table and app0, update with the firmware-only file instead; this preserves NVS and LittleFS:

```sh
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x10000 m5-stopwatch-modular-1.0.0-firmware.bin
```

Replace the port with your own. On Windows use `.venv\Scripts\python.exe`. If reset/connection fails, see the [1200-baud download and reboot commands](docs/COMMANDS.md#usb-download-mode-quirk-and-reboot). Do not use the factory image for an ordinary update. Storage and the sound pack initialize automatically on first boot.

3. On Android 9+, download **`m5-stopwatch-modular-1.0.0.apk`**, open it, and allow installation from your browser. This is a **signed, non-debuggable release APK**. Its private release key is kept outside Git; the public certificate fingerprint is attached to the release. Switching from the previous debug APK requires exporting app data and uninstalling the old app first; later official release APKs can update normally.
4. Open **System → Phone** on the watch, enable pairing, then connect from the app and enter the displayed code.

Full commands, recovery, signing, source builds and publishing are in [COMMANDS.md](docs/COMMANDS.md); the release also includes `INSTALL.txt`, `BUILD-INFO.json` and `SHA256SUMS`.

## Make it yours

- **Arrange your pages:** enable, hide and reorder compiled modules; choose the startup page. Settings survive a reboot.
- **Introduce yourself:** edit your name, two lines, image and portfolio URL; preview the circular card and switch to a full-screen QR. Your badge works without an active phone connection.
- **Keep time:** six clock faces, stopwatch with up to 100 stored laps and CSV export, timer, weekly alarms and Focus/Pomodoro.
- **Connect your home & media:** Home Assistant favorites, MQTT discovery/blueprints, dimmable lights, generic phone/USB-C/HA media control (Spotify, VLC, YouTube, YT Music) and optional phone bridge over HTTPS.
- **Capture ideas:** voice recording, local playback/downloads, sharing and optional offline transcription using an imported Vosk model.
- **Control a computer:** Bluetooth/USB-C presentation remote, USB-C PC media keys, plus USB mouse, scrolling and keyboard input from Android. Supports US and Italian layouts. Direct Bluetooth Slide uses JustWorks pairing and does not currently enforce encryption before key delivery; use it for slide controls, not secrets.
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

## Electronics workbench and motion tools

The matching v1 firmware and app include **GPIO → TEST** / **Tools → GPIO**: common-anode/cathode four-leg RGB LEDs, buzzer tones, external-fixture resistance/diode measurements, DHT11/DHT22, SHT3x, AHT20 and BH1750 readers, analog/digital levels and IR capture/transmit. These need suitable external components; the watch is not a calibrated multimeter or a universal digital-sensor decoder. Read [wiring and limits](docs/TEST-BOARD.md) before connecting a fixture.

The IMU page adds a level, saved relative zero/gyro bias and acceleration in g/m/s² with a labelled gravity-removed estimate. Reliable speed and altitude need external positioning/pressure sources. Swipe down → **Power** provides screen off and confirmed restart/shutdown. [The firmware audit](docs/FIRMWARE-AUDIT.md) documents power/RAM changes, calibration and the remaining physical measurements.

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
python3 -m pip install -r firmware/requirements-dev.txt
python3 tools/verify.py --firmware
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
```

[CI](https://github.com/alepasx/m5-stopwatch-modular/actions) builds firmware and Android and runs portable checks. A successful build does not certify Bluetooth, battery life, audio quality or your Home Assistant installation. Read [Contributing](CONTRIBUTING.md), [Privacy](docs/PRIVACY.md) and [Status](docs/STATUS.md) before publishing reports or artifacts.

## Roadmap

See [next priorities and validation targets](docs/ROADMAP.md) for battery calibration, Bluetooth Slide hardening and hardware profiling.

- [x] Generated page catalog, lifecycle registry and optional native modules
- [x] Android BLE client, page settings and editable portfolio badge
- [x] Native timer/stopwatch/alarms, Home Assistant bridge, note transfer and USB controls
- [ ] Physical C152 + Android pairing, radio/audio and power measurements
- [ ] Real Home Assistant/media integration validation
- [x] Signed release APK, firmware, install instructions and checksums
- [ ] Broader phone/device testing, measured power profiles and repeated BLE/transfer stress tests

## Credits and license

Built on [skfallin/StopWatch](https://github.com/skfallin/StopWatch) and inspired by [M5Stack's UserDemo](https://github.com/m5stack/M5StopWatch-UserDemo). The DIY Badge project informed behavior; its original unlicensed code/assets are not included.

Original contributions are MIT licensed. Imported code retains its notices. See [upstream provenance](docs/UPSTREAM.md), [third-party notices](docs/THIRD_PARTY.md) and [LICENSE](LICENSE). M5Stack remains its owner's trademark.
