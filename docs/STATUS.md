# Validation status

## Current stable v1.1.0 — 21 December 2026

Android version code **8**, release certificate unchanged. Promotes the faster USB pointer and gyroscope air mouse after positive user testing of the flashed beta. Includes all normal v1.0.0 features. See [release notes](RELEASE-1.1.0.md). Automated verification covers 29 Android tests, host models and nineteen Python regressions; measured latency/current, broader compatibility and fixture validation remain pending. No new flash is part of stable packaging.

The entries below preserve prior version-specific verification history.

Current stable release: **1.0.0**, Android version code **6**. Includes all normal v0.1.0 features and the expanded electronics workbench, buzzer/power menu, IMU level/acceleration and resource-audit fixes from v0.2.0-beta.1. See [release notes](RELEASE-1.0.0.md), [wiring](TEST-BOARD.md), [audit](FIRMWARE-AUDIT.md) and [next priorities](ROADMAP.md).

## v1.0.0 verification — 18 December 2026

- Full, minimal and LAB firmware builds pass. Full firmware reports approximately 30.1% static RAM and 65.6% of the 4 MiB app slot; these are build figures, not runtime heap or measured battery consumption.
- Portable C++ models and normal/minimal/LAB catalog checks pass with address/undefined-behavior sanitizers. All **19 Python firmware regression scripts** pass and are now included in the main verifier/CI entry point.
- The two beta failures were repaired: imported documentation links now resolve; the desktop Home renderer targets the current production scene API and Arduino String operations. Its 227 frames cover four layouts, all sixteen normal modules, animation endpoints/midpoint, sparse/custom catalogs, live badges and status styles. Host arc rendering exercises the allocation-failure text fallback; rotated sprite rendering still needs device verification.
- Android **17 tests**, zero failures/skips; debug/release lint and assembly, signed/non-debuggable APK verification, badge/QR interoperability and 16 KiB native alignment pass. Lint advisory warnings remain.
- APK uses the same private release certificate as official v0.1.0 and v0.2.0-beta.1. Release files include public certificate, source/build metadata, installation commands and SHA-256 checksums.
- No new hardware flash or physical electrical/radio/audio/power measurement was performed for this release. Stable is the distribution channel, not certification of every optional fixture/integration. Battery percentage remains approximate. Key/FIDO stays LAB-only.
- Direct Bluetooth Slide uses JustWorks pairing and does not enforce encryption before key delivery. Do not use it to enter secrets. Companion BLE uses a separate authenticated policy.

The sections below preserve earlier validation history; their version-specific numbers and completion claims are not a new v1 hardware test run.

## GPIO test branch — 16 December 2026

- Matching firmware and Android app, Android version code 3; 17 launcher modules in the full build.
- GPIO Workbench: I/O, pulses, PWM/servo, ADC1 plots, Grove I2C address scanning/chip hints, NeoPixel patterns, UART and Grove 5V. External GPIO signals have not been physically validated. I2C chip names are address hints, not confirmed detection or sensor drivers.
- Default Safe-Off when leaving the GPIO page, optional explicit background mode. USB/boot and internal pins are excluded from the GPIO allow-list.
- Bluetooth HID presentation mode swaps the companion BLE service for a PC keyboard service while Slide is open. PC pairing and key delivery still require physical verification.
- First-boot storage initialization, short badge filenames, reduced stack usage, and bundled Microclick UI sound pack.
- Local verification for this test build: all three firmware environments, 14 sanitized portable test binaries, Python regressions and Android tests/lint/APK build (17 tests, no failures or skips) passed. Firmware was uploaded to C152 over USB with flash hash verification. Physical GPIO signals and PC pairing validation remain pending.

## v0.1.0 release scope

Promoted at the maintainer's request after initial on-device testing. Stable is the distribution channel for the supported normal build; it does not claim that every optional integration has completed physical validation.

- Firmware and Android both report `0.1.0`; Android version code 4. Full firmware has **16 pages**. Key/FIDO is absent from the normal catalog and remains available only in the experimental LAB build.
- The APK is a non-debuggable release build signed with a dedicated private release key. It uses a different certificate from prior debug APKs: export data before uninstalling those builds and installing this one. Later official releases retain this release certificate.
- Battery percentage remains an approximate voltage-based reading; user-observed fluctuations and a reported 73% after an hour plugged in are not yet calibrated. That hour alone did not establish full charge. Battery runtime and current draw have not been measured. No charging voltage/current settings were changed.
- USB Bridge user testing, actual PC Bluetooth pairing, GPIO electrical measurements and remaining real phone/device integrations are not reported as completed. Initial general use was reported as looking good.
- Builds, host regressions and Android tests are recorded separately from physical validation. Exact source revision/configuration, public APK certificate and checksums accompany the release.

