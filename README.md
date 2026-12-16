<p align="center"><img src="assets/hero.svg" alt="M5 StopWatch Modular — your watch, your pages, your portfolio" width="100%"></p>
<p align="center">
  <img alt="Status: alpha" src="https://img.shields.io/badge/status-alpha-f6b26b">
  <img alt="Android 9+" src="https://img.shields.io/badge/Android-9%2B-b6e9da">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-M5Stack_C152-84b9ff">
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-84b9ff"></a>
</p>
<p align="center"><strong>A personal badge, a useful watch, and a connected home — arranged your way.</strong></p>
<p align="center"><a href="README.it.md">Italiano</a> · <a href="docs/SETUP.md">Get started</a> · <a href="docs/MODULES.md">Build a page</a> · <a href="docs/STATUS.md">Validation status</a></p>

M5 StopWatch Modular is community firmware for the **M5Stack StopWatch C152**, paired with a native **Android 9+** companion. It brings a UserDemo-inspired launcher to the services from StopWatch, with independent native pages, editable layouts and a portfolio badge you can update from your phone.

This is an **alpha implementation**. Compilation, host tests, Android runtime checks and physical hardware validation are reported separately in [Status](docs/STATUS.md). The illustration above is a design preview. This is not an official M5Stack product.

## GPIO test build

The `test/gpio-workbench` branch includes firmware **0.1.0-gpio-test.1** and the matching Android app (version code 3). Download the APK from [the test prerelease](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v0.1.0-gpio-test.1); on your phone, open **Assets**, download the `.apk`, and allow installation from your browser when Android asks. The repository is private, so sign into GitHub first. This development APK uses the same local signing key as the previous local build.

New **GPIO** on the watch and **Tools → GPIO** on Android provide digital I/O, pulses, PWM/servo, ADC1 voltage plots, a Grove I2C scanner, NeoPixel patterns and a UART monitor. Outputs and Grove 5V turn off when leaving the watch page by default; enabling **BG** keeps them active. GPIO logic is 3.3V only. External pin signals and PC Bluetooth presentation pairing still require physical testing.

**Slide** now advertises a Bluetooth keyboard named `<device name> Slide`. Open Slide, pair from the PC Bluetooth settings, then use the previous/next controls or blackout. Slide temporarily disconnects the Android companion; leaving it restores the phone service. USB-C presentation control remains available.

This build also fixes badge upload paths/stack usage, initializes storage on first boot and bundles the Microclick sound pack. Main remains separate from this test branch.

## Make it yours

- **Arrange your pages:** enable, hide and reorder compiled modules; choose the startup page. Settings survive a reboot.
- **Introduce yourself:** edit your name, two lines, image and portfolio URL; preview the circular card and switch to a full-screen QR. Your badge works without an active phone connection.
- **Keep time:** six clock faces, stopwatch with up to 100 stored laps and CSV export, timer, weekly alarms and Focus/Pomodoro.
- **Connect your home & media:** Home Assistant favorites, MQTT discovery/blueprints, dimmable lights, generic phone/USB-C/HA media control (Spotify, VLC, YouTube, YT Music) and optional phone bridge over HTTPS.
- **Capture ideas:** voice recording, local playback/downloads, sharing and optional offline transcription using an imported Vosk model.
- **Control a computer:** standalone presentation remote, USB-C PC media keys, plus USB mouse, scrolling and keyboard input from Android. Supports US and Italian layouts.
- **Explore the hardware:** IMU, audio spectrum and lucky wheel are separate optional pages.
- **Keep personal data private:** ignored local `.env`, synthetic examples, private Android storage and Keystore-protected credentials. No project cloud account.

Native firmware pages require a rebuild to add new code. Enabling or hiding an existing page, or changing your badge, does not. System recovery remains accessible. FIDO is retained only as an explicit experimental LAB build.

## Get started

You need a C152, a USB data cable, Python/PlatformIO and an Android phone running **9 or newer**. Firmware builds pin PIOArduino, M5Unified, M5GFX, ArduinoJson and LVGL. Android uses Kotlin, Compose and a checked-in Gradle wrapper.

```sh
# From this repository's root
python3 -m venv .venv
.venv/bin/python -m pip install platformio==6.2.0
.venv/bin/pio run -d firmware -e stopwatch
```

**Before the first installation, back up your flash.** Partition layouts differ between upstream projects. See [Setup](docs/SETUP.md) for backup, flashing, storage initialization, pairing and recovery. Do not erase or upload a filesystem as an ordinary update.

Build Android with an installed JDK 17 or 21 and Android SDK 35:

```sh
cd android
./gradlew assembleDebug
```

The installable development APK is `android/app/build/outputs/apk/debug/app-debug.apk`. For a Linux machine without the toolchain, [the setup helper](tools/setup_android.py) installs pinned tools in the user's cache. The SDK installer presents its license terms. No personal `.env` is packaged in an APK or public firmware.

On the M5, open **System → Phone**, enable pairing and enter the displayed code in Android's pairing dialog. Then use **Pages**, **Badge**, **Tools** and **Settings** in the companion.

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
