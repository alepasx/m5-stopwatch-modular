#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gpio_lab {
inline bool validTone(uint32_t hz, uint32_t ms) {
    return hz >= 100 && hz <= 10000 && ms >= 20 && ms <= 5000;
}


struct PinMeta {
    uint8_t gpio;
    const char* name;
    const char* location;
    bool adc1;
};

// G0 (BOOT), G19/G20 (USB D-/D+), display/I2S/internal I2C/buttons are excluded on purpose.
inline constexpr std::array<PinMeta, 11> kPins = {{
    {3, "G3", "Right", true},
    {4, "G4", "Right", true},
    {5, "G5", "Right", true},
    {6, "G6", "Right", true},
    {7, "G7", "Right", true},
    {8, "G8", "Right", true},
    {9, "G9", "Left", true},
    {10, "G10", "Grove SDA", true},
    {11, "G11", "Grove SCL", false}, // ADC2 conflicts with Wi-Fi.
    {43, "G43", "Left TX0", false},
    {44, "G44", "Left RX0", false},
}};

inline constexpr size_t kAdcPinCount = 8; // First 8 pins (G3..G10) support ADC1.
inline constexpr size_t kScopeSamples = 80;
inline constexpr size_t kMaxI2cDevices = 16;

constexpr int pinIndex(int gpio) {
    for (size_t i = 0; i < kPins.size(); ++i) {
        if (int(kPins[i].gpio) == gpio) return int(i);
    }
    return -1;
}

constexpr bool isSafePin(int gpio) { return pinIndex(gpio) >= 0; }

constexpr bool supportsAdc(int gpio) {
    const int idx = pinIndex(gpio);
    return idx >= 0 && kPins[size_t(idx)].adc1;
}

enum class PinMode : uint8_t {
    Input,
    InputPullUp,
    InputPullDown,
    Output,
    Pwm,
    Servo,
    Adc
};

inline const char* modeName(PinMode mode) {
    switch (mode) {
    case PinMode::Input: return "input";
    case PinMode::InputPullUp: return "input_pullup";
    case PinMode::InputPullDown: return "input_pulldown";
    case PinMode::Output: return "output";
    case PinMode::Pwm: return "pwm";
    case PinMode::Servo: return "servo";
    case PinMode::Adc: return "adc";
    }
    return "input";
}

inline const char* modeLabel(PinMode mode) {
    switch (mode) {
    case PinMode::Input: return "INPUT";
    case PinMode::InputPullUp: return "PULL-UP";
    case PinMode::InputPullDown: return "PULL-DN";
    case PinMode::Output: return "OUTPUT";
    case PinMode::Pwm: return "PWM";
    case PinMode::Servo: return "SERVO";
    case PinMode::Adc: return "ADC";
    }
    return "INPUT";
}

inline bool parseMode(std::string_view value, PinMode& out) {
    if (value == "input") { out = PinMode::Input; return true; }
    if (value == "input_pullup") { out = PinMode::InputPullUp; return true; }
    if (value == "input_pulldown") { out = PinMode::InputPullDown; return true; }
    if (value == "output") { out = PinMode::Output; return true; }
    if (value == "pwm") { out = PinMode::Pwm; return true; }
    if (value == "servo") { out = PinMode::Servo; return true; }
    if (value == "adc") { out = PinMode::Adc; return true; }
    return false;
}

struct PinState {
    PinMode mode = PinMode::Input;
    bool outputLevel = false;
    bool inputLevel = false;
    uint32_t pwmFreq = 1000;
    uint8_t pwmDuty = 50;
    uint8_t servoAngle = 90;
    uint16_t adcMv = 0;
    uint32_t pulseUntil = 0;
};

constexpr bool isValidPwmFreq(uint32_t freq) { return freq >= 10 && freq <= 40000; }
constexpr bool isValidPulseMs(uint32_t ms) { return ms >= 20 && ms <= 5000; }

constexpr uint32_t pwmDuty12Bit(uint8_t percent) {
    return (std::min<uint32_t>(percent, 100u) * 4095u + 50u) / 100u;
}

constexpr uint32_t servoDuty12Bit(uint8_t angle) {
    const uint32_t clamped = std::min<uint32_t>(angle, 180u);
    const uint32_t us = 500u + (clamped * 2000u) / 180u;
    return (us * 4095u + 10000u) / 20000u; // 50 Hz = 20,000 us period
}

inline bool pulseExpired(const PinState& pin, uint32_t now) {
    return pin.pulseUntil != 0 && int32_t(now - pin.pulseUntil) >= 0;
}

class ScopeBuffer {
public:
    uint8_t pinIdx = 0;
    bool paused = false;

