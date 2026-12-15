# Alpha status

Version: `0.1.0-alpha.1`. Scope: C152 firmware, Android 9+ companion, configurable portfolio badge and the inherited StopWatch integrations.

## Implemented

- Separate repository with private `.env` excluded before configuration was created.
- LVGL launcher, generated page catalog and lifecycle registry for independent native pages.
- Optional IMU, spectrum, FluidBox and wheel pages; full and minimal build environments.
- Shared timer/stopwatch/Focus and up to 16 persisted weekly alarms; 100 stopwatch laps and Android CSV export.
- Android BLE client with authenticated bonding, queued GATT writes, UTF-8 reassembly, reconnection and foreground connection service.
- Android page layout/startup editor, portfolio card/image/QR editor, GIF upload and two local profile presets.
- BLE and certificate-pinned local HTTPS transfers; recording archive/playback/share and optional offline Vosk transcription.
- Home Assistant/MQTT configuration, phone WebSocket bridge, Spotify controls and USB Bridge/Slide routes.
- English/Italian README, contribution/privacy/module guides and build/test CI configuration.

## Validation — 15 December 2026

- Complete 16 MiB original flash backup read and SHA-256 checked outside Git. No new firmware flashed.
- Full firmware build passes: application about 2.85 MB of the 4 MiB slot, static RAM about 29% of the reported 320 KiB budget. Minimal and explicit LAB builds also pass on the same source revision.
- 13 portable C++ regression executables pass with address/undefined-behavior sanitizers, including weekly alarms and badge publication failure/reset boundaries.
- Firmware QR layout/encoding test passes: URL up to 192 bytes, integer pixels, ECC M, at least four white modules of quiet zone. Android ZXing successfully decodes the actual firmware-generated fixture.
- Android-generated RGB565/zlib badge successfully parsed by the actual firmware SWB1 parser on the host.
- 16 Android/JVM tests pass with zero failures and zero skips, including app startup on simulated API 28 and API 35 and foreground-service continuity during an API 31 reconnect. Management forms and weekday controls are also checked on 320 dp-wide API 28/35 layouts. APK compilation and Android lint pass; lint retains advisory warnings, not errors.
- Six packaged 64-bit native libraries pass ELF/ZIP alignment checks for 16 KiB page sizes.
- Authored Python tools compile, localization catalogs match their sources, ignored private paths are checked and staged files have no high-confidence credential matches.
- Installable development APK, firmware and factory images plus SHA-256 checksums are generated into ignored `dist/`. These are local development artifacts; no signed production release or remote CI run is claimed.

## Remaining physical/integration checks

The USB device became unavailable after the backup; no new firmware has been flashed in this session. A connected C152 is required to verify boot, graphics/byte order, touch, RTC, audio, storage, USB HID and radio concurrency. A real Android phone is required for pairing, large transfers, reconnect/background behavior and native transcription. Home Assistant/Spotify require a configured real installation.

Compatibility tests on simulated Android APIs do not replace physical radio, power or native audio tests. CI configuration does not mean a remote workflow has run. The repository is prepared for an initially private GitHub push; no public visibility change is implicit.

Known implementation boundaries: imported StopWatch views retain compatibility handlers; native extension pages use the registry. The firmware does not protect secrets against flash extraction. Native Vosk/model support must be checked on the actual Android CPU/page-size configuration.

No battery-life measurement, signed production release, Play Store distribution or companion OTA updater is claimed. FIDO remains opt-in LAB only.
