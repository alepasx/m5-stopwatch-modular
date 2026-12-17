Test-board and resource-audit beta for **M5Stack StopWatch C152**, with the matching **Android 9+** companion.

Firmware/app: **0.2.0-beta.1**, Android version code **5**. Source: `feature/gpio-buzzer`. v0.1.0 remains the latest stable release.

## Install

- Download **m5-stopwatch-modular-0.2.0-beta.1.apk** under Assets and open it on your phone. It is a non-debuggable **signed release APK**, using the same private release certificate as official v0.1.0: install over that release without uninstalling. A previous debug-key APK still requires exporting app-local data and uninstalling before switching certificates.
- Existing matching Modular installations using app0: flash the **firmware-only** binary at **0x10000** to preserve NVS/settings and LittleFS files. Do not factory-flash an ordinary update.
- First installation only: make a private backup, then use the factory image at **0x0**. Full procedures: [COMMANDS.md](https://github.com/alepasx/m5-stopwatch-modular/blob/v0.2.0-beta.1/docs/COMMANDS.md). Attached INSTALL.txt contains version-specific commands.
- Download all assets and run `sha256sum -c SHA256SUMS` to verify them. Public signing certificate, source/build metadata and third-party notices are attached.

## Added since stable v0.1.0

- GPIO buzzer tones with frequency presets, timed stop and manual Stop.
- Four-leg common-anode/common-cathode RGB support; per-color resistors and 3.3V-compatible circuitry required.
- Resistor/diode measurements using an external reference-resistor fixture; approximate measurements, not a calibrated multimeter or universal component-health detector.
- Named sensor readers: DHT11/DHT22, SHT30/31/35, AHT20 and BH1750, plus digital levels and analog millivolts. These do not decode every digital/analog sensor.
- IR receiver hex/protocol capture, NEC-raw hex send and bounded raw-timing replay; external receiver/transmitter hardware required.
- Watch **GPIO → TEST** controls and Android **Tools → GPIO** controls. [Wiring and limits](https://github.com/alepasx/m5-stopwatch-modular/blob/v0.2.0-beta.1/docs/TEST-BOARD.md).
- Swipe down → **Power**: screen off, confirmed restart/shutdown, cancel. Physical power/reset/download behavior stays unchanged.
- IMU level and acceleration views: A cycles views; B/tap ZERO collects steady samples on a level surface, saves relative zero and gyro bias. Acceleration includes g/m/s² and a labelled gravity-removed estimate. No fabricated speed/altitude readings; external positioning/pressure sources are needed.
- Static Home can idle at 80MHz; microphone/speaker demand policy reduces unnecessary activity. On-demand recording retains the existing ~1.1-second settling period: wait for REC before speaking.
- Android GPIO polling stops when backgrounded. Manual heap/PSRAM/stack/clock-residency snapshots appear in Tools → GPIO → Device resources. Clock residency is not measured current draw.
- Guarded application-owned allocation failures and detailed [firmware audit](https://github.com/alepasx/m5-stopwatch-modular/blob/v0.2.0-beta.1/docs/FIRMWARE-AUDIT.md).

## Validation and known limits

Full/minimal/LAB firmware builds, supported sanitized host suites, Android 17 tests, lint, signed release APK and native alignment checks were exercised. The broad independent Python sweep is **17/19 passing**: legacy documentation-relative links and the old Home-animation desktop renderer need repair. Those failures are explicitly recorded, not silently counted as passing.

Actual battery current/runtime, worst-case device heap/stack, repeated BLE role switching, electrical fixture/sensor/IR behavior and IMU level accuracy still require physical validation. Battery percentage remains an approximate voltage-based estimate. Key/FIDO stays excluded from normal firmware (LAB only). No SD support, sensor logging or LittleFS partition change is included.

Private signing keys, `.env`, device backups, recordings and personal content are excluded from release assets.
