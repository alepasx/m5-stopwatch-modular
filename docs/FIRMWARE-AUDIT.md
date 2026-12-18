# Firmware resource and sensor audit — 16 December 2026

Scope: all firmware modules/services in `feature/gpio-buzzer`, source inspection, host regressions and build checks. **This is not a measured electrical-power profile or a complete runtime RAM/leak certification.** The current M5PM1-backed implementation supplies voltage/charge status but the generic battery-current API falls back to zero on this board; zero is not evidence of zero consumption. No device was flashed or interrupted during the user's battery test.

## Findings and changes

| Priority | Finding | Action / remaining work |
|---|---|---|
| High | Home was classified as continuously busy and held 240MHz even when static | Home now uses the existing 80MHz idle policy; interaction/work/drawing retains the 240MHz boost. Test UI/USB/radio latency on hardware. Other static screens can be reviewed after measurement. |
| High | Microphone warmed at boot, after recording, on wake and on many unrelated pages | Warm only for Notes, microphone diagnostics and the spectrum page. Recording still starts on demand; test the existing ~1.1-second microphone settling delay and wait for REC before speaking. No microphone start at boot or automatic restart after saving. |
| High | Android GPIO polling every 1.5s could continue in background and renew the 2s work boost | Polling now runs only while the UI is resumed. While the GPIO tab is visibly monitoring, frequent polling still deliberately costs power; close it for baseline measurements. |
| High | Direct tones could leave the speaker task running after playback, especially while the screen was off | When audio is idle and not needed, end both microphone and speaker tasks. Keep the spectrum and active recording/playback paths available. Physical codec/rail current must still be measured. |
| Medium | Worker result allocations in HA/artwork and the application-owned BLE HID allocation were unchecked `new` | Use nonthrowing allocation and a queue failure result instead of dereferencing null. HA preserves the requested favorite/time on an allocation failure; artwork releases its busy state and schedules a retry. HID allocation failure now tears down the partial presenter cleanly. Other library/Arduino String/TLS allocation pressure still needs device stress testing. |
| Medium | A single free-heap number cannot identify fragmentation or stack exhaustion | BLE status now includes internal free/minimum heap, largest block, free/minimum PSRAM, status-task minimum free stack, CPU MHz and microphone state, plus battery mV. Cumulative configured-clock residency is also reported; it is not CPU utilization or measured power. Status requests themselves can wake the CPU to 240MHz, so the instantaneous frequency alone does not establish idle behavior. Inspect these through real workflows and repeat navigation. |
| Medium | Wi-Fi, BLE and the main 5ms polling loop remain active during display sleep | Display sleep is not deep sleep. Compare BLE-only/Wi-Fi connected/disconnected runs. Do not promise smartwatch standby runtime. Radio-off/light-sleep profiles need design/testing around reconnect, alarms and USB. |
| Medium | An active HTTPS transfer ticket, portal, pairing or network job keeps the work boost active | These are deliberate availability choices; measure their duty cycle. Close the portal/finish transfers before an idle test. |
| Medium | Animated badges, spectrum sampling, frequent redraws and RGB/IR/Grove loads consume power by design | Test each separately. Safe-Off stops configured outputs but cannot disconnect a passive fixture wired directly between 3.3V and ground. |

Further performance work should be driven by profiles: the spectrum page currently computes a direct 20-band × 256-sample DFT with repeated sine/cosine/window calculations, rather than a fast FFT. Caching the window or using an FFT is a candidate if spectrum use is frequent. Small glyph sprites are also created during clock rendering; reuse them if largest-block measurements reveal fragmentation. Neither is evidence of an idle drain while those pages are inactive.

The IMU hardware itself also remains enabled; reducing gyro/accelerometer power when no consumer needs it is a candidate, but requires a tested wake/restore policy for Badge autorotation, diagnostics and the IMU page. Do not equate reducing sample calls with switching the sensor off.

## RAM and flash review

