**M5 StopWatch Modular v1.0.0** — stable firmware for M5Stack StopWatch C152 and matching Android 9+ companion (version code 6).

This release promotes the modular launcher and expanded electronics workbench into the stable channel. It includes the earlier v0.1.0 features and v0.2.0 beta additions, with updated English/Italian guides and a corrected cartoon banner.

## Download and install

- **Android:** download `m5-stopwatch-modular-1.0.0.apk` from Assets and open it on your phone. The APK is **signed and non-debuggable**, using the same private release certificate as official v0.1.0 and v0.2.0-beta.1; install over either without uninstalling. A previous debug-key app needs data export and a one-time uninstall before switching certificates.
- **Existing Modular installation with the matching partition table/app0:** flash `m5-stopwatch-modular-1.0.0-firmware.bin` at **0x10000**, preserving NVS and LittleFS.
- **First installation from another firmware:** back up first, then flash `m5-stopwatch-modular-1.0.0-factory.bin` at **0x0**. Do not factory-flash an ordinary update.
- Complete commands: [COMMANDS.md](https://github.com/alepasx/m5-stopwatch-modular/blob/v1.0.0/docs/COMMANDS.md) and attached `INSTALL.txt`. Public signing certificate, exact source/build metadata, third-party notices and SHA-256 checksums accompany the binaries.

## Included

- Sixteen optional/reorderable pages, four Home layouts, three status styles, English/Italian UI and Android page/badge settings.
- Editable offline portfolio badge, image/GIF and QR; clock faces, stopwatch/laps/CSV, timer, alarms, Focus and voice-note transfers with optional offline transcription.
- Home Assistant/MQTT/phone HTTPS bridge, generic media management, USB mouse/keyboard/media bridge and Bluetooth/USB presentation controls.
- GPIO I/O, PWM/servo, ADC plots, I2C scanner, UART, NeoPixel and buzzer; four-leg common-anode/cathode RGB support.
- External-fixture resistance/diode estimates; DHT11/DHT22, SHT3x, AHT20 and BH1750 drivers, analog/digital levels, IR capture/NEC-raw hex send/bounded raw replay. [Wiring and limits](https://github.com/alepasx/m5-stopwatch-modular/blob/v1.0.0/docs/TEST-BOARD.md).
- On-screen Power menu, IMU level/relative-zero/gyro-bias calibration and acceleration views, idle Home clock reductions, demand-based audio and manual resource snapshots.
- Repaired imported documentation links and modernized production Home rendering regression: 227 frames covering all four layouts, sixteen modules, sparse/custom catalogs, live badges and the status allocation-failure fallback. All nineteen Python firmware regressions now run in the main verification/CI entry point.

## Validation and known limits

Full, minimal and LAB firmware builds pass. Portable C++ suites pass with address/undefined-behavior sanitizers; all **19 Python firmware checks** pass. Android **17 tests** pass with no failures or skips; debug/release lint, signed release assembly, firmware/Android badge/QR interoperability and native 16 KiB alignment checks pass.

Stable names the supported distribution channel; it does not certify every external fixture or integration. Battery percentage remains an approximate voltage-based estimate; current draw/runtime are unmeasured. Real GPIO/sensor/IR accuracy, repeated BLE role switching, worst-case heap/stack, audio and IMU accuracy still need hardware checks. Direct Bluetooth Slide uses JustWorks pairing and does not enforce encryption before key delivery; use it for presentation controls, not secrets. Key/FIDO remains an experimental LAB option and is excluded from normal firmware. Reliable speed/altitude requires external positioning/pressure sources. No microSD support or storage-partition change is included.

See [status](https://github.com/alepasx/m5-stopwatch-modular/blob/v1.0.0/docs/STATUS.md), [audit](https://github.com/alepasx/m5-stopwatch-modular/blob/v1.0.0/docs/FIRMWARE-AUDIT.md) and [next priorities](https://github.com/alepasx/m5-stopwatch-modular/blob/v1.0.0/docs/ROADMAP.md). Private configuration, release keys, device backups and personal content are excluded from Git and release assets. No device flash was performed while preparing this release.
