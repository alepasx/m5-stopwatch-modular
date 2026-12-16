# GPIO test board (development branch)

Watch: **GPIO → TEST**. Tap the test name to cycle RGB / Resistance / Diode / Sensor / Infrared; choose a pin with arrows, options below it, and READ/APPLY. Android: **Tools → GPIO** has full pin selection, RGB sliders, component measurement settings, named sensor readers and infrared fields. New firmware and app are needed for these additions. These are bench utilities, not a calibrated multimeter or a universal component identifier. Electrical operation is not yet hardware-validated.

## Four-leg RGB LEDs

Both **common cathode** (one GND, three color inputs) and **common anode** (one positive supply, three color returns) are supported. These do not replace the existing one-wire NeoPixel controls.

- Identify the actual pinout from the LED's datasheet; colors/leg order are not universal.
- Common cathode: common pin → GND. Each R/G/B leg connects to its selected GPIO through its **own** current-limiting resistor.
- Common anode: common pin → **3.3V**, with one resistor between each color leg and its GPIO; choose Common anode in the UI for inverted PWM.
- Use low current for testing (for example 1kΩ per color on a bare LED gives only a few mA at most). Choose resistor ratings/current for your actual part. Never use one shared resistor for all colors, or connect a bare LED directly to a GPIO.
- Do not use a 5V common-anode supply directly with ESP32 pins. Higher-power RGB modules/strips require external drivers and their own supply.
- Applying RGB claims three distinct safe pins. Reusing any one for another function releases the whole RGB group. Safe-Off stops RGB; BG explicitly permits continued operation on leaving GPIO.

On the watch the selected pin is R, the next two safe pins are G/B (displayed in the page). Options switch anode/cathode and cycle red/green/blue/white/purple/off. Android independently selects each pin and 0–255 brightness. PWM is 1kHz.

## Resistance and diode fixture

Use **isolated, unpowered components**, not a powered circuit or an attached battery. This mode measures a passive external circuit; it does not generate a programmable test current.

```text
3.3V ── known reference resistor ──┬── resistor under test ── GND
                                 └── selected ADC1 GPIO
```

**Use the 3.3V rail, never Grove 5V, for this fixture.** Safe-Off releases GPIOs but cannot disconnect a component wired permanently between the 3.3V rail and GND; remove it or use an external switch after testing to avoid continuous battery drain.

Enter the actual reference resistance and measured supply voltage in Android. The watch offers 1kΩ / 10kΩ / 100kΩ reference presets and assumes 3300mV; use Android to enter a measured value. The firmware calculates `R_unknown = R_reference × V_node / (V_supply − V_node)`. Select a reference close to the resistance you expect. ADC1 pins are G3–G10. Estimates are limited by ADC nonlinearity, resistor tolerance, supply accuracy and wiring; readings near ground or above the ADC's useful range are flagged instead of reported as precise ohms. Do not expect accurate tiny or very large resistances from this setup.

For a diode, substitute the diode for the resistor under test: **anode at ADC node, cathode at GND**. Use **at least 1kΩ** reference resistance. Read forward drop and estimated current, then disconnect power, reverse the diode and compare. A low drop or open/out-of-range reading alone does not establish health. Blue/white LEDs may need more voltage than this fixture provides; an apparently open result does not mean they are dead. Discharge capacitors before connecting a component. GPIO inputs must never exceed 3.3V.

## Sensor readers

| Mode | Connection | Result |
|---|---|---|
| Digital | Selected safe pin | HIGH / LOW only |
| Analog | Selected ADC1 pin | Calibrated millivolt API reading, not automatic physical units |
| DHT11 / DHT22 | Selected pin, appropriate pull-up to 3.3V | Temperature °C and humidity %; driver validates checksum |
| SHT30 / SHT31 / SHT35 | Grove SDA G10, SCL G11; address 0x44 or 0x45 | Temperature °C / humidity %, CRC-checked |
| AHT20 | Grove G10/G11; address 0x38 | Temperature °C / humidity %, status/CRC checked |
| BH1750 | Grove G10/G11; address 0x23 or 0x5C | Lux |