- Main 466×466 RGB565 canvas: **434,312 bytes in PSRAM**. Do not move it to internal RAM.
- Voice capture: **1,920,000 bytes** for the maximum 60-second / 16kHz mono 16-bit recording, in PSRAM; playback may allocate a similar whole-file buffer. Do not attempt overlapping full capture/playback.
- Badge: bounded image data/cache, decoder work and 466×466 RGB565 sprite (434,312 bytes), another full-frame decoder buffer and an optional up-to-3MiB cache use PSRAM. Leaving Badge suspends/releases its resources. The recording shortcut already suspends Badge before allocating audio. Test maximum-size GIFs, failed upload/commit and repeated navigation.
- Artwork: up to **393,216 bytes** compressed download plus a **70,688-byte** 188×188 sprite in PSRAM; an 8KiB worker stack remains after first use. Check transitions between artwork URLs and simultaneous BLE/TLS activity.
- HA worker: 10KiB task stack; HTTPS transfer server: 12KiB; main Arduino loop: configured 16KiB. Task stacks and BLE/TLS/DMA buffers compete for internal memory. A 30% static-RAM build report does **not** mean 70% runtime RAM remains free.
- BLE companion queues are bounded; BLE teardown deletes the server in the pinned framework. Repeated Slide/companion swaps still need a real 100-cycle heap/connection test to exclude runtime leaks.
- UI sound pack cache/PCM buffers are retained in PSRAM intentionally. Format/storage errors and out-of-memory paths must still be exercised on hardware.
- No unbounded background sensor log or IR recording file is introduced. Latest sensor and IR data are bounded RAM snapshots.
- Flash remains 4MiB app0 + 4MiB app1, approximately 7.94MiB LittleFS, plus metadata. The previous test-board build used approximately 2.62MiB of its application slot. Build output gives the new exact figure. User recordings/images determine actual free LittleFS space.

A further internal-heap hotspot is the NeoPixel sender: it creates a fresh `std::vector<rmt_data_t>` for each frame, up to 60 × 24 × 4 = **5,760 bytes**. Animated patterns can do this every 50ms. This is bounded rather than an unbounded leak, but it can churn/fragment the heap and its allocation is not explicitly failure-handled. A checked reusable transmit buffer is a follow-up priority before claiming low-memory robustness for simultaneous NeoPixel/TLS workloads.

## Sensor calibration and new IMU views

**IMU → Level:** accelerometer/gyro gravity estimate, bubble and roll/pitch. On a genuinely level, stable surface, tap **ZERO ON LEVEL SURFACE** or B. Collects 64 stationary samples at a nominal 20Hz (~3.2 seconds); movement restarts collection and the attempt times out after 15 seconds. Saves relative roll/pitch reference and stationary gyro bias as one versioned NVS blob. The saved reference/bias applies to this IMU page; it does not overwrite global M5Unified sensor offsets or other pages. This is a relative level zero, **not** six-position accelerometer bias/scale calibration, factory recalibration, or a certified angular measurement. Confirm the watch's axes/signs against a real level in hardware.

**IMU → Acceleration:** body-axis acceleration in m/s² (including gravity), magnitude in g, bias-corrected gyro deg/s, and a labelled gravity-removed acceleration estimate. A stationary device measures roughly 1g before gravity removal. Free fall can measure near 0g, but provides no accelerometer tilt reference. Dynamic translation/rotation and vibration reduce tilt/gravity separation accuracy.

**IMU → Motion info:** no fabricated speed or altitude. The onboard BMI270 has accelerometer and gyro only. Integration of small bias/gravity/orientation errors produces speed drift and still larger position/altitude drift. Useful speed needs a source such as GNSS or phone GPS. Relative altitude normally needs a barometer plus reference pressure; absolute altitude also needs a reference/GNSS. No GPS/barometer integration is implemented by this update.

Other calibration requirements:

| Sensor/test | What to check |
|---|---|
| Battery | Existing voltage-based percentage is not a calibrated fuel gauge. Record voltage/charge status across charge, rested full, and discharge under repeatable load; compare voltage with a meter before changing the curve. Do not rescale the earlier 73% observation to 100%. |
| ADC/resistance/diode | Check ADC millivolts against a multimeter at several safe voltages, measure the reference resistor and supply, test known resistances near that reference. Rail readings and the useful ADC range are limited; do not infer component health from one reading. |
| DHT/SHT/AHT | Factory-calibrated sensor drivers do not justify adding arbitrary offsets. Confirm sensor model, CRC and wiring, allow settling, compare against a known reference; keep away from the watch's heat. |
| BH1750 | Lux depends on sensor placement/covering. Compare with an appropriate reference; no generic “calibrate all light sensors” multiplier is applied. |
| RTC | Timezone/NTP/phone sync and drift need a real elapsed-time comparison. |
| IR | Confirm carrier frequency and protocol representation against real hardware. A demodulating receiver does not measure carrier frequency; raw replay defaults to 38kHz on the watch. |