    void clear() { head_ = 0; count_ = 0; }
    size_t count() const { return count_; }

    void push(uint16_t mv) {
        if (paused) return;
        samples_[head_] = std::min<uint16_t>(mv, 3300);
        head_ = (head_ + 1) % kScopeSamples;
        if (count_ < kScopeSamples) ++count_;
    }

    uint16_t at(size_t i) const {
        if (i >= count_) return 0;
        const size_t start = (head_ + kScopeSamples - count_) % kScopeSamples;
        return samples_[(start + i) % kScopeSamples];
    }

    uint16_t latestMv() const { return count_ ? at(count_ - 1) : 0; }

    uint16_t minMv() const {
        if (!count_) return 0;
        uint16_t low = at(0);
        for (size_t i = 1; i < count_; ++i) low = std::min(low, at(i));
        return low;
    }

    uint16_t maxMv() const {
        if (!count_) return 0;
        uint16_t high = at(0);
        for (size_t i = 1; i < count_; ++i) high = std::max(high, at(i));
        return high;
    }

    void selectNextPin(int dir) {
        const int step = dir >= 0 ? 1 : -1;
        pinIdx = uint8_t((int(pinIdx) + int(kAdcPinCount) + step) % int(kAdcPinCount));
        clear();
    }

private:
    std::array<uint16_t, kScopeSamples> samples_{};
    size_t head_ = 0;
    size_t count_ = 0;
};

struct I2cDevice {
    uint8_t addr;
};

inline const char* identifyI2c(uint8_t addr) {
    if (addr == 0x10) return "VEML7700 Light";
    if (addr == 0x23) return "BH1750 Light";
    if (addr >= 0x20 && addr <= 0x27) return "PCF8574 / MCP23017 IO";
    if (addr == 0x29) return "VL53L0X / TSL2591";
    if (addr == 0x38) return "AHT20 / FT6336";
    if (addr == 0x39) return "APDS9960 / TSL2561";
    if (addr == 0x3C || addr == 0x3D) return "SSD1306 / SH1107 OLED";
    if (addr == 0x40) return "INA219 / PCA9685 / SHT20";
    if (addr == 0x44 || addr == 0x45) return "SHT30 / SHT40 Env";
    if (addr >= 0x48 && addr <= 0x4B) return "ADS1115 / TMP102";
    if (addr == 0x53) return "ADXL345 Accel";
    if (addr >= 0x50 && addr <= 0x57) return "AT24C EEPROM";
    if (addr == 0x58) return "SGP30 Gas";
    if (addr == 0x59) return "SGP40 / SGP41 VOC";
    if (addr == 0x5A) return "MLX90614 / MPR121";
    if (addr == 0x5C) return "DHT12 / AM2320";
    if (addr == 0x60) return "ATECC608 / MCP4725";
    if (addr == 0x62) return "SCD40 / SCD41 CO2";
    if (addr == 0x68 || addr == 0x69) return "MPU6050 / DS3231";
    if (addr == 0x70) return "PaHUB / HT16K33";
    if (addr == 0x76 || addr == 0x77) return "BMP280 / BME280 / BME680";
    return "Unknown I2C";
}

enum class NeoEffect : uint8_t { Off, Solid, Rainbow, Chase };

inline const char* effectName(NeoEffect effect) {
    switch (effect) {
    case NeoEffect::Off: return "off";
    case NeoEffect::Solid: return "solid";
    case NeoEffect::Rainbow: return "rainbow";
    case NeoEffect::Chase: return "chase";
    }
    return "off";
}

inline bool parseEffect(std::string_view value, NeoEffect& out) {
    if (value == "off") { out = NeoEffect::Off; return true; }
    if (value == "solid") { out = NeoEffect::Solid; return true; }
    if (value == "rainbow") { out = NeoEffect::Rainbow; return true; }
    if (value == "chase") { out = NeoEffect::Chase; return true; }
    return false;
}

inline void hsvWheel(uint8_t pos, uint8_t& r, uint8_t& g, uint8_t& b) {
    if (pos < 85) {
        r = uint8_t(255 - pos * 3);
        g = uint8_t(pos * 3);
        b = 0;
    } else if (pos < 170) {
        pos -= 85;
        r = 0;
        g = uint8_t(255 - pos * 3);
        b = uint8_t(pos * 3);
    } else {
        pos -= 170;
        r = uint8_t(pos * 3);
        g = 0;
        b = uint8_t(255 - pos * 3);
    }
}

struct NeoPixelConfig {
    uint8_t pin = 10;
    uint8_t count = 8;
    uint8_t brightness = 48;
    uint8_t r = 0, g = 255, b = 128;
    NeoEffect effect = NeoEffect::Off;
    uint16_t step = 0;

