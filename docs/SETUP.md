# Setup and recovery

## Build

Hardware: M5Stack StopWatch C152, ESP32-S3, 16 MiB flash / 8 MiB PSRAM. Other M5 devices are not supported.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install platformio==6.2.0
.venv/bin/pio run -d firmware -e stopwatch
```

For ready-built APK/firmware and copyable install/update commands, start with [COMMANDS.md](COMMANDS.md).

The `stopwatch-minimal` environment excludes IMU, spectrum, wheel and GPIO pages. `stopwatch-lab` explicitly enables the inherited experimental FIDO implementation; it is not suitable for protecting important accounts.

## Keep configuration private

```sh
cp .env.example .env
chmod 600 .env
```

Set `DEVICE_PORT` and `PRIVATE_DATA_DIR` to local values. Put backup files and personal images outside the repository. `.env` is development configuration, not a way to include passwords in distributable binaries. Badge content and credentials are configured from the app.

## Backup before a first installation

```sh
python3 tools/device.py inspect
python3 tools/device.py backup
```

The helper reads `.env`, stores device information, flash data and SHA-256 metadata under the private directory, and does not print unique device identifiers. Restore the entire original flash only to the same device:

```sh
python3 tools/device.py restore
```

Restoring replaces the current device contents with that backup. Backup files may contain credentials, recordings and personal content: they never belong in Git, a release or an issue attachment.

## Flash

After a verified backup, build and upload:

```sh
.venv/bin/pio run -d firmware -e stopwatch --target upload --upload-port /dev/ttyACM0
```

Replace the port with your own. The first installation from another firmware changes the partition layout; do not assume its files and settings will migrate. This project retains StopWatch's two 4 MiB app slots and LittleFS archive. Uninitialized LittleFS storage initializes automatically on its first boot. Later mount failures do not silently reformat previously initialized storage. Manual formatting in **System → Diagnostics → Storage / RAM** erases the archive and is not an update step.

The normal firmware bundles and installs the Microclick UI sound pack. Sound can be disabled in settings; built-in tones remain the fallback. The imported optional sound installer is described in `firmware/docs/SETUP.md`.

To recover from an unresponsive app, enter the device's USB download mode using its power/reset control, then restore the verified original flash. Keep the backup until you have validated the new installation.

## Android

Use JDK 17 or 21 (JDK 21 is supported by the pinned Gradle toolchain), Android SDK 35 and build-tools 35.0.0. Configure `ANDROID_HOME` or ignored `android/local.properties`. On Linux, `python3 tools/setup_android.py` can install the pinned SDK tools and Gradle in the user's cache. The SDK installer presents its license terms; install manually if you prefer.

```sh
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

This produces a development APK signed by your local Android debug key. Official v0.1.0 uses a separate private release key; see [release signing and migration](COMMANDS.md#private-release-signing). Never distribute unsigned APKs as installable releases.

1. On the M5 open System → Phone and enable the displayed pairing code.
2. In the app choose Device → Find StopWatch and select your M5.
3. Enter the code in Android's system pairing dialog.
4. Allow the nearby-device permissions. On Android 9–11, BLE scanning also needs the system Location switch and the location permission. On newer Android versions the app uses Bluetooth scan/connect permissions.
5. Keep the connection notification available for the optional phone bridge. Android/OEM battery policies can interrupt background use; check the status before relying on remote commands.

## Badge

Open Badge in the app. Edit name, two lines, portfolio URL and QR timeout; choose an image and accent, then publish. The preview is round like the display. Text limits are UTF-8 byte limits and are validated before upload. The app preserves two local profile presets. Card uploads stage profile and image together. The previous image is retained until one NVS commit selects the new pair, so an interrupted update preserves a consistent badge.

On the M5 press B or tap to show the QR. Press again or wait for timeout to return. GIF mode displays an animation in place of the card. Publishing a new card returns to portfolio mode. The watch retains the rendered card; the original editable photo stays on your phone. After reinstalling the app, choose the source image again if you want to recompose the card.

## Media Manager & Home Assistant

The **Media** page controls Spotify, VLC, YouTube, YT Music and other players across three modes (**Auto**, **Phone**, **USB PC**, and **HA**):

- **Phone (Android BLE):** works out of the box for play/pause/next/previous/volume; optionally grant Notification Access in the Android companion (**Tools → Media**) for live titles, player names and active session switching.
- **USB PC (HID Consumer Control):** plug the M5 into a computer with a data cable to send native OS media/volume keys directly to desktop Spotify, VLC, YouTube or YT Music.
- **Home Assistant (optional):** use the generic `stopwatch_media.yaml` or Spotify `stopwatch_spotify.yaml` blueprints in `firmware/home_assistant/blueprints/`; setup details are in `firmware/home_assistant/README.md`. Configure a broker and your Home Assistant installation in app Settings. Use TLS outside a trusted LAN.

For the Android remote bridge, enter an HTTPS Home Assistant URL and a token with the permissions required by the blueprint/WebSocket workflow. The bridge subscribes to correlated MQTT results before publishing, verifies subscription readiness and publishes state-changing commands once. An uncertain result requires checking the entity state before manually retrying. Credentials are encrypted with an Android Keystore key.

## Offline transcription

Import an official Vosk language-model ZIP in Tools → Notes, then download a recording and choose Transcribe offline. Models are not bundled, auto-downloaded or uploaded to a cloud service. Choose the correct language and review each model's license. See [Vosk models](https://alphacephei.com/vosk/models). Device speed and native-library support vary; playback/download/share work independently of transcription.