References: [Bosch BMI270](https://www.bosch-sensortec.com/en/products/motion-sensors/imus/bmi270), [Analog Devices inclination limitations](https://www.analog.com/en/resources/app-notes/an-1057.html).

The Android companion displays these manual snapshots under **Tools → GPIO → Device resources**, with a Refresh button. GPIO live polling stops when the app is paused. Close the GPIO tab/app for the actual idle baseline; open it only to take the end snapshot. Historical minimum heap values include startup and previous workloads.

Additional RAM optimization candidates: the HA worker eagerly reserves its 10KiB stack at startup even before a configured HA request; make it lazy if internal RAM profiling shows pressure. The HTTPS server's 12KiB stack remains after its first use; a safe inactivity shutdown could reclaim it, but must preserve active transfers and certificate-pinning behavior.

## Required hardware profiling matrix

Use the same brightness, timeout, network conditions, sound setting and starting charge for comparisons. Disconnect bench fixtures for the baseline. A USB meter measures USB input/charging, not automatically battery discharge; for battery current use an appropriate measurement setup at the battery supply. Keep original backup/signing material private.

1. Baseline: screen asleep, no external loads, BLE disconnected; record VBAT and elapsed time, internal min/free/largest block and PSRAM.
2. Repeat with BLE connected, then Wi-Fi connected, then unavailable Wi-Fi; identify reconnect costs.
3. Static Home awake, Clock awake, badge still, badge animation, spectrum and the IMU page separately. Measure current rather than deriving it from the percentage curve.
4. Record/play a maximum-length note, upload a maximum badge, fetch artwork over TLS and transfer notes over HTTPS. Inspect memory before, at peak and after completion.
5. Open/close all pages 100 times, including Slide BLE swaps and power menu Cancel; confirm minimum heap stabilizes and free/largest-block memory returns within a repeatable range. Repeated minimum heap readings are historical low-water marks and will not recover, even after memory is freed.
6. Test low-memory allocation failures and malformed/failed transfer/network replies; verify busy states clear without crashes.
7. Power menu sleep/wake, pending-save failure, restart/shutdown and post-reboot persistence. Physical hard recovery stays with the hardware button.
8. Check level zero at horizontal, ±known tilt, inversion, deliberate movement and after reboot; check stationary acceleration against ~1g and linear estimate near zero. Compare live readings with a real level/reference.

Acceptance targets should be set from these measured baselines. No mA draw, battery lifetime, angular accuracy or absence of runtime leaks is claimed from host tests alone.

## Whole-suite findings at v0.2.0-beta.1

The beta audit sweep of 19 Python firmware checks found 17 passing and two pre-existing legacy failures outside the changed power/IMU logic:

- `documentation_test.py`: imported `firmware/docs/SETUP.it.md` links to `../README.it.md`, absent in the imported firmware subtree. Other legacy iOS/relative links need a coordinated documentation migration/check across the new repository layout.
- `home_animation_test.py`: its desktop renderer aliases Arduino `String` to `std::string` and cannot compile current production drawing code (`String(int)` and other newer operations). Its layout/name expectations also predate the current launcher. Update the renderer shim and fixtures rather than treating this as evidence of a firmware compiler failure. Current scene/router, label-bound and launcher configuration checks pass separately.

For v1.0.0 both failures were repaired: documentation links target the new repository layout, and the Home renderer now calls the current production scene API with an Arduino-compatible host String shim. The updated regression checks 227 frames across four layouts, all sixteen normal modules, sparse/custom catalogs and live/status data. The host arc path deliberately exercises sprite-allocation failure; actual rotated glyph rendering still needs a device check. All nineteen Python checks now run from `tools/verify.py` and CI. The v1 sweep passes **19/19**. These repairs do not replace the physical profiling matrix above.

## Validation snapshot

- Full, minimal and LAB firmware builds passed locally. Full build reports about **98,504 bytes static RAM (30.1%)** and **2,750,671 bytes firmware (65.6% of the 4MiB slot)**. These are build figures, not runtime free memory or current draw.
- Portable host verification passes, including IMU angles/calibration/motion/free-fall/invalid-data tests, clock residency/wraparound, microphone demand and worker-result failure handling, plus the previous GPIO/IR model, resource and power-menu tests.
- Existing power, quiet, scene, localization and Android runtime/unit tests pass. Android debug/release lint, signed release APK build and native-library alignment checks pass; 17 Android tests, no failures or skips.
- At v1.0.0, the independent Python sweep and main verifier pass **19/19**, including the repaired documentation and production Home-render regressions.
- Real idle current, measured battery lifetime, runtime heap/stack under maximum load, repeated BLE role switching, and physical IMU axis/zero accuracy remain unverified. No new flash was performed during this audit.
