#include "gpio_service.h"
#if STOPWATCH_WITH_GPIO
#include <Arduino.h>
#include <M5Unified.h>
#include <algorithm>
#include <cstring>
#include <vector>

namespace gpio_hw {

GpioService& service() {
    static GpioService instance;
    return instance;
}

void GpioService::begin() {
    safeOffAll();
}

void GpioService::detachPinPeripherals(uint8_t gpio) {
    benchReleasePin(gpio);
    const int idx = gpio_lab::pinIndex(gpio);
    if (idx >= 0 && ledcAttached_[size_t(idx)]) {
        ledcDetach(gpio);
        ledcAttached_[size_t(idx)] = false;
    }
    if (rmtPin_ == int(gpio)) {
        stopNeoPixel();
    }
    if (state_.uart.active && (state_.uart.txPin == gpio || state_.uart.rxPin == gpio)) {
        stopUart();
    }
}

bool GpioService::setExt5v(bool on) {
    M5.Power.setExtOutput(on);
    state_.ext5v = on;
    return true;
}

void GpioService::setKeepActive(bool on) {
    state_.keepActive = on;
}

bool GpioService::setPinMode(uint8_t gpio, gpio_lab::PinMode mode, String& error) {
    const int idx = gpio_lab::pinIndex(gpio);
    if (idx < 0) {
        error = "Blocked or unknown GPIO pin";
        return false;
    }
    if (mode == gpio_lab::PinMode::Adc && !gpio_lab::supportsAdc(gpio)) {
        error = "ADC only supported on G3-G10 (ADC1)";
        return false;
    }
    detachPinPeripherals(gpio);

    auto& p = state_.pins[size_t(idx)];
    p.mode = mode;
    p.pulseUntil = 0;

    switch (mode) {
    case gpio_lab::PinMode::Input:
        pinMode(gpio, INPUT);
        p.inputLevel = digitalRead(gpio) != 0;
        break;
    case gpio_lab::PinMode::InputPullUp:
        pinMode(gpio, INPUT_PULLUP);
        p.inputLevel = digitalRead(gpio) != 0;
        break;
    case gpio_lab::PinMode::InputPullDown:
        pinMode(gpio, INPUT_PULLDOWN);
        p.inputLevel = digitalRead(gpio) != 0;
        break;
    case gpio_lab::PinMode::Output:
        pinMode(gpio, OUTPUT);
        digitalWrite(gpio, p.outputLevel ? HIGH : LOW);
        break;
    case gpio_lab::PinMode::Pwm:
        if (!ledcAttach(gpio, p.pwmFreq, 12)) {
            p.mode = gpio_lab::PinMode::Input;
            pinMode(gpio, INPUT);
            error = "LEDC PWM channel unavailable";
            return false;
        }
        ledcAttached_[size_t(idx)] = true;
        ledcWrite(gpio, gpio_lab::pwmDuty12Bit(p.pwmDuty));
        p.outputLevel = p.pwmDuty > 0;
        break;
    case gpio_lab::PinMode::Servo:
        p.pwmFreq = 50;
        if (!ledcAttach(gpio, 50, 12)) {
            p.mode = gpio_lab::PinMode::Input;
            pinMode(gpio, INPUT);
            error = "LEDC servo channel unavailable";
            return false;
        }
        ledcAttached_[size_t(idx)] = true;
        ledcWrite(gpio, gpio_lab::servoDuty12Bit(p.servoAngle));
        p.outputLevel = true;
        break;
    case gpio_lab::PinMode::Adc:
        pinMode(gpio, INPUT);
        analogReadResolution(12);
        analogSetPinAttenuation(gpio, ADC_11db);
        p.adcMv = uint16_t(std::min<uint32_t>(3300u, analogReadMilliVolts(gpio)));
        break;
    }
    return true;
}

bool GpioService::playTone(uint8_t gpio, uint32_t hz, uint32_t ms, String& error) {
    if (!gpio_lab::validTone(hz, ms)) {
        error = "Tone requires 100-10000 Hz and 20-5000 ms";
        return false;
    }
    if (!setPwm(gpio, hz, 50, error)) return false;
    uint32_t until = millis() + ms;
    state_.pins[size_t(gpio_lab::pinIndex(gpio))].pulseUntil = until ? until : 1;
    return true;
}

bool GpioService::setOutputLevel(uint8_t gpio, bool high, String& error) {
    const int idx = gpio_lab::pinIndex(gpio);
    if (idx < 0) {
        error = "Blocked or unknown GPIO pin";
        return false;
    }
    auto& p = state_.pins[size_t(idx)];
    p.outputLevel = high;
    p.pulseUntil = 0;
    if (p.mode != gpio_lab::PinMode::Output) {
        return setPinMode(gpio, gpio_lab::PinMode::Output, error);
    }
    digitalWrite(gpio, high ? HIGH : LOW);
    return true;
}

bool GpioService::triggerPulse(uint8_t gpio, uint32_t durationMs, uint32_t now, String& error) {
    const int idx = gpio_lab::pinIndex(gpio);
    if (idx < 0) {
        error = "Blocked or unknown GPIO pin";
        return false;
    }
    if (!gpio_lab::isValidPulseMs(durationMs)) {
        error = "Pulse duration must be 20-5000 ms";
        return false;
    }
    if (!setOutputLevel(gpio, true, error)) return false;
    uint32_t until = now + durationMs;
    if (until == 0) until = 1; // Keep zero reserved for inactive pulse.
    state_.pins[size_t(idx)].pulseUntil = until;
    return true;
}

bool GpioService::setPwm(uint8_t gpio, uint32_t freq, uint8_t duty, String& error) {
    const int idx = gpio_lab::pinIndex(gpio);
    if (idx < 0) {
        error = "Blocked or unknown GPIO pin";
        return false;
    }
    if (!gpio_lab::isValidPwmFreq(freq)) {
        error = "PWM frequency must be 10-40000 Hz";
        return false;
    }
    if (duty > 100) {
        error = "PWM duty must be 0-100%";
        return false;
    }
    auto& p = state_.pins[size_t(idx)];
    p.pwmFreq = freq;
    p.pwmDuty = duty;
    return setPinMode(gpio, gpio_lab::PinMode::Pwm, error);
}

bool GpioService::setServo(uint8_t gpio, uint8_t angle, String& error) {
    const int idx = gpio_lab::pinIndex(gpio);
    if (idx < 0) {
        error = "Blocked or unknown GPIO pin";
        return false;
    }
    if (angle > 180) {
        error = "Servo angle must be 0-180 deg";
        return false;
    }
    auto& p = state_.pins[size_t(idx)];
    p.servoAngle = angle;
    return setPinMode(gpio, gpio_lab::PinMode::Servo, error);
}

void GpioService::sampleAllInputs() {
    for (size_t i = 0; i < gpio_lab::kPins.size(); ++i) {
        const uint8_t gpio = gpio_lab::kPins[i].gpio;
        auto& p = state_.pins[i];
        if (p.mode == gpio_lab::PinMode::Input ||
            p.mode == gpio_lab::PinMode::InputPullUp ||
            p.mode == gpio_lab::PinMode::InputPullDown) {
            p.inputLevel = digitalRead(gpio) != 0;
        } else if (p.mode == gpio_lab::PinMode::Adc) {
            analogReadResolution(12);
            analogSetPinAttenuation(gpio, ADC_11db);
            p.adcMv = uint16_t(std::min<uint32_t>(3300u, analogReadMilliVolts(gpio)));
        }
    }
}

bool GpioService::isPinBusyForScope(size_t idx) const {
    const uint8_t gpio = gpio_lab::kPins[idx].gpio;
    const auto mode = state_.pins[idx].mode;
    return mode == gpio_lab::PinMode::Output ||
           mode == gpio_lab::PinMode::Pwm ||
           mode == gpio_lab::PinMode::Servo ||
           irPin_ == int(gpio) ||
           rmtPin_ == int(gpio) ||
           (state_.uart.active && (state_.uart.txPin == gpio || state_.uart.rxPin == gpio));
}

void GpioService::sampleScope() {
    const size_t idx = std::min<size_t>(state_.scope.pinIdx, gpio_lab::kAdcPinCount - 1);
    if (isPinBusyForScope(idx)) {
        state_.scope.push(0);
        return;
    }
    const uint8_t gpio = gpio_lab::kPins[idx].gpio;
    if (state_.pins[idx].mode == gpio_lab::PinMode::Input) {
        pinMode(gpio, INPUT);
    }
    analogReadResolution(12);
    analogSetPinAttenuation(gpio, ADC_11db);
    const uint16_t mv = uint16_t(std::min<uint32_t>(3300u, analogReadMilliVolts(gpio)));
    state_.pins[idx].adcMv = mv;
    state_.scope.push(mv);
}

size_t GpioService::scanI2c() {
    for (uint8_t gpio : {uint8_t(10), uint8_t(11)}) {
        detachPinPeripherals(gpio);
        const int idx = gpio_lab::pinIndex(gpio);
        if (idx >= 0) {
            state_.pins[size_t(idx)].mode = gpio_lab::PinMode::Input;
            state_.pins[size_t(idx)].outputLevel = false;
            state_.pins[size_t(idx)].pulseUntil = 0;
        }
    }

    state_.i2cCount = 0;
    const i2c_port_t port = M5.Ex_I2C.getPort() >= 0
        ? static_cast<i2c_port_t>(M5.Ex_I2C.getPort())
        : I2C_NUM_0;
    if (M5.Ex_I2C.begin(port, 10, 11)) {
        for (uint8_t addr = 0x08; addr < 0x78 && state_.i2cCount < gpio_lab::kMaxI2cDevices; ++addr) {
            if (M5.Ex_I2C.scanID(addr)) {
                state_.i2cAddrs[state_.i2cCount++] = addr;
            }
        }
        M5.Ex_I2C.release();
    }
    pinMode(10, INPUT);
    pinMode(11, INPUT);
    state_.i2cScanned = true;
    return state_.i2cCount;
}

void GpioService::transmitNeoPixel() {
    if (rmtPin_ < 0 || state_.neo.count == 0) return;
    const size_t totalSymbols = size_t(state_.neo.count) * 24u;
    std::vector<rmt_data_t> symbols(totalSymbols);
    size_t pos = 0;
    for (size_t i = 0; i < state_.neo.count; ++i) {
        uint8_t r = 0, g = 0, b = 0;
        state_.neo.pixelColor(i, r, g, b);
        const uint8_t channels[3] = {g, r, b}; // WS2812B wire order: GRB
        for (uint8_t value : channels) {
            for (int bit = 7; bit >= 0; --bit) {
                rmt_data_t& sym = symbols[pos++];
                if ((value >> bit) & 1u) {
                    sym.level0 = 1; sym.duration0 = 8; // 0.8 us
                    sym.level1 = 0; sym.duration1 = 4; // 0.4 us
                } else {
                    sym.level0 = 1; sym.duration0 = 4; // 0.4 us
                    sym.level1 = 0; sym.duration1 = 8; // 0.8 us
                }
            }
        }
    }
    rmtWrite(rmtPin_, symbols.data(), symbols.size(), 100);
}

void GpioService::stopNeoPixel() {
    if (rmtPin_ < 0) {
        state_.neo.effect = gpio_lab::NeoEffect::Off;
        return;
    }
    const int pin = rmtPin_;
    state_.neo.effect = gpio_lab::NeoEffect::Off;
    transmitNeoPixel();
    rmtDeinit(pin);
    pinMode(pin, INPUT);
    rmtPin_ = -1;
}

bool GpioService::setNeoPixel(const gpio_lab::NeoPixelConfig& next, String& error) {
    if (!gpio_lab::isSafePin(next.pin)) {
        error = "Blocked or unknown NeoPixel pin";
        return false;
    }
    if (next.count < 1 || next.count > 60) {
        error = "LED count must be 1-60";
        return false;
    }
    if (next.effect == gpio_lab::NeoEffect::Off) {
        stopNeoPixel();
        state_.neo = next;
        state_.neo.effect = gpio_lab::NeoEffect::Off;
        return true;
    }
    if (rmtPin_ >= 0 && rmtPin_ != int(next.pin)) {
        stopNeoPixel();
    }
    if (rmtPin_ != int(next.pin)) {
        detachPinPeripherals(next.pin);
        const int idx = gpio_lab::pinIndex(next.pin);
        if (idx >= 0) {
            state_.pins[size_t(idx)].mode = gpio_lab::PinMode::Input;
            state_.pins[size_t(idx)].outputLevel = false;
            state_.pins[size_t(idx)].pulseUntil = 0;
        }
        if (!rmtInit(next.pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000)) {
            pinMode(next.pin, INPUT);
            error = "RMT initialization failed";
            return false;
        }
        rmtPin_ = int(next.pin);
    }
    state_.neo = next;
    lastNeoTick_ = millis();
    transmitNeoPixel();
    return true;
}

bool GpioService::startUart(uint8_t txPin, uint8_t rxPin, uint32_t baud, String& error) {
    if (!gpio_lab::isSafePin(txPin) || !gpio_lab::isSafePin(rxPin) || txPin == rxPin) {
        error = "Select two distinct safe UART pins";
        return false;
    }
    if (!gpio_lab::UartMonitor::isValidBaud(baud)) {
        error = "Unsupported baud rate";
        return false;
    }
    stopUart();
    for (uint8_t gpio : {txPin, rxPin}) {
        detachPinPeripherals(gpio);
        const int idx = gpio_lab::pinIndex(gpio);
        if (idx >= 0) {
            state_.pins[size_t(idx)].mode = gpio_lab::PinMode::Input;
            state_.pins[size_t(idx)].outputLevel = false;
            state_.pins[size_t(idx)].pulseUntil = 0;
        }
    }
    Serial1.setRxBufferSize(1024);
    Serial1.begin(baud, SERIAL_8N1, rxPin, txPin);
    state_.uart.txPin = txPin;
    state_.uart.rxPin = rxPin;
    state_.uart.baud = baud;
    state_.uart.active = true;
    return true;
}

void GpioService::stopUart() {
    if (!state_.uart.active) return;
    Serial1.end();
    pinMode(state_.uart.txPin, INPUT);
    pinMode(state_.uart.rxPin, INPUT);
    state_.uart.active = false;
}

bool GpioService::sendUart(const String& text, String& error) {
    if (!state_.uart.active) {
        error = "Start UART monitor first";
        return false;
    }
    if (text.length() > 128) {
        error = "UART text too long";
        return false;
    }
    Serial1.print(text);
    return true;
}

void GpioService::safeOffAll() {
    stopRgb();stopIr();
    stopNeoPixel();
    stopUart();
    for (size_t i = 0; i < gpio_lab::kPins.size(); ++i) {
        const uint8_t gpio = gpio_lab::kPins[i].gpio;
        if (ledcAttached_[i]) {
            ledcDetach(gpio);
            ledcAttached_[i] = false;
        }
        pinMode(gpio, INPUT);
        auto& p = state_.pins[i];
        p.mode = gpio_lab::PinMode::Input;
        p.outputLevel = false;
        p.inputLevel = digitalRead(gpio) != 0;
        p.adcMv = 0;
        p.pulseUntil = 0;
    }
    M5.Power.setExtOutput(false);
    state_.ext5v = false;
}

void GpioService::onPageLeave() {
    if (!state_.keepActive) {
        safeOffAll();
    }
}

bool GpioService::tick(uint32_t now) {
    bool changed = false;
    for (size_t i = 0; i < gpio_lab::kPins.size(); ++i) {
        auto& p = state_.pins[i];
        if (gpio_lab::pulseExpired(p, now)) {
            p.pulseUntil = 0;
            p.outputLevel = false;
            if (p.mode == gpio_lab::PinMode::Pwm) {
                String error;
                setPinMode(gpio_lab::kPins[i].gpio, gpio_lab::PinMode::Input, error);
            }
            if (p.mode == gpio_lab::PinMode::Output) {
                digitalWrite(gpio_lab::kPins[i].gpio, LOW);
            }
            changed = true;
        }
    }
    if ((state_.neo.effect == gpio_lab::NeoEffect::Rainbow ||
         state_.neo.effect == gpio_lab::NeoEffect::Chase) &&
        rmtPin_ >= 0 && uint32_t(now - lastNeoTick_) >= 50) {
        lastNeoTick_ = now;
        state_.neo.step = uint16_t((state_.neo.step + (state_.neo.effect == gpio_lab::NeoEffect::Rainbow ? 4u : 1u)) & 0xFFFFu);
        transmitNeoPixel();
    }
    if (state_.uart.active) {
        int count = 0;
        while (Serial1.available() > 0 && count < 128) {
            state_.uart.pushChar(char(Serial1.read()));
            ++count;
            changed = true;
        }
    }
    changed=benchTick() || changed;
    return changed;
}

void GpioService::statusJson(JsonObject out) const {
    benchStatus(out["bench"].to<JsonObject>());
    out["ext5v"] = state_.ext5v;
    out["keep_active"] = state_.keepActive;
    out["active"] = state_.hasActiveHardware();

    auto pins = out["pins"].to<JsonArray>();
    for (size_t i = 0; i < gpio_lab::kPins.size(); ++i) {
        const auto& meta = gpio_lab::kPins[i];
        const auto& p = state_.pins[i];
        auto item = pins.add<JsonObject>();
        item["gpio"] = meta.gpio;
        item["name"] = meta.name;
        item["location"] = meta.location;
        item["adc1"] = meta.adc1;
        item["mode"] = gpio_lab::modeName(p.mode);
        item["level"] = (p.mode == gpio_lab::PinMode::Output ||
                         p.mode == gpio_lab::PinMode::Pwm ||
                         p.mode == gpio_lab::PinMode::Servo)
            ? p.outputLevel
            : p.inputLevel;
        item["freq"] = p.pwmFreq;
        item["duty"] = p.pwmDuty;
        item["angle"] = p.servoAngle;
        item["mv"] = p.adcMv;
        item["pulsing"] = p.pulseUntil != 0;
    }

    auto i2c = out["i2c"].to<JsonArray>();
    for (size_t i = 0; i < state_.i2cCount; ++i) {
        auto item = i2c.add<JsonObject>();
        const uint8_t addr = state_.i2cAddrs[i];
        char hex[6];
        std::snprintf(hex, sizeof(hex), "0x%02X", addr);
        item["addr"] = addr;
        item["hex"] = hex;
        item["guess"] = gpio_lab::identifyI2c(addr);
    }
    out["i2c_scanned"] = state_.i2cScanned;

    auto neo = out["neo"].to<JsonObject>();
    neo["pin"] = state_.neo.pin;
    neo["count"] = state_.neo.count;
    neo["brightness"] = state_.neo.brightness;
    neo["r"] = state_.neo.r;
    neo["g"] = state_.neo.g;
    neo["b"] = state_.neo.b;
    neo["effect"] = gpio_lab::effectName(state_.neo.effect);

    auto uart = out["uart"].to<JsonObject>();
    uart["active"] = state_.uart.active;
    uart["paused"] = state_.uart.paused;
    uart["tx"] = state_.uart.txPin;
    uart["rx"] = state_.uart.rxPin;
    uart["baud"] = state_.uart.baud;
    uart["bytes"] = state_.uart.totalBytes();
    auto lines = uart["lines"].to<JsonArray>();
    for (size_t i = 0; i < state_.uart.lineCount(); ++i) {
        const auto line = state_.uart.lineAt(i);
        lines.add(line.empty() ? "" : line.data());
    }
}

bool GpioService::command(const String& op, JsonObjectConst input, JsonObject out, String& error) {
    if(op=="gpio.bench") { benchCommand(input,out,error);return true; }
    if (op == "gpio.get") {
        sampleAllInputs();
        statusJson(out);
        return true;
    }

    if (op == "gpio.set") {
        if (!input["tone_hz"].isUnbound()) {
            if (!input["pin"].is<int>() || !gpio_lab::isSafePin(input["pin"].as<int>()) ||
                !input["tone_hz"].is<uint32_t>() || !input["tone_ms"].is<uint32_t>()) {
                error = "Invalid tone pin, frequency or duration";
                return true;
            }
            playTone(uint8_t(input["pin"].as<int>()), input["tone_hz"].as<uint32_t>(), input["tone_ms"].as<uint32_t>(), error);
            statusJson(out);
            return true;
        }

        if (!input["action"].isUnbound()) {
            if (!input["action"].is<const char*>()) {
                error = "Invalid GPIO action";
                return true;
            }
            const String action = input["action"].as<String>();
            if (action == "safe_off") {
                safeOffAll();
                statusJson(out);
                return true;
            }
            error = "Unknown GPIO action";
            return true;
        }

        bool hasKeep = false, keepVal = state_.keepActive;
        if (!input["keep_active"].isUnbound()) {
            if (!input["keep_active"].is<bool>()) {
                error = "Invalid keep_active";
                return true;
            }
            hasKeep = true;
            keepVal = input["keep_active"].as<bool>();
        }

        bool hasExt5v = false, ext5vVal = state_.ext5v;
        if (!input["ext5v"].isUnbound()) {
            if (!input["ext5v"].is<bool>()) {
                error = "Invalid ext5v";
                return true;
            }
            hasExt5v = true;
            ext5vVal = input["ext5v"].as<bool>();
        }

        int pinIdx = -1;
        uint8_t gpio = 0;
        bool hasMode = false;
        gpio_lab::PinMode mode = gpio_lab::PinMode::Input;
        bool hasLevel = false, levelVal = false;
        bool hasPulse = false; uint32_t pulseMs = 0;
        bool hasFreq = false; uint32_t freqVal = 1000;
        bool hasDuty = false; uint8_t dutyVal = 50;
        bool hasAngle = false; uint8_t angleVal = 90;

        if (!input["pin"].isUnbound()) {
            if (!input["pin"].is<int>()) {
                error = "Invalid pin";
                return true;
            }
            const int candidate = input["pin"].as<int>();
            pinIdx = gpio_lab::pinIndex(candidate);
            if (pinIdx < 0) {
                error = "Blocked or unknown GPIO pin";
                return true;
            }
            gpio = uint8_t(candidate);
            const auto& cur = state_.pins[size_t(pinIdx)];
            mode = cur.mode;
            freqVal = cur.pwmFreq;
            dutyVal = cur.pwmDuty;
            angleVal = cur.servoAngle;
            levelVal = cur.outputLevel;

            if (!input["mode"].isUnbound()) {
                if (!input["mode"].is<const char*>()) {
                    error = "Invalid pin mode";
                    return true;
                }
                const auto text = input["mode"].as<JsonString>();
                if (!gpio_lab::parseMode(std::string_view(text.c_str(), text.size()), mode)) {
                    error = "Unknown pin mode";
                    return true;
                }
                if (mode == gpio_lab::PinMode::Adc && !gpio_lab::supportsAdc(gpio)) {
                    error = "ADC only supported on G3-G10 (ADC1)";
                    return true;
                }
                hasMode = true;
            }
            if (!input["level"].isUnbound()) {
                if (!input["level"].is<bool>()) {
                    error = "Invalid level";
                    return true;
                }
                hasLevel = true;
                levelVal = input["level"].as<bool>();
            }
            if (!input["pulse_ms"].isUnbound()) {
                if (!input["pulse_ms"].is<uint32_t>() || !gpio_lab::isValidPulseMs(input["pulse_ms"].as<uint32_t>())) {
                    error = "Pulse duration must be 20-5000 ms";
                    return true;
                }
                hasPulse = true;
                pulseMs = input["pulse_ms"].as<uint32_t>();
            }
            if (!input["freq"].isUnbound()) {
                if (!input["freq"].is<uint32_t>() || !gpio_lab::isValidPwmFreq(input["freq"].as<uint32_t>())) {
                    error = "PWM frequency must be 10-40000 Hz";
                    return true;
                }
                hasFreq = true;
                freqVal = input["freq"].as<uint32_t>();
            }
            if (!input["duty"].isUnbound()) {
                if (!input["duty"].is<int>() || input["duty"].as<int>() < 0 || input["duty"].as<int>() > 100) {
                    error = "PWM duty must be 0-100%";
                    return true;
                }
                hasDuty = true;
                dutyVal = uint8_t(input["duty"].as<int>());
            }
            if (!input["angle"].isUnbound()) {
                if (!input["angle"].is<int>() || input["angle"].as<int>() < 0 || input["angle"].as<int>() > 180) {
                    error = "Servo angle must be 0-180 deg";
                    return true;
                }
                hasAngle = true;
                angleVal = uint8_t(input["angle"].as<int>());
            }
        }

        if (hasKeep) setKeepActive(keepVal);
        if (hasExt5v) setExt5v(ext5vVal);
        if (pinIdx >= 0) {
            if (hasPulse) {
                triggerPulse(gpio, pulseMs, millis(), error);
            } else if (hasMode) {
                auto& p = state_.pins[size_t(pinIdx)];
                if (hasLevel) p.outputLevel = levelVal;
                if (hasFreq) p.pwmFreq = freqVal;
                if (hasDuty) p.pwmDuty = dutyVal;
                if (hasAngle) p.servoAngle = angleVal;
                setPinMode(gpio, mode, error);
            } else if (hasFreq || hasDuty) {
                setPwm(gpio, freqVal, dutyVal, error);
            } else if (hasAngle) {
                setServo(gpio, angleVal, error);
            } else if (hasLevel) {
                setOutputLevel(gpio, levelVal, error);
            }
        }
        statusJson(out);
        return true;
    }

    if (op == "gpio.i2c.scan") {
        scanI2c();
        statusJson(out);
        return true;
    }

    if (op == "gpio.neopixel") {
        gpio_lab::NeoPixelConfig next = state_.neo;
        if (!input["pin"].isUnbound()) {
            if (!input["pin"].is<int>() || !gpio_lab::isSafePin(input["pin"].as<int>())) {
                error = "Blocked or unknown NeoPixel pin";
                return true;
            }
            next.pin = uint8_t(input["pin"].as<int>());
        }
        if (!input["count"].isUnbound()) {
            if (!input["count"].is<int>() || input["count"].as<int>() < 1 || input["count"].as<int>() > 60) {
                error = "LED count must be 1-60";
                return true;
            }
            next.count = uint8_t(input["count"].as<int>());
        }
        if (!input["brightness"].isUnbound()) {
            if (!input["brightness"].is<int>() || input["brightness"].as<int>() < 0 || input["brightness"].as<int>() > 255) {
                error = "Brightness must be 0-255";
                return true;
            }
            next.brightness = uint8_t(input["brightness"].as<int>());
        }
        for (auto pair : {std::pair{"r", &next.r}, std::pair{"g", &next.g}, std::pair{"b", &next.b}}) {
            if (!input[pair.first].isUnbound()) {
                if (!input[pair.first].is<int>() || input[pair.first].as<int>() < 0 || input[pair.first].as<int>() > 255) {
                    error = "Color channel must be 0-255";
                    return true;
                }
                *pair.second = uint8_t(input[pair.first].as<int>());
            }
        }
        if (!input["effect"].isUnbound()) {
            if (!input["effect"].is<const char*>()) {
                error = "Invalid NeoPixel effect";
                return true;
            }
            const auto effText = input["effect"].as<JsonString>();
            if (!gpio_lab::parseEffect(std::string_view(effText.c_str(), effText.size()), next.effect)) {
                error = "Unknown NeoPixel effect";
                return true;
            }
        }
        setNeoPixel(next, error);
        statusJson(out);
        return true;
    }

    if (op == "gpio.uart") {
        if (!input["action"].is<const char*>()) {
            error = "Missing UART action";
            return true;
        }
        const String action = input["action"].as<String>();
        if (action == "start") {
            uint8_t tx = state_.uart.txPin;
            uint8_t rx = state_.uart.rxPin;
            uint32_t baud = state_.uart.baud;
            if (!input["tx"].isUnbound()) {
                if (!input["tx"].is<int>() || !gpio_lab::isSafePin(input["tx"].as<int>())) {
                    error = "Blocked or unknown TX pin";
                    return true;
                }
                tx = uint8_t(input["tx"].as<int>());
            }
            if (!input["rx"].isUnbound()) {
                if (!input["rx"].is<int>() || !gpio_lab::isSafePin(input["rx"].as<int>())) {
                    error = "Blocked or unknown RX pin";
                    return true;
                }
                rx = uint8_t(input["rx"].as<int>());
            }
            if (tx == rx) {
                error = "Select two distinct safe UART pins";
                return true;
            }
            if (!input["baud"].isUnbound()) {
                if (!input["baud"].is<uint32_t>() || !gpio_lab::UartMonitor::isValidBaud(input["baud"].as<uint32_t>())) {
                    error = "Unsupported baud rate";
                    return true;
                }
                baud = input["baud"].as<uint32_t>();
            }
            startUart(tx, rx, baud, error);
        } else if (action == "stop") {
            stopUart();
        } else if (action == "clear") {
            state_.uart.clear();
        } else if (action == "pause") {
            if (!input["paused"].isUnbound()) {
                if (!input["paused"].is<bool>()) {
                    error = "Invalid paused flag";
                    return true;
                }
                state_.uart.paused = input["paused"].as<bool>();
            } else {
                state_.uart.paused = !state_.uart.paused;
            }
        } else if (action == "send") {
            if (!input["text"].is<const char*>()) {
                error = "Missing UART text";
                return true;
            }
            const auto raw = input["text"].as<JsonString>();
            if (raw.size() > 128 || std::strlen(raw.c_str()) != raw.size()) {
                error = "UART text too long";
                return true;
            }
            sendUart(String(raw.c_str()), error);
        } else {
            error = "Unknown UART action";
        }
        statusJson(out);
        return true;
    }

    return false;
}

} // namespace gpio_hw

#endif
