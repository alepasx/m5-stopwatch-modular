#include "gpio_model.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <string>

void pinCatalogAndGuards() {
    using namespace gpio_lab;
    static_assert(kPins.size() == 11);
    for (int safe : {3, 4, 5, 6, 7, 8, 9, 10, 11, 43, 44}) {
        assert(isSafePin(safe) && pinIndex(safe) >= 0);
    }
    for (int blocked : {0, 1, 2, 12, 13, 14, 15, 19, 20, 21, 38, 39, 40, 47, 48, -1, 99}) {
        assert(!isSafePin(blocked) && pinIndex(blocked) == -1 && !supportsAdc(blocked));
    }
    for (int adcPin : {3, 4, 5, 6, 7, 8, 9, 10}) assert(supportsAdc(adcPin));
    for (int noAdc : {11, 43, 44}) assert(!supportsAdc(noAdc));
}

void modesAndDutyMath() {
    using namespace gpio_lab;
    PinMode parsed = PinMode::Input;
    for (PinMode m : {PinMode::Input, PinMode::InputPullUp, PinMode::InputPullDown, PinMode::Output, PinMode::Pwm, PinMode::Servo, PinMode::Adc}) {
        assert(parseMode(modeName(m), parsed) && parsed == m);
        assert(std::string_view(modeLabel(m)).size() > 0);
    }
    assert(!parseMode("usb_dp", parsed));
    assert(!parseMode("", parsed));

    assert(pwmDuty12Bit(0) == 0);
    assert(pwmDuty12Bit(50) == 2048);
    assert(pwmDuty12Bit(100) == 4095);
    assert(pwmDuty12Bit(255) == 4095);

    // 50 Hz period = 20000 us -> 500 us (~102), 1500 us (~307), 2500 us (~512).
    assert(servoDuty12Bit(0) == 102);
    assert(servoDuty12Bit(90) == 307);
    assert(servoDuty12Bit(180) == 512);
    assert(servoDuty12Bit(250) == 512);

    assert(!isValidPwmFreq(9) && isValidPwmFreq(10) && isValidPwmFreq(40000) && !isValidPwmFreq(40001));
    assert(!isValidPulseMs(19) && isValidPulseMs(20) && isValidPulseMs(5000) && !isValidPulseMs(5001));

    PinState p;
    assert(!pulseExpired(p, 1000));
    p.pulseUntil = 1200;
    assert(!pulseExpired(p, 1199));
    assert(pulseExpired(p, 1200));
    constexpr uint32_t maxT = std::numeric_limits<uint32_t>::max();
    p.pulseUntil = 100; // rolled over from maxT - 100
    assert(!pulseExpired(p, maxT - 50));
    assert(pulseExpired(p, 100));
}

void scopeRingBuffer() {
    using namespace gpio_lab;
    ScopeBuffer scope;
    assert(scope.count() == 0 && scope.latestMv() == 0 && scope.minMv() == 0 && scope.maxMv() == 0);
    for (uint16_t i = 0; i < 100; ++i) scope.push(i * 40);
    assert(scope.count() == kScopeSamples);
    // Samples 0..19 evicted; sample at index 0 corresponds to i = 20 (800 mV).
    assert(scope.at(0) == 800);
    assert(scope.minMv() == 800);
    // i = 83..99 clamped to 3300 mV (83 * 40 = 3320 -> 3300).
    assert(scope.maxMv() == 3300 && scope.latestMv() == 3300);

    scope.paused = true;
    scope.push(111);
    assert(scope.latestMv() == 3300);
    scope.paused = false;

    scope.selectNextPin(-1);
    assert(scope.pinIdx == kAdcPinCount - 1 && scope.count() == 0);
    scope.selectNextPin(1);
    assert(scope.pinIdx == 0);
}

void i2cChipIdentification() {
    using namespace gpio_lab;
    assert(std::string(identifyI2c(0x3C)) == "SSD1306 / SH1107 OLED");
    assert(std::string(identifyI2c(0x44)) == "SHT30 / SHT40 Env");
    assert(std::string(identifyI2c(0x76)) == "BMP280 / BME280 / BME680");
    assert(std::string(identifyI2c(0x21)) == "PCF8574 / MCP23017 IO");
    assert(std::string(identifyI2c(0x54)) == "AT24C EEPROM");
    assert(std::string(identifyI2c(0x19)) == "Unknown I2C");
}

