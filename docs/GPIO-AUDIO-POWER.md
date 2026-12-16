# GPIO buzzer, Grove UART and power-button limits

## Timed tone output

On the watch: GPIO → IO → select a pin → TONE 500ms. The pin's PWM frequency is used when between 100 and 10000 Hz; otherwise the tone defaults to 1000 Hz. Choose PWM and FREQ to change pitch. STOP releases the selected pin to input. The output ends automatically after 500 ms.

On Android: Tools → GPIO → Buzzer / tone output. Select a pin in Pin Workbench, choose 440/1000/2000/4000 Hz, and play a 500 ms tone or stop. Firmware BLE requests may specify 20–5000 ms. These are square-wave test tones, not music playback or a speaker DAC.

Use an appropriate passive piezo or an external driver/amplifier input. Ordinary low-impedance speakers and tweeters require an amplifier; an active buzzer normally uses digital on/off and has its own pitch. GPIO is 3.3V logic even when the module is powered from Grove 5V. Check the actual buzzer module's electrical ratings before wiring it. Default Safe-Off on page exit stops output unless BG is enabled; timed tones still expire in BG.

## Is the side connector UART?

It is Grove Port A: GND, 5V, GPIO10, GPIO11. Conventionally it is I2C (SDA=10, SCL=11), but ESP32 pin routing also permits TTL UART on those GPIOs. In Tools → GPIO → UART select TX=10, RX=11 (or swap to match your device), select the baud rate, then start. Connect TX to the other device's RX, RX to its TX, and share ground. Only use compatible 3.3V logic; this is not RS-232 voltage-level serial. Do not run I2C and UART on the same pins simultaneously.

## Physical power button

M5Stack documents single-click power-on/reset, double-click power-off, and hold-to-enter-download-mode. This key is handled by the M5PM1 controller rather than a normal application GPIO. The ESP32 firmware cannot provide the requested short-click display sleep, long-hold confirmation menu and longer-hold hard reset by intercepting normal button events. No PMIC firmware modification is included.

An on-screen power menu is the proposed software alternative; the user's control preference is pending. The existing physical recovery/download actions remain available. No power-button behavior has been changed in this branch.

Hardware reference: https://docs.m5stack.com/en/core/StopWatch
