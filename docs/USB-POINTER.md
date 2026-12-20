# USB touchpad and air mouse (test branch)

Test build **1.1.0-beta.1**, Android version code **7**, on `feature/usb-air-mouse`; these changes are not in the published v1.0.0 APK. Android 9+ remains supported. Physical latency, directions and phone-specific sensor behavior still need a real phone/M5/PC test.

## Use

1. Pair the Android companion with the M5. Connect the M5 to your PC with a **USB data cable** and open **USB Bridge / Ponte USB** on the watch.
2. In Android open **Tools → USB**. Choose **Touchpad**, then drag to move and use the existing left/right click, scroll and keyboard controls.
3. If the phone has a gyroscope, select **Air mouse**. Hold **Hold to point / Tieni premuto per puntare** while rotating the phone. Release to stop and reposition your hand. **Stop / recenter** clears pending motion and resets the filter; it does not warp the PC cursor to the screen center.
4. **Remote grip / Impugnatura telecomando** defaults on: hold the phone like a remote, screen facing up, and aim its top edge toward the display. Switch it off when holding the phone upright. Adjust sensitivity between 0.25× and 3×.

A gyroscope is optional; the touchpad remains available without it. The sensor is registered only while the USB screen is resumed, the USB session is ready, Air mouse is selected and the trigger is held. App backgrounding, page exit and disconnect stop the stream and clear local movement. Rotation rate is integrated into relative mouse deltas; there is no optical sensor bar or absolute screen-position tracking like a Wii pointer. No PC driver or extra computer app is required beyond normal USB HID support.

## Why the old touchpad lagged

The old Android drag handler called `usb.status` and `usb.input` for each accepted event, waiting for two complete JSON/BLE round trips. It discarded drag events while that coroutine was busy, including fractional movement. This is a concrete avoidable delay; host tests alone cannot quantify the resulting physical improvement.

The new path uses the existing authenticated eight-byte write-without-response mouse characteristic (`75f3a103…`), a single roughly 60 Hz producer, fractional delta accumulation and bounded/expiring pending movement. A lightweight USB status refresh replaces per-move status requests. Binary packets share a short serialized Android GATT write slot with reliable JSON chunks, but do not wait for JSON replies. Packets expire if they wait too long for that slot. Android high connection priority is requested only while the visible USB controller runs and balanced priority is restored on exit; the negotiated interval still depends on the phone and peripheral.

Updated firmware discards stale packets waiting in the BLE receive queue and keeps one coalesced motion report, expiring after 80 ms, separate from the reliable click/key FIFO. Discrete press/release reports retain priority. Session changes, endpoint failures and disconnects clear pending motion. The packet format and authenticated BLE access policy are unchanged. The new APK can use the existing v1.0.0 fast characteristic; the matching test firmware also supplies the bounded watch-side queue.

## Verify on hardware

- Compare continuous slow/fast drags before and after the update with the same phone, PC, distance, brightness and network conditions. Record visible response rather than claiming a fixed end-to-end latency from the 16 ms scheduling target.
- Check small/subpixel drags, quick reversals, final movement after finger release, left/right clicks and scrolling while moving; confirm key press/release order under rapid input.
- Test remote and upright grips in portrait/landscape, gyro-free phones, stationary jitter, trigger release, recenter and sensitivity extremes.
- Leave the USB page, background/lock the phone, disconnect BLE/USB, pause the watch bridge, enter Slide and reconnect. Confirm the pointer stops, old deltas never replay and a fresh USB session is used.
- Repeat alongside media events/normal app requests. Transfers can still affect radio/UI scheduling; no USB/radio latency or battery-runtime measurement is claimed yet.

Sensor/API references: [Android motion sensors](https://developer.android.com/develop/sensors-and-location/sensors/sensors_motion), [Bluetooth connection priority](https://developer.android.com/reference/android/bluetooth/BluetoothGatt#requestConnectionPriority(int)).
