# After v1.0.0

The supported normal build is feature complete for the v1 scope. These follow-ups improve confidence and efficiency; they are not claims of measured defects or promised delivery dates.

| Priority | Work | Evidence needed |
| --- | --- | --- |
| 1 | Measure battery use and calibrate the percentage curve | Current/runtime at fixed brightness and load, screen asleep/awake, BLE/Wi-Fi combinations; rested battery voltage compared with a meter. Do not derive mA from percentage changes. |
| 1 | Harden direct Bluetooth Slide | Require encrypted/bonded connection before delivering HID reports; explicit pairing window and bond removal; reconnect and PC compatibility tests. Companion BLE already has a separate authenticated policy. |
| 1 | Complete physical regression matrix | Android 9/current Android, locked-screen reconnect, real PC USB/BLE, notes/HA/media, known GPIO fixtures/sensors/IR and level reference. Repeat page and BLE-role changes to detect heap fragmentation or leaks. |
| 2 | Profile before further RAM/power changes | Reuse the NeoPixel frame buffer, consider lazy HA worker/HTTPS inactivity cleanup, investigate spectrum FFT and radio power policy only after measurements. Preserve transfers, alarms and recovery paths. |
| 2 | Improve test-board confidence | Compare ADC/reference resistor with a meter, document fixture errors and supported ranges, validate sensor CRC/wiring and IR carrier/protocol on real hardware. Add explicit drivers only for identified sensors. |
| Optional | Add real speed/altitude or data logging | Phone/GNSS speed and barometric altitude with a reference; bounded LittleFS logging and export. The onboard IMU alone cannot provide stable speed/altitude. External storage needs a separately designed supported interface. |

Key/FIDO needs a dedicated security design/review and interoperability work before any normal-build promotion. A build passing its tests is not enough to treat the LAB prototype as a security key.

Procedures and present limitations: [firmware audit](FIRMWARE-AUDIT.md), [test-board wiring](TEST-BOARD.md), [validation status](STATUS.md).
