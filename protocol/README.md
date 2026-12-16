# BLE protocol 1 + modular extensions

Authenticated bonded BLE service `75f3a100-9e9a-4b9c-9d73-c85f44e6a001`; RX `…a101…`, TX `…a102…`, fast pointer RX `…a103…`. Use the complete UUID shape from service: replace `a100` with `a101`, `a102`, `a103`.

RX requests and TX replies are UTF-8 JSON followed by newline. ATT packets may split a message anywhere, including inside a Unicode character. Buffer bytes until newline, then decode. Reject embedded NUL, oversized frames and malformed UTF-8. Serialize GATT writes and match replies by request ID. TX can interleave replies with unsolicited events.

```json
{"id":1,"op":"badge.profile.get","data":{}}
```

```json
{"id":1,"ok":true,"data":{"name":"Demo Maker","line1":"Open source enthusiast","line2":"Scan to explore my work","url":"https://example.com","qr_seconds":20,"card":true}}
```

Failures retain the ID, set `ok:false` and supply `error`. They must not be interpreted as a reason to automatically repeat a Home Assistant action.

| Operation | Data / result |
| --- | --- |
| `status`, `config.get`, `config.set` | Upstream contract; config reads omit ordinary secrets |
| `config.patch` | Validated partial configuration, merged with saved fields on the device |
| `modules.get` | Compiled catalog, enabled IDs and startup ID |
| `modules.set` | `enabled` string array and `startup` (`launcher` or enabled ID); rejects duplicates and hiding System |
| `page.open` | `id` of an enabled page or `launcher` |
| `badge.profile.get/set` | Name ≤48 UTF-8 bytes, each line ≤96, HTTP(S) URL ≤192, `qr_seconds` 5–60, `card` boolean |
| `badge.qr` | Show the saved portfolio QR temporarily |
| `badge.begin/write/commit/cancel/transfer` | SWB1 transfer with SHA-256 validation; optional `profile` in `badge.begin` stages metadata for one atomic image/profile publication |
| `clock.status` | Timer state/remaining/duration, stopwatch elapsed/running and up to 100 newest-first laps |
| `clock.command` | `target`: timer/stopwatch/focus; `action`: toggle/reset, timer set with seconds, stopwatch lap |
| `alarms.get/set` | Up to 16 alarms: hour 0–23, minute 0–59, days 1–127 (bit0 Monday), enabled boolean |
| `alarms.dismiss` | Stop the active alarm |
| `time.set` | Unix `epoch` seconds; synchronizes system and hardware RTC |
| `notes.record` | `action`: start or stop |
| `notes.list/read/delete/transfer` | Upstream WAV archive; copying does not delete the original |
| `home.favorite` | Favorite `index`; submit one activation using the existing verification flow |
| `home.level` | Favorite `index` and brightness percentage 0–100 |
| `music.get/command` | Player info/sources/playlists; command refresh/play/pause/next/previous/source/playlists/playlist |
| `usb.status/input` | Upstream session-gated mouse/keyboard commands |
| `relay.configure/reply` | Enable phone bridge / return correlated favorite, music or artwork result |
| `gpio.get` | Safe pin catalog/state (G3–G11, G43, G44), 5 V rail, background mode, I2C, NeoPixel and UART status |
| `gpio.set` | Update `ext5v`, `keep_active`, `action:"safe_off"`, pin `mode`, output `level`, `pulse_ms`, PWM `freq`/`duty`, or Servo `angle` |
| `gpio.i2c.scan` | Scan Grove `G10/G11` I2C bus (`0x08..0x77`) with chip hints |
| `gpio.neopixel` | Configure WS2812B pin, LED `count` (1–60), `brightness` (0–255), RGB and `effect` (`off`/`solid`/`rainbow`/`chase`) |
| `gpio.uart` | Control `Serial1` monitor (`start`/`stop`/`clear`/`pause`/`send`) with baud rate and TX/RX pin selection |

The protocol version remains 1 with `status.modular=true` identifying these extensions. Clients must negotiate capabilities rather than sending extension operations to upstream firmware. Request limit is 12 KiB; the Android receiver allows 24 KiB responses. No arbitrary native plugins are uploaded at runtime.

### Timed GPIO buzzer output

`gpio.set` accepts `{"pin":10,"tone_hz":1000,"tone_ms":500}`. Frequency: 100–10000 Hz; duration: 20–5000 ms. Both are required. The selected safe pin emits 50% duty PWM, then detaches to high-impedance input at expiry. Stop early with `{"pin":10,"mode":"input"}`. Safe-Off and page-exit cleanup also stop tones. A tone replaces the selected pin's previous peripheral configuration; other outputs are unchanged.

Use a suitable passive piezo or an amplifier/driver input. Do not connect a low-impedance speaker/tweeter directly to GPIO. Active buzzers normally use digital on/off instead of pitch control. The Grove connector's 5V supply does not make its GPIO signals 5V tolerant.

### `gpio.bench`

Manual bench actions, returning the same GPIO status as `gpio.get` with a `bench` object:

- `{"action":"rgb","r_pin":3,"g_pin":4,"b_pin":5,"common_anode":false,"r":255,"g":0,"b":0}`; three distinct allowed GPIOs and 0–255 channels. `rgb_stop` releases all three.
- `{"action":"meter","pin":3,"mode":"resistance","reference_ohms":1000,"supply_mv":3300}`; ADC1 only. Mode `diode` reads forward mV/current using the same external fixture; minimum 1k reference for diode mode. No internal test-current source. See [wiring](../docs/TEST-BOARD.md).
- `{"action":"sensor","sensor":"sht3x","address":68}`; alternatively `aht20` (56), `bh1750` (35/92), or `dht11`, `dht22`, `analog`, `digital` with `pin`. Driver/address are explicit; snapshots, minimum two seconds apart. Failed reads clear validity in the new result, not fabricated measurements.
- `{"action":"ir_listen","pin":10}` / `{"action":"ir_stop"}`.
- `{"action":"ir_send","pin":11,"hex":"0x20DF10EF"}` sends **NEC raw** only.
- `{"action":"ir_raw","pin":11,"khz":38,"raw_us":[9000,4500,560,560]}` sends bounded raw timings; maximum 200 entries/250ms total. This example is only a format example, not a complete remote command.

`bench.rgb` describes RGB polarity/pins/channels; `bench.ir` describes the latest full frame and receiver state; `bench.result` is a timestamped component/sensor snapshot. Captures are RAM-only. Unknown hardware protocols are not inferred from I2C addresses. Inputs and outputs are 3.3V logic even when Grove power is 5V.

### Resource profiling fields in `status`

`battery_mv` adds the current battery voltage. `memory` reports `internal_free`, `internal_min_free`, `internal_largest_block`, `psram_free`, `psram_min_free`, `status_task_stack_min_free_bytes`, `cpu_mhz` and `mic_running`. Heap/stack sizes are bytes on the pinned ESP-IDF target. Minimum values are since-boot low-water marks; they do not recover after buffers are freed.

`power_profile` reports cumulative `idle_80mhz_ms`, `boost_240mhz_ms`, `other_clock_ms` and current `screen_off`. These are approximate configured-clock residency times since the first scheduler sample, **not CPU utilization, electrical current, or energy**. A status request itself can trigger a high-frequency work boost; instantaneous `cpu_mhz` alone cannot establish idle behavior. No log files are written.