Use a module rated for its supply and **3.3V-compatible data signals**. The Grove power pin is 5V, not 3.3V. Bare sensors and modules with 5V pull-ups need suitable regulation/level translation. Wait at least two seconds after powering a sensor before the first read; readings are manual snapshots with a minimum two-second request interval. DHT transactions and I2C conversion waits briefly occupy the foreground loop, so do not use these modes for precision timing of simultaneous outputs.

The scanner's address hints do not identify a chip reliably. Select the driver explicitly. SHT4x, BME/BMP devices, OneWire thermometers and arbitrary serial/proprietary digital sensors are not decoded by these drivers. They need additional drivers; neither digital HIGH/LOW nor an I2C address is enough to read all sensors. Digital level is a raw input snapshot, not a logic analyzer.

## Infrared

External hardware is required: a **demodulating IR receiver** whose output is 3.3V-compatible and an IR transmitter module or LED with a suitable transistor/current-limiting driver. Do not drive an ordinary/high-current IR LED directly from a GPIO. Receiver output → RX GPIO, transmitter driver input → TX GPIO, common GND. Select safe GPIOs, normally different RX/TX pins.

- **Listen:** captures decoded protocol, address, command, bit length, hexadecimal data and up to 200 raw mark/space durations. Repeat frames do not overwrite the last full frame. Captures are RAM-only and disappear on restart; copy them from Android if needed.
- **NEC hex send:** uses the library's `sendNECRaw` convention, at most eight hex digits. It is not a universal hex protocol. Older tools may show a different bit order; match the protocol and representation. Do not transmit another protocol's decoded hex as NEC.
- **Raw send:** comma-separated microsecond durations, alternating mark then space; 1–200 entries, each 10–20000µs, total no more than 250ms. Select 30–56kHz carrier in Android. The watch replays its last capture with a **38kHz assumption** on the next safe pin after RX; the carrier cannot be measured by a demodulating receiver.
- Overflow/truncated captures must not be replayed as complete frames. The watch blocks replay on overflow; Android displays the flag. Long air-conditioner frames and unsupported protocols may need larger buffers/dedicated drivers.
- Stop releases the receiver. Reassigning RX to another GPIO function stops IR capture; Safe-Off also stops it. Transmission briefly pauses a receiver on another pin and restores it afterwards.

Library: [Arduino-IRremote 4.5.0](https://github.com/Arduino-IRremote/Arduino-IRremote/tree/v4.5.0). The IR frame, CRC, resistance and RGB math are host-tested; real emitters/receivers/sensors must still be checked physically.

## Storage and memory

This C152 has 16MiB flash and 8MiB PSRAM. Current partition layout: 4MiB app0, 4MiB app1, approximately **7.94MiB LittleFS**, plus configuration/partition metadata. LittleFS capacity is not the same as free space: recordings, badges and sounds occupy it. The app already receives storage total/used from firmware status; watch diagnostics also shows usage.

These drivers live in firmware; RGB state, latest measurements and IR captures use RAM and add **no LittleFS files**. Build output records actual firmware slot use. Sensor logging, file export of IR captures and external SD support are not implemented here.

There is no integrated microSD socket on StopWatch. An external SPI SD module is possible in principle through rear GPIO (four signals plus compatible power/GND), but needs wiring, pin ownership and filesystem support. The Grove connector's two signal pins alone are insufficient for normal direct SPI SD wiring. No SD integration or partition migration is included.

Hardware: [M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch). Sensor protocol references: [AHT20 datasheet](https://cdn-learn.adafruit.com/assets/assets/000/091/676/original/AHT20-datasheet-2020-4-16.pdf), [Sensirion SHT3x](https://sensirion.com/products/catalog/SHT31-DIS-B).
