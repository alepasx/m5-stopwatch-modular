#pragma once
#include "module_catalog.h"
#if STOPWATCH_WITH_GPIO
#include "gpio_model.h"
#include <ArduinoJson.h>
#include <WString.h>
#include <array>

namespace gpio_hw {

class GpioService {
public:
    void begin();
    bool benchCommand(JsonObjectConst input, JsonObject out, String& error);
    void benchStatus(JsonObject out) const;
    bool benchTick();
    void benchReleasePin(uint8_t pin);
    void stopRgb();
    void stopIr();
    const gpio_lab::State& state() const { return state_; }
    gpio_lab::State& mutableState() { return state_; }

    bool setExt5v(bool on);
    void setKeepActive(bool on);
    bool setPinMode(uint8_t gpio, gpio_lab::PinMode mode, String& error);
    bool setOutputLevel(uint8_t gpio, bool high, String& error);
    bool triggerPulse(uint8_t gpio, uint32_t durationMs, uint32_t now, String& error);
    bool setPwm(uint8_t gpio, uint32_t freq, uint8_t duty, String& error);
    bool playTone(uint8_t gpio, uint32_t hz, uint32_t ms, String& error);
    bool setServo(uint8_t gpio, uint8_t angle, String& error);

    void sampleAllInputs();
    void sampleScope();
    size_t scanI2c();

    bool setNeoPixel(const gpio_lab::NeoPixelConfig& next, String& error);
    void stopNeoPixel();

    bool startUart(uint8_t txPin, uint8_t rxPin, uint32_t baud, String& error);
    void stopUart();
    bool sendUart(const String& text, String& error);

    void safeOffAll();
    void onPageLeave();
    bool tick(uint32_t now);

    void statusJson(JsonObject out) const;
    bool command(const String& op, JsonObjectConst input, JsonObject out, String& error);

private:
    void detachPinPeripherals(uint8_t gpio);
    void transmitNeoPixel();
    bool isPinBusyForScope(size_t idx) const;

    bool rgbActive_=false;
    bool rgbAnode_=false;
    std::array<int,3> rgbPins_{{-1,-1,-1}};
    std::array<uint8_t,3> rgbValues_{};
    int irPin_=-1;
    String irProtocol_,irHex_;
    uint32_t irFrames_=0;
    uint16_t irAddress_=0,irCommand_=0;
    uint16_t irBits_=0;
    bool irOverflow_=false;
    std::array<uint16_t,200> irRaw_{};
    size_t irRawCount_=0;
    JsonDocument benchResult_;
    uint32_t lastSensorRead_=0;
    gpio_lab::State state_{};
    std::array<bool, gpio_lab::kPins.size()> ledcAttached_{};
    int rmtPin_ = -1;
    uint32_t lastNeoTick_ = 0;
};

GpioService& service();

} // namespace gpio_hw

#endif