void neoPixelPatterns() {
    using namespace gpio_lab;
    NeoPixelConfig neo;
    uint8_t r = 1, g = 1, b = 1;
    neo.pixelColor(0, r, g, b);
    assert(r == 0 && g == 0 && b == 0); // Off

    NeoEffect eff = NeoEffect::Off;
    for (NeoEffect e : {NeoEffect::Off, NeoEffect::Solid, NeoEffect::Rainbow, NeoEffect::Chase}) {
        assert(parseEffect(effectName(e), eff) && eff == e);
    }
    assert(!parseEffect("strobe", eff));

    neo.effect = NeoEffect::Solid;
    neo.brightness = 255;
    neo.r = 120; neo.g = 60; neo.b = 30;
    neo.pixelColor(3, r, g, b);
    assert(r == 120 && g == 60 && b == 30);

    neo.brightness = 85; // ~1/3
    neo.pixelColor(0, r, g, b);
    assert(r == 40 && g == 20 && b == 10);

    neo.effect = NeoEffect::Rainbow;
    neo.count = 8;
    neo.brightness = 255;
    neo.step = 0;
    uint8_t r2 = 0, g2 = 0, b2 = 0;
    neo.pixelColor(0, r, g, b);
    neo.pixelColor(2, r2, g2, b2);
    assert(r != r2 || g != g2 || b != b2);

    neo.effect = NeoEffect::Chase;
    neo.r = 90; neo.g = 0; neo.b = 0;
    neo.step = 2;
    neo.pixelColor(2, r, g, b); assert(r == 90);
    neo.pixelColor(1, r, g, b); assert(r == 30);
    neo.pixelColor(0, r, g, b); assert(r == 10);
    neo.pixelColor(5, r, g, b); assert(r == 0);
}

void uartRingBuffer() {
    using namespace gpio_lab;
    UartMonitor uart;
    assert(UartMonitor::isValidBaud(115200) && UartMonitor::isValidBaud(9600));
    assert(!UartMonitor::isValidBaud(12345));

    const char* sample = "Hi\x01\r\nNext";
    for (const char* p = sample; *p; ++p) uart.pushChar(*p);
    assert(uart.totalBytes() == 9);
    assert(uart.lineCount() == 2);
    assert(uart.lineAt(0) == "Hi.");
    assert(uart.lineAt(1) == "Next");

    uart.paused = true;
    uart.pushChar('Z');
    assert(uart.lineAt(1) == "Next");
    uart.paused = false;

    uart.clear();
    assert(uart.lineCount() == 0 && uart.totalBytes() == 0);

    // Test line wrapping at kMaxLineLen (36) + buffer wrap across >12 lines.
    for (int i = 0; i < 40; ++i) uart.pushChar('A');
    assert(uart.lineCount() == 2);
    assert(uart.lineAt(0).size() == UartMonitor::kMaxLineLen);
    assert(uart.lineAt(1) == "AAAA");

    uart.clear();
    for (int i = 0; i < 15; ++i) {
        std::string s = "L" + std::to_string(i) + "\n";
        for (char ch : s) uart.pushChar(ch);
    }
    assert(uart.lineCount() == UartMonitor::kMaxLines);
    assert(uart.lineAt(0) == "L3");
    assert(uart.lineAt(11) == "L14");
}

void activeHardwareState() {
    using namespace gpio_lab;
    State st;
    assert(!st.hasActiveHardware());
    st.ext5v = true; assert(st.hasActiveHardware());
    st.ext5v = false; assert(!st.hasActiveHardware());
    st.pins[0].mode = PinMode::Output; st.pins[0].outputLevel = false; assert(!st.hasActiveHardware());
    st.pins[0].outputLevel = true; assert(st.hasActiveHardware());
    st.pins[0].mode = PinMode::Input; assert(!st.hasActiveHardware());
    st.pins[1].mode = PinMode::Pwm; assert(st.hasActiveHardware());
    st.pins[1].mode = PinMode::Servo; assert(st.hasActiveHardware());
    st.pins[1].mode = PinMode::Adc; assert(!st.hasActiveHardware());
    st.neo.effect = NeoEffect::Solid; assert(st.hasActiveHardware());
    st.neo.effect = NeoEffect::Off; assert(!st.hasActiveHardware());
    st.irListening = true; assert(st.hasActiveHardware());
    st.irListening = false; assert(!st.hasActiveHardware());
    st.uart.active = true; assert(st.hasActiveHardware());
}

int main() {
    assert(gpio_lab::validTone(440, 500));
    assert(gpio_lab::validTone(100, 20));
    assert(gpio_lab::validTone(10000, 5000));
    assert(!gpio_lab::validTone(0, 500));
    assert(!gpio_lab::validTone(10001, 500));
    assert(!gpio_lab::validTone(1000, 0));
    assert(!gpio_lab::validTone(1000, 5001));
    pinCatalogAndGuards();
    modesAndDutyMath();
    scopeRingBuffer();
    i2cChipIdentification();
    neoPixelPatterns();
    uartRingBuffer();
    activeHardwareState();
    std::cout << "OK: safe GPIO pin catalog, PWM/servo math, ADC1 scope, I2C lookup, NeoPixel, UART\n";
}