See [COMMANDS.md](COMMANDS.md) for downloaded-image flashing, source builds, signing, packaging and recovery. No new flash was performed while preparing this release.

## Implemented

- Separate repository with private `.env` excluded before configuration was created.
- Pure-M5GFX AMOLED + Neon Soft Home launcher with a unified ordered app list, bespoke vector icons and per-module accent colors across all 16 modules, 4 OTG-switchable layouts (`grid`, `carousel`, `list`, `radial`), 3 OTG-switchable status bar styles (`minimal`, `pill`, `arc`), 2 physical Home button modes (`next_open`, `prev_next`), and a 4-page Quick Settings panel.
- Optional IMU, spectrum and wheel pages; full, minimal and opt-in LAB build environments.
- Shared timer/stopwatch/Focus and up to 16 persisted weekly alarms; 100 stopwatch laps and Android CSV export.
- Android BLE client with authenticated bonding, queued GATT writes, UTF-8 reassembly, reconnection and foreground connection service.
- Android page layout/startup editor, OTG Home layout/status bar/button-mode controls, portfolio card/image/QR editor, GIF upload and two local profile presets.
- BLE and certificate-pinned local HTTPS transfers; recording archive/playback/share and optional offline Vosk transcription.
- Home Assistant/MQTT configuration, phone WebSocket bridge, generic media manager (Android phone BLE sessions for Spotify/VLC/YouTube/YT Music, USB-C HID consumer keys, and Home Assistant media players) and USB Bridge/Slide routes.
- English/Italian README, contribution/privacy/module guides and build/test CI configuration.

## Validation — 15 December 2026

- Complete 16 MiB original flash backup read and SHA-256 checked outside Git; `0.1.0-beta.1` firmware builds and flashes onto C152 hardware via `/dev/ttyACM0` with verified hash.
- Full firmware build passes: application about 2.60 MB (62.0%) of the 4 MiB slot, static RAM 29.0% of the reported 320 KiB budget. Minimal (61.6% flash / 28.8% RAM) and opt-in LAB (63.2% flash / 30.7% RAM) builds also pass on the same source revision.
- 13 portable C++ regression executables pass with address/undefined-behavior sanitizers, including weekly alarms and badge publication failure/reset boundaries, plus Python launcher, localization, scene, label-bounds and quiet-panel checks.
- Firmware QR layout/encoding test passes: URL up to 192 bytes, integer pixels, ECC M, at least four white modules of quiet zone. Android ZXing successfully decodes the actual firmware-generated fixture.
- Android-generated RGB565/zlib badge successfully parsed by the actual firmware SWB1 parser on the host.
- 16 Android/JVM tests pass with zero failures and zero skips, including app startup on simulated API 28 and API 35 and foreground-service continuity during an API 31 reconnect. Management forms and weekday controls are also checked on 320 dp-wide API 28/35 layouts. APK compilation and Android lint pass; lint retains advisory warnings, not errors.
- Six packaged 64-bit native libraries pass ELF/ZIP alignment checks for 16 KiB page sizes.
- Authored Python tools compile, localization catalogs match their sources, ignored private paths are checked and staged files have no high-confidence credential matches.
- Installable beta APK, firmware and factory images plus SHA-256 checksums are generated into ignored `dist/`.

## Remaining physical/integration checks

A connected C152 and a real Android phone are required to finish end-to-end verification across all radio, audio, touch, RTC, storage, USB HID, large BLE/Wi-Fi transfers, background reconnect, phone media session control, and on-device Vosk transcription flows. Home Assistant integrations require a configured real installation.

Compatibility tests on simulated Android APIs do not replace physical radio, power or native audio tests. Known implementation boundaries: imported StopWatch views retain compatibility handlers; native extension pages use the registry. The firmware does not protect secrets against flash extraction. Native Vosk/model support must be checked on the actual Android CPU/page-size configuration.

No battery-life measurement, Play Store distribution or companion OTA updater is claimed. FIDO remains opt-in LAB only.
