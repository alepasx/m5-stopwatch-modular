# Installation, build and release commands

Target: **M5Stack StopWatch C152 only**, 16 MiB flash / 8 MiB PSRAM. Release: **0.2.0-beta.1**. Android: **9+**, version code **4**.

## Download and install the Android app

Open [v0.2.0-beta.1 on GitHub](https://github.com/alepasx/m5-stopwatch-modular/releases/tag/v0.2.0-beta.1), expand **Assets**, and download `m5-stopwatch-modular-0.2.0-beta.1.apk`. If the repository is private, sign into GitHub first. Open the APK on your phone and allow installation from your browser when Android asks.

Official signed v0.1.0 users can update this APK without uninstalling; the release certificate is unchanged.

This APK is **signed with the project's private release certificate**, not unsigned and not the earlier Android debug certificate. `APK-CERTIFICATE.txt` provides the public certificate fingerprint. It is a non-debuggable release build distributed for direct installation; it is not a Play Store package.

**Switching from the old test/debug APK:** export your settings and copy any app-local recordings/images you want to keep, uninstall the old app, and install the release APK. Android will not install one certificate over a different certificate. Uninstalling deletes the phone app's local data. Future releases signed with this same release key can update normally. Uninstalling the phone app does not erase the watch.

On the watch open **System → Phone**, start pairing, and enter the watch's code in the Android pairing dialog.

## Flash downloaded firmware

Use a USB data cable. Replace `/dev/ttyACM0` with the actual port (`COM5` on Windows, for example). Run the following in a directory containing the downloaded release files. On Windows use `.venv\Scripts\python.exe` instead of `.venv/bin/python`.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install esptool==5.1.2
mkdir -p backups
```

### 1. Back up before the first installation

```sh
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 read-flash 0 0x1000000 backups/original-flash.bin
```

Store that backup privately; it can contain credentials. `backups/` is ignored in this repository. Do not upload backups to GitHub. From a source checkout, `python3 tools/device.py backup` is the alternative that also records a checksum under the private directory configured in `.env`.

### 2. First installation from another firmware

After backing up, use the factory image:

```sh
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x0 m5-stopwatch-modular-0.2.0-beta.1-factory.bin
```

The factory image installs this project's partition table and overwrites the configuration region. It is for a first installation, not an ordinary update. LittleFS initializes on its first successful boot; the Microclick sound pack installs automatically.

### 3. Update an existing Modular installation

For USB-installed Modular firmware using the matching partition table and app0:

```sh
.venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x10000 m5-stopwatch-modular-0.2.0-beta.1-firmware.bin
```

This writes the application without erasing NVS or LittleFS. If another OTA tool has switched the active application slot, use the matching active slot instead. Companion OTA updating is not provided. Do not use the factory image, `erase-flash`, or `uploadfs` for an ordinary update.

### USB download-mode quirk and reboot

If automatic reset cannot connect while the app is running, close serial monitors and touch the USB serial port at 1200 baud before retrying:

```sh
.venv/bin/python -c "import serial; s=serial.Serial('/dev/ttyACM0',1200); s.dtr=False; s.close()"
```

Wait for the port to reappear, then run the intended backup/flash command. The device's physical download/reset procedure is the fallback; see [firmware setup](../firmware/docs/SETUP.md). If a successful upload leaves it in download mode:

```sh
.venv/bin/python -m esptool --port /dev/ttyACM0 --before no-reset --after watchdog-reset read-mac
```

### Verify downloaded files

On Linux, in the directory containing **all** downloaded assets:

```sh
sha256sum -c SHA256SUMS
```

`SHA256SUMS` includes the APK, firmware, support images, public signing certificate, installation instructions and `BUILD-INFO.json`. The latter identifies the source commit and firmware configuration.

## Build from source

Use Python/PlatformIO, JDK **21**, Android SDK **35** and Build Tools **35.0.0**. The Linux setup helper is `python3 tools/setup_android.py`. SDK installation requires accepting Google's license terms.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install platformio==6.2.0 esptool==5.1.2
.venv/bin/pio run -d firmware -e stopwatch
.venv/bin/pio run -d firmware -e stopwatch-minimal
# Experimental Key/FIDO, test accounts only; not included in the normal release:
.venv/bin/pio run -d firmware -e stopwatch-lab
```

The minimal build excludes IMU, spectrum, wheel and GPIO. The full normal build has 16 pages; LAB adds Key/FIDO. Battery percentage is approximate and no measured runtime is claimed.

For Android debug builds (signed with your local Android debug key):

```sh
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
```

APK: `android/app/build/outputs/apk/debug/app-debug.apk` from the repository root.

### Private release signing

Only the release maintainer's original key can sign compatible official updates. A fresh key creates a separate installation identity. Keep both the keystore and its credentials backed up privately: losing them prevents compatible updates to installed apps.

To create your own key, from the repository root:

```sh
mkdir -p .private
chmod 700 .private
keytool -genkeypair -keystore .private/android-release.jks -storetype JKS -alias m5-stopwatch-modular -keyalg RSA -keysize 3072 -validity 10000 -dname 'CN=M5 StopWatch Modular'
chmod 600 .private/android-release.jks
cp .env.example .env  # First setup only: do not overwrite an existing .env.
chmod 600 .env
```

Set these fields in ignored `.env` using your keytool passwords (or supply the same names as environment variables):

```dotenv
ANDROID_SIGNING_STORE_FILE=.private/android-release.jks
ANDROID_SIGNING_STORE_PASSWORD=your-private-store-password
ANDROID_SIGNING_KEY_ALIAS=m5-stopwatch-modular
ANDROID_SIGNING_KEY_PASSWORD=your-private-key-password
```

Do not commit a populated `.env` or keystore. The build reads only those signing fields; they are not app resources. Without signing configuration, a local `assembleRelease` produces an unsigned APK that is not an installable official release. Packaging with `--release` requires the signed `app-release.apk` and verifies its signature.

```sh
cd android
./gradlew testDebugUnitTest lintRelease assembleRelease
```

APK: `android/app/build/outputs/apk/release/app-release.apk` from the repository root.

## Verify, package and publish

Set `JAVA_HOME` to your JDK 21 installation, put its `bin` directory on `PATH`, and set `ANDROID_HOME` to the SDK root. From the repository root:

```sh
.venv/bin/python tools/verify.py --firmware --android --release
.venv/bin/python firmware/tests/power_test.py
.venv/bin/python firmware/tests/quiet_test.py
.venv/bin/python firmware/tests/scene_test.py
.venv/bin/python firmware/tests/launcher_settings_test.py
.venv/bin/python firmware/tests/menu_labels_test.py
.venv/bin/python firmware/tests/localization_test.py
.venv/bin/python tools/package.py --release
```

Artifacts are written to ignored `dist/`. Review [validation status](STATUS.md); automated checks do not replace physical tests. Commit only source/docs, then push the current branch using `python3 tools/publish.py` (reads `GITHUB_TOKEN` from ignored `.env`). For a new release, use authenticated GitHub CLI:

```sh
gh release create v0.2.0-beta.1 --target feature/gpio-buzzer --prerelease --latest=false --title 'M5 StopWatch Modular v0.2.0-beta.1' --notes-file docs/RELEASE-0.2.0-beta.1.md dist/m5-stopwatch-modular-0.2.0-beta.1.apk dist/m5-stopwatch-modular-0.2.0-beta.1-firmware.bin dist/m5-stopwatch-modular-0.2.0-beta.1-factory.bin dist/bootloader.bin dist/partitions.bin dist/boot_app0.bin dist/SHA256SUMS dist/INSTALL.txt dist/BUILD-INFO.json dist/APK-CERTIFICATE.txt dist/THIRD-PARTY-NOTICES.txt
```

Bump the firmware version and Android version name together for later releases, and increase the Android version code. Never publish `.env`, private signing keys, device backups or user content.