    void pixelColor(size_t index, uint8_t& outR, uint8_t& outG, uint8_t& outB) const {
        if (effect == NeoEffect::Off || brightness == 0 || count == 0) {
            outR = outG = outB = 0;
            return;
        }
        const auto scale = [&](uint8_t v, uint8_t div = 1) -> uint8_t {
            return uint8_t(((uint16_t(v) * brightness) / 255u) / div);
        };
        if (effect == NeoEffect::Solid) {
            outR = scale(r);
            outG = scale(g);
            outB = scale(b);
            return;
        }
        const size_t n = std::max<size_t>(1, count);
        if (effect == NeoEffect::Rainbow) {
            uint8_t wr = 0, wg = 0, wb = 0;
            const uint8_t hue = uint8_t(((index * 256u) / n + step) & 255u);
            hsvWheel(hue, wr, wg, wb);
            outR = scale(wr);
            outG = scale(wg);
            outB = scale(wb);
            return;
        }
        const size_t head = step % n;
        const size_t dist = (head + n - (index % n)) % n;
        if (dist == 0) {
            outR = scale(r);
            outG = scale(g);
            outB = scale(b);
        } else if (dist == 1 && n > 1) {
            outR = scale(r, 3);
            outG = scale(g, 3);
            outB = scale(b, 3);
        } else if (dist == 2 && n > 2) {
            outR = scale(r, 9);
            outG = scale(g, 9);
            outB = scale(b, 9);
        } else {
            outR = outG = outB = 0;
        }
    }
};

class UartMonitor {
public:
    static constexpr size_t kMaxLines = 12;
    static constexpr size_t kMaxLineLen = 36;
    static constexpr std::array<uint32_t, 5> kBaudRates = {{9600, 19200, 38400, 57600, 115200}};

    bool active = false;
    bool paused = false;
    uint8_t txPin = 43;
    uint8_t rxPin = 44;
    uint32_t baud = 115200;

    static constexpr bool isValidBaud(uint32_t value) {
        for (uint32_t candidate : kBaudRates) {
            if (candidate == value) return true;
        }
        return false;
    }

    void clear() {
        head_ = 0;
        count_ = 0;
        col_ = 0;
        lineEnded_ = true;
        totalBytes_ = 0;
        lines_[0][0] = '\0';
    }

    size_t lineCount() const { return count_; }
    uint32_t totalBytes() const { return totalBytes_; }

    std::string_view lineAt(size_t i) const {
        if (i >= count_) return {};
        return lines_[(head_ + i) % kMaxLines];
    }

    void pushChar(char raw) {
        if (paused) return;
        ++totalBytes_;
        if (raw == '\r') return;
        if (raw == '\n') {
            if (lineEnded_) {
                openLine();
            }
            col_ = 0;
            lineEnded_ = true;
            return;
        }
        const uint8_t byte = uint8_t(raw);
        const char clean = (byte < 0x20 || byte >= 0x7F) ? '.' : raw;
        if (lineEnded_ || col_ >= kMaxLineLen) {
            openLine();
        }
        const size_t tail = (head_ + count_ - 1) % kMaxLines;
        lines_[tail][col_++] = clean;
        lines_[tail][col_] = '\0';
    }

private:
    void openLine() {
        if (count_ < kMaxLines) {
            ++count_;
        } else {
            head_ = (head_ + 1) % kMaxLines;
        }
        const size_t tail = (head_ + count_ - 1) % kMaxLines;
        col_ = 0;
        lineEnded_ = false;
        lines_[tail][0] = '\0';
    }

    char lines_[kMaxLines][kMaxLineLen + 1]{};
    size_t head_ = 0;
    size_t count_ = 0;
    size_t col_ = 0;
    bool lineEnded_ = true;
    uint32_t totalBytes_ = 0;
};

struct State {
    std::array<PinState, kPins.size()> pins{};
    ScopeBuffer scope;
    std::array<uint8_t, kMaxI2cDevices> i2cAddrs{};
    size_t i2cCount = 0;
    bool i2cScanned = false;
    NeoPixelConfig neo;
    UartMonitor uart;
    bool ext5v = false;
    bool keepActive = false;
    bool irListening = false;

    bool hasActiveHardware() const {
        if (irListening || ext5v || neo.effect != NeoEffect::Off || uart.active) return true;
        for (const auto& pin : pins) {
            if ((pin.mode == PinMode::Output && pin.outputLevel) ||
                pin.mode == PinMode::Pwm ||
                pin.mode == PinMode::Servo) {
                return true;
            }
        }
        return false;
    }
};

} // namespace gpio_lab
