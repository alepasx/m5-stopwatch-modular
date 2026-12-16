#include "module_catalog.h"
#if STOPWATCH_WITH_GPIO
#include "core/page.h"
#include "services/gpio_service.h"
#include <algorithm>
#include <array>
#include <cstdio>

namespace {

constexpr uint32_t kAmber = 0xffd166;
constexpr uint32_t kRed = 0xff6b7a;
constexpr uint32_t kCyan = 0x64d2ff;

struct RgbPreset {
    uint8_t r, g, b;
};

constexpr std::array<RgbPreset, 6> kNeoColors = {{
    {255, 40, 40},
    {40, 255, 80},
    {60, 120, 255},
    {0, 255, 180},
    {255, 180, 20},
    {255, 255, 255},
}};

constexpr std::array<uint32_t, 5> kPwmFreqs = {{100, 500, 1000, 5000, 20000}};
constexpr std::array<uint8_t, 7> kNeoCounts = {{1, 4, 8, 12, 16, 30, 60}};
constexpr std::array<uint8_t, 7> kNeoBrightness = {{16, 32, 48, 80, 128, 192, 255}};

bool inRect(const ui::Rect& r, int x, int y) { return r.contains(x, y); }

void drawPillButton(M5Canvas& c, const ui::Rect& r, const String& text, uint32_t fill, uint32_t fg) {
    c.fillSmoothRoundRect(r.x, r.y, r.width, r.height, r.height / 2, fill);
    ui::label(c, text, r.x + r.width / 2, r.y + r.height / 2, ui::Font::Small, fg, fill, std::max(8, r.width - 10));
}

void drawLeftText(M5Canvas& c, const String& value, int x, int y, uint32_t fg, uint32_t bg, int maxW) {
    ui::textWidth(c, "", ui::Font::Small); // Ensure Small font is active on canvas.
    c.setTextColor(fg, bg);
    c.setTextDatum(lgfx::textdatum_t::middle_left);
    String fitted = value;
    while (fitted.length() && c.textWidth(fitted) > maxW) {
        fitted.remove(fitted.length() - 1);
    }
    c.drawString(fitted, x, y);
    c.setTextDatum(lgfx::textdatum_t::middle_center);
}

class GpioPage final : public modular::Page {
public:
    const char* id() const override { return "gpio"; }

    void enter() override {
        gpio_hw::service().sampleAllInputs();
        lastSample_ = millis();
        lastDrawBytes_ = gpio_hw::service().state().uart.totalBytes();
        errorMsg_ = "";
    }

    void leave() override {
        gpio_hw::service().onPageLeave();
    }

    bool update(uint32_t now, bool) override {
        auto& svc = gpio_hw::service();
        if (!errorMsg_.isEmpty() && int32_t(now - errorUntil_) >= 0) {
            errorMsg_ = "";
            return true;
        }
        if (tab_ == 1 && !svc.state().scope.paused && uint32_t(now - lastSample_) >= 50) {
            lastSample_ = now;
            svc.sampleScope();
            return true;
        }
        if (tab_ == 0 && uint32_t(now - lastSample_) >= 150) {
            lastSample_ = now;
            svc.sampleAllInputs();
            return true;
        }
        if (tab_ == 4 && uint32_t(now - lastSample_) >= 100) {
            lastSample_ = now;
            const uint32_t bytes = svc.state().uart.totalBytes();
            if (bytes != lastDrawBytes_) {
                lastDrawBytes_ = bytes;
                return true;
            }
        }
        return false;
    }

    void draw(modular::Context& ctx) override {
        auto& c = ctx.canvas;
        const auto& st = gpio_hw::service().state();

        // Header + quick safety indicators
        ui::label(c, "GPIO", 233, 64, ui::Font::Label, ui::white, ui::black, 120);
        drawPillButton(c, rTop5v_, "5V", st.ext5v ? ui::accent : ui::surface, st.ext5v ? ui::ink : ui::muted);
        drawPillButton(c, rTopBg_, "BG", st.keepActive ? kAmber : ui::surface, st.keepActive ? ui::ink : ui::muted);

        // 5-Tab Bar
        const char* tabNames[6] = {"IO", "ADC", "I2C", "LED", "UART", "TEST"};
        for (int i = 0; i < 6; ++i) {
            const ui::Rect r = tabRect(i);
            const bool active = tab_ == i;
            drawPillButton(c, r, tabNames[i], active ? ui::accent : ui::surface, active ? ui::ink : ui::white);
        }

        switch (tab_) {
        case 0:
            drawIoTab(c, st);
            drawPillButton(c, {100,344,166,28}, "TONE 500ms", ui::surface, kCyan);
            drawPillButton(c, {276,344,90,28}, "STOP", ui::surface, kRed);
            break;
        case 1: drawAdcTab(c, st); break;
        case 2: drawI2cTab(c, st); break;
        case 3: drawLedTab(c, st); break;
        case 4: drawUartTab(c, st); break;
        case 5: drawBench(c); break;
        }

        if (!errorMsg_.isEmpty()) {
            drawPillButton(c, {86, 344, 294, 28}, errorMsg_, kRed, ui::ink);
        }

        // Bottom Safety Controls (above HOLD A: BACK at y=440)
        drawPillButton(c, rBot5v_, st.ext5v ? "5V ON" : "5V OFF", st.ext5v ? ui::accent : ui::surface, st.ext5v ? ui::ink : ui::white);
        drawPillButton(c, rBotBg_, st.keepActive ? "BG ON" : "SAFE", st.keepActive ? kAmber : ui::surface, st.keepActive ? ui::ink : ui::white);
        drawPillButton(c, rBotOff_, i18n::italian ? "SPEGNI" : "RESET", ui::surface, kRed);
    }

    bool action(modular::Action act, int x, int y) override {
        auto& svc = gpio_hw::service();
        if (act == modular::Action::Next || act == modular::Action::Previous) {
            const int dir = act == modular::Action::Next ? 1 : -1;
            handleDirectional(dir);
            return true;
        }
        if (act == modular::Action::Select) {
            handleButtonSelect();
            return true;
        }
        if (act != modular::Action::Tap) return false;

        if (tab_ == 0 && inRect({100,344,166,28}, x, y)) {
            const auto& p = svc.state().pins[selectedPin_];
            String error;
            const uint32_t hz = p.pwmFreq >= 100 && p.pwmFreq <= 10000 ? p.pwmFreq : 1000;
            svc.playTone(gpio_lab::kPins[selectedPin_].gpio, hz, 500, error);
            setError(error);
            return true;
        }
        if (tab_ == 0 && inRect({276,344,90,28}, x, y)) {
            String error;
            svc.setPinMode(gpio_lab::kPins[selectedPin_].gpio, gpio_lab::PinMode::Input, error);
            setError(error);
            return true;
        }
        // Global top badges & bottom safety bar
        if (inRect(rTop5v_, x, y) || inRect(rBot5v_, x, y)) {
            svc.setExt5v(!svc.state().ext5v);
            return true;
        }
        if (inRect(rTopBg_, x, y) || inRect(rBotBg_, x, y)) {
            svc.setKeepActive(!svc.state().keepActive);
            return true;
        }
        if (inRect(rBotOff_, x, y)) {
            svc.safeOffAll();
            setError("");
            return true;
        }
        for (int i = 0; i < 6; ++i) {
            if (inRect(tabRect(i), x, y)) {
                tab_ = i;
                svc.sampleAllInputs();
                return true;
            }
        }

        switch (tab_) {
        case 0: return tapIoTab(x, y);
        case 1: return tapAdcTab(x, y);
        case 2: return tapI2cTab(x, y);
        case 3: return tapLedTab(x, y);
        case 4: return tapUartTab(x, y);
        case 5:
            if(inRect({90,132,286,38},x,y)) benchMode_=(benchMode_+1)%5;
            else if(inRect({74,178,54,38},x,y)) selectedPin_=(selectedPin_+gpio_lab::kPins.size()-1)%gpio_lab::kPins.size();
            else if(inRect({338,178,54,38},x,y)) selectedPin_=(selectedPin_+1)%gpio_lab::kPins.size();
            else if(inRect({90,230,138,40},x,y)) {
                if(benchMode_==0) benchAnode_=!benchAnode_;
                else if(benchMode_==1||benchMode_==2) benchRef_=(benchRef_+1)%3;
                else if(benchMode_==3) benchSensor_=(benchSensor_+1)%7;
                else benchIr(true);
            } else if(inRect({240,230,136,40},x,y)) {
                if(benchMode_==0) benchColor_=(benchColor_+1)%6;
                else if(benchMode_==4) benchIr(false);
            } else if(inRect({105,286,256,46},x,y)) runBench();
            return true;
        }
        return false;
    }

private:
    static constexpr ui::Rect rTop5v_{114, 51, 52, 26};
    static constexpr ui::Rect rTopBg_{300, 51, 52, 26};
    static constexpr ui::Rect rBot5v_{98, 378, 86, 30};
    static constexpr ui::Rect rBotBg_{190, 378, 86, 30};
    static constexpr ui::Rect rBotOff_{282, 378, 86, 30};

    static ui::Rect tabRect(int i) { return {76 + i * 53, 92, 50, 30}; }

    int benchMode_=0,benchRef_=0,benchSensor_=0,benchColor_=0;
    bool benchAnode_=false;
    const char* benchSensors_[7]={"sht3x","aht20","bh1750","dht11","dht22","analog","digital"};
    void benchSend(JsonObject request) {
        JsonDocument response;String error;
        gpio_hw::service().benchCommand(request,response.to<JsonObject>(),error);setError(error);
    }
    void benchIr(bool listen) {
        JsonDocument request;request["action"]=listen?"ir_listen":"ir_stop";
        request["pin"]=gpio_lab::kPins[selectedPin_].gpio;benchSend(request.as<JsonObject>());
    }
    void runBench() {
        JsonDocument request;
        request["pin"]=gpio_lab::kPins[selectedPin_].gpio;
        if(benchMode_==0) {
            request["action"]="rgb";request["common_anode"]=benchAnode_;
            const char* names[]={"r_pin","g_pin","b_pin"};const char* values[]={"r","g","b"};
            const uint8_t colors[6][3]={{255,0,0},{0,255,0},{0,0,255},{255,255,255},{128,0,128},{0,0,0}};
            for(int i=0;i<3;++i) {request[names[i]]=gpio_lab::kPins[(selectedPin_+i)%gpio_lab::kPins.size()].gpio;request[values[i]]=colors[benchColor_][i];}
        } else if(benchMode_==1||benchMode_==2) {
            request["action"]="meter";request["mode"]=benchMode_==1?"resistance":"diode";
            request["reference_ohms"]=benchRef_==0?1000:benchRef_==1?10000:100000;request["supply_mv"]=3300;
        } else if(benchMode_==3) {
            request["action"]="sensor";request["sensor"]=benchSensors_[benchSensor_];
            request["address"]=benchSensor_==0?0x44:benchSensor_==1?0x38:0x23;
        } else {
            JsonDocument status;gpio_hw::service().benchStatus(status.to<JsonObject>());
            if(status["ir"]["overflow"].as<bool>()) {setError("IR capture overflow");return;}
            request["action"]="ir_raw";request["raw_us"].set(status["ir"]["raw_us"]);request["khz"]=38;
            request["pin"]=gpio_lab::kPins[(selectedPin_+1)%gpio_lab::kPins.size()].gpio;
        }
        benchSend(request.as<JsonObject>());
    }
    void drawBench(M5Canvas& c) {
        const char* names[]={"RGB 4-pin","Resistance","Diode","Sensor","Infrared"};
        drawPillButton(c,{90,132,286,38},names[benchMode_],ui::surface,kCyan);
        drawPillButton(c,{74,178,54,38},"<",ui::surface,ui::white);
        drawPillButton(c,{338,178,54,38},">",ui::surface,ui::white);
        String pin="G"+String(gpio_lab::kPins[selectedPin_].gpio);
        if(benchMode_==0) pin="RGB "+pin+"/"+String(gpio_lab::kPins[(selectedPin_+1)%gpio_lab::kPins.size()].gpio)+"/"+String(gpio_lab::kPins[(selectedPin_+2)%gpio_lab::kPins.size()].gpio);
        if(benchMode_==4) pin="RX "+pin+" TX "+String(gpio_lab::kPins[(selectedPin_+1)%gpio_lab::kPins.size()].gpio);
        ui::label(c,pin,233,196,ui::Font::Body,ui::white,ui::black,205);
        const String option=benchMode_==0?(benchAnode_?"Anode +3.3V":"Cathode GND"):benchMode_==3?benchSensors_[benchSensor_]:benchMode_==4?"LISTEN":benchRef_==0?"Rref 1k":benchRef_==1?"Rref 10k":"Rref 100k";
        drawPillButton(c,{90,230,138,40},option,ui::surface,ui::white);
        const char* colors[]={"RED","GREEN","BLUE","WHITE","PURPLE","OFF"};
        drawPillButton(c,{240,230,136,40},benchMode_==0?colors[benchColor_]:benchMode_==4?"STOP RX":"3.3V circuit",ui::surface,ui::white);
        drawPillButton(c,{105,286,256,46},benchMode_==0?"APPLY RGB":benchMode_==4?"REPLAY RAW 38kHz":"READ ONCE",ui::accent,ui::ink);
        JsonDocument status;gpio_hw::service().benchStatus(status.to<JsonObject>());
        String line;
        auto result=status["result"];
        if(benchMode_==4) line=status["ir"]["hex"].as<String>();
        else if(!result["temperature_c"].isNull()) line=String(result["temperature_c"].as<float>(),1)+" C  "+String(result["humidity_percent"].as<float>(),1)+" %";
        else if(!result["lux"].isNull()) line=String(result["lux"].as<float>(),1)+" lux";
        else if(!result["ohms"].isNull()) line=String(result["ohms"].as<float>(),1)+" ohm";
        else if(!result["mv"].isNull()) line=String(result["mv"].as<float>(),0)+" mV "+result["status"].as<String>();
        else if(!result["level"].isNull()) line=result["level"].as<bool>()?"HIGH":"LOW";
        ui::label(c,line,233,353,ui::Font::Small,ui::muted,ui::black,290);
    }
    int tab_ = 0;
    size_t selectedPin_ = 0;
    size_t i2cPage_ = 0;
    uint32_t lastSample_ = 0;
    uint32_t lastDrawBytes_ = 0;
    String errorMsg_;
    uint32_t errorUntil_ = 0;

    void setError(const String& err) {
        errorMsg_ = err;
        errorUntil_ = err.isEmpty() ? 0 : millis() + 2500;
    }

    void cyclePinMode(int dir) {
        auto& svc = gpio_hw::service();
        const auto& meta = gpio_lab::kPins[selectedPin_];
        const auto cur = svc.state().pins[selectedPin_].mode;
        constexpr gpio_lab::PinMode order[7] = {
            gpio_lab::PinMode::Input, gpio_lab::PinMode::InputPullUp, gpio_lab::PinMode::InputPullDown,
            gpio_lab::PinMode::Output, gpio_lab::PinMode::Pwm, gpio_lab::PinMode::Servo, gpio_lab::PinMode::Adc};
        int pos = 0;
        for (int i = 0; i < 7; ++i) if (order[i] == cur) { pos = i; break; }
        for (int step = 0; step < 7; ++step) {
            pos = (pos + 7 + dir) % 7;
            if (order[pos] == gpio_lab::PinMode::Adc && !meta.adc1) continue;
            String err;
            if (!svc.setPinMode(meta.gpio, order[pos], err)) setError(err);
            else setError("");
            break;
        }
    }

    void drawIoTab(M5Canvas& c, const gpio_lab::State& st) {
        const auto& meta = gpio_lab::kPins[selectedPin_];
        const auto& pin = st.pins[selectedPin_];

        drawPillButton(c, {74, 136, 46, 34}, "<", ui::surface, ui::white);
        ui::label(c, String(meta.name) + " · " + meta.location, 233, 153, ui::Font::Body, ui::white, ui::black, 210);
        drawPillButton(c, {346, 136, 46, 34}, ">", ui::surface, ui::white);

        String modeText = String(i18n::italian ? "Modo: " : "Mode: ") + gpio_lab::modeLabel(pin.mode);
        drawPillButton(c, {108, 178, 250, 34}, modeText, ui::surface, kCyan);

        if (pin.mode == gpio_lab::PinMode::Input ||
            pin.mode == gpio_lab::PinMode::InputPullUp ||
            pin.mode == gpio_lab::PinMode::InputPullDown) {
            const bool hi = pin.inputLevel;
            drawPillButton(c, {123, 234, 220, 52}, hi ? "HIGH (1)" : "LOW (0)", hi ? ui::accent : ui::surface, hi ? ui::ink : ui::white);
            ui::label(c, i18n::italian ? "Logica esterna max 3.3 V" : "External 3.3V logic max", 233, 316, ui::Font::Small, ui::muted, ui::black, 300);
        } else if (pin.mode == gpio_lab::PinMode::Output) {
            const bool hi = pin.outputLevel;
            drawPillButton(c, {78, 240, 148, 48}, hi ? "HIGH (1)" : "LOW (0)", hi ? ui::accent : ui::surface, hi ? ui::ink : ui::white);
            drawPillButton(c, {240, 240, 148, 48}, pin.pulseUntil ? "PULSING" : "PULSE 200ms", pin.pulseUntil ? kAmber : ui::surface, pin.pulseUntil ? ui::ink : ui::white);
            ui::label(c, i18n::italian ? "B commuta · Max 3.3 V" : "B toggles · Max 3.3V", 233, 316, ui::Font::Small, ui::muted, ui::black, 300);
        } else if (pin.mode == gpio_lab::PinMode::Pwm) {
            char info[32];
            std::snprintf(info, sizeof(info), "%lu Hz · %u%%", (unsigned long)pin.pwmFreq, unsigned(pin.pwmDuty));
            ui::label(c, info, 233, 236, ui::Font::Label, ui::accent, ui::black, 310);
            drawPillButton(c, {76, 266, 82, 42}, "-10%", ui::surface, ui::white);
            drawPillButton(c, {166, 266, 82, 42}, "+10%", ui::surface, ui::white);
            drawPillButton(c, {256, 266, 134, 42}, "FREQ", ui::surface, kCyan);
            ui::label(c, i18n::italian ? "Tieni max 20 mA / pin" : "Keep load <= 20 mA / pin", 233, 330, ui::Font::Small, ui::muted, ui::black, 300);
        } else if (pin.mode == gpio_lab::PinMode::Servo) {
            char info[32];
            std::snprintf(info, sizeof(info), "%u° · 50 Hz", unsigned(pin.servoAngle));
            ui::label(c, info, 233, 236, ui::Font::Label, ui::accent, ui::black, 300);
            drawPillButton(c, {74, 266, 70, 42}, "0°", ui::surface, ui::white);
            drawPillButton(c, {152, 266, 76, 42}, "-15°", ui::surface, ui::white);
            drawPillButton(c, {236, 266, 76, 42}, "+15°", ui::surface, ui::white);
            drawPillButton(c, {320, 266, 70, 42}, "180°", ui::surface, ui::white);
            ui::label(c, i18n::italian ? "Alimenta servo su *5V o ext" : "Power servo via *5V or ext", 233, 330, ui::Font::Small, ui::muted, ui::black, 300);
        } else {
            char info[32];
            std::snprintf(info, sizeof(info), "%.2f V  (%u mV)", pin.adcMv / 1000.0f, unsigned(pin.adcMv));
            ui::label(c, info, 233, 240, ui::Font::Label, ui::accent, ui::black, 320);
            c.fillRoundRect(84, 278, 298, 22, 11, ui::surface);
            const int fillW = int((uint32_t(pin.adcMv) * 298u) / 3300u);
            if (fillW > 2) c.fillRoundRect(84, 278, fillW, 22, 11, ui::accent);
            ui::label(c, "ADC1 · 0 - 3.30 V", 233, 328, ui::Font::Small, ui::muted, ui::black, 300);
        }
    }

    void drawAdcTab(M5Canvas& c, const gpio_lab::State& st) {
        const auto& scope = st.scope;
        const auto& meta = gpio_lab::kPins[scope.pinIdx];
        drawPillButton(c, {74, 136, 42, 34}, "<", ui::surface, ui::white);
        ui::label(c, String(meta.name) + " ADC1", 198, 153, ui::Font::Body, ui::white, ui::black, 148);
        drawPillButton(c, {278, 136, 42, 34}, ">", ui::surface, ui::white);
        drawPillButton(c, {326, 136, 70, 34}, scope.paused ? "RUN" : "PAUSE", scope.paused ? kAmber : ui::surface, scope.paused ? ui::ink : ui::white);

        char stats[48];
        std::snprintf(stats, sizeof(stats), "%.2fV   min %.2f   max %.2f",
                      scope.latestMv() / 1000.0f, scope.minMv() / 1000.0f, scope.maxMv() / 1000.0f);
        ui::label(c, stats, 233, 186, ui::Font::Small, scope.paused ? kAmber : ui::accent, ui::black, 330);

        constexpr int gx = 70, gy = 204, gw = 326, gh = 160;
        c.fillRoundRect(gx, gy, gw, gh, 12, ui::surface);
        c.drawRoundRect(gx, gy, gw, gh, 12, ui::line);
        c.drawFastHLine(gx + 6, gy + gh / 2, gw - 12, ui::line);
        drawLeftText(c, "3.3V", gx + 8, gy + 14, ui::muted, ui::surface, 60);
        drawLeftText(c, "0V", gx + 8, gy + gh - 14, ui::muted, ui::surface, 60);

        const size_t n = scope.count();
        if (n >= 2) {
            const uint32_t traceColor = scope.paused ? kAmber : ui::accent;
            for (size_t i = 1; i < n; ++i) {
                const int x0 = gx + 10 + int(((i - 1) * (gw - 20)) / (gpio_lab::kScopeSamples - 1));
                const int x1 = gx + 10 + int((i * (gw - 20)) / (gpio_lab::kScopeSamples - 1));
                const int y0 = gy + gh - 10 - int((uint32_t(scope.at(i - 1)) * (gh - 20)) / 3300u);
                const int y1 = gy + gh - 10 - int((uint32_t(scope.at(i)) * (gh - 20)) / 3300u);
                c.drawWideLine(x0, y0, x1, y1, 2.0f, traceColor);
            }
        }
    }

    void drawI2cTab(M5Canvas& c, const gpio_lab::State& st) {
        drawLeftText(c, "Grove G10/G11", 78, 153, ui::white, ui::black, 190);
        drawPillButton(c, {286, 136, 104, 34}, i18n::italian ? "SCANSIONA" : "SCAN", ui::accent, ui::ink);

        c.fillRoundRect(68, 184, 330, 178, 12, ui::surface);
        c.drawRoundRect(68, 184, 330, 178, 12, ui::line);
        if (!st.i2cScanned) {
            ui::label(c, i18n::italian ? "Premi SCANSIONA per rilevare" : "Tap SCAN to detect", 233, 272, ui::Font::Small, ui::muted, ui::surface, 300);
            return;
        }
        if (st.i2cCount == 0) {
            ui::label(c, i18n::italian ? "Nessun device · prova 5V ON" : "No devices · try 5V ON", 233, 272, ui::Font::Small, kAmber, ui::surface, 300);
            return;
        }
        const size_t totalPages = (st.i2cCount + 3) / 4;
        const size_t page = std::min(i2cPage_, totalPages - 1);
        for (size_t row = 0; row < 4; ++row) {
            const size_t idx = page * 4 + row;
            if (idx >= st.i2cCount) break;
            const uint8_t addr = st.i2cAddrs[idx];
            char line[48];
            std::snprintf(line, sizeof(line), "0x%02X  %s", addr, gpio_lab::identifyI2c(addr));
            drawLeftText(c, line, 84, 210 + int(row) * 38, ui::white, ui::surface, 298);
        }
        if (totalPages > 1) {
            char pager[16];
            std::snprintf(pager, sizeof(pager), "%u / %u", unsigned(page + 1), unsigned(totalPages));
            ui::label(c, pager, 358, 346, ui::Font::Small, ui::muted, ui::surface, 64);
        }
    }

    void drawLedTab(M5Canvas& c, const gpio_lab::State& st) {
        const auto& neo = st.neo;
        drawPillButton(c, {76, 136, 150, 34}, String("Pin: G") + String(int(neo.pin)), ui::surface, ui::white);
        drawPillButton(c, {240, 136, 150, 34}, String("LEDs: ") + String(int(neo.count)), ui::surface, ui::white);

        String eff = String("Effect: ");
        if (neo.effect == gpio_lab::NeoEffect::Off) eff += "OFF";
        else if (neo.effect == gpio_lab::NeoEffect::Solid) eff += "SOLID";
        else if (neo.effect == gpio_lab::NeoEffect::Rainbow) eff += "RAINBOW";
        else eff += "CHASE";
        drawPillButton(c, {106, 180, 254, 34}, eff, neo.effect == gpio_lab::NeoEffect::Off ? ui::surface : ui::accent, neo.effect == gpio_lab::NeoEffect::Off ? ui::white : ui::ink);

        for (size_t i = 0; i < kNeoColors.size(); ++i) {
            const int cx = 108 + int(i) * 50;
            constexpr int cy = 248;
            const auto& col = kNeoColors[i];
            const uint32_t rgb888 = (uint32_t(col.r) << 16) | (uint32_t(col.g) << 8) | uint32_t(col.b);
            if (neo.r == col.r && neo.g == col.g && neo.b == col.b) {
                c.drawCircle(cx, cy, 20, ui::white);
            }
            c.fillSmoothCircle(cx, cy, 16, rgb888);
        }

        drawPillButton(c, {96, 294, 64, 38}, "-", ui::surface, ui::white);
        char br[24];
        std::snprintf(br, sizeof(br), "Bright %u%%", unsigned((uint32_t(neo.brightness) * 100u + 127u) / 255u));
        ui::label(c, br, 233, 313, ui::Font::Small, ui::white, ui::black, 140);
        drawPillButton(c, {306, 294, 64, 38}, "+", ui::surface, ui::white);
        ui::label(c, i18n::italian ? "WS2812B su 5V o 3.3V" : "WS2812B on *5V + data pin", 233, 350, ui::Font::Small, ui::muted, ui::black, 300);
    }

    void drawUartTab(M5Canvas& c, const gpio_lab::State& st) {
        const auto& uart = st.uart;
        drawPillButton(c, {72, 136, 100, 34}, uart.active ? "STOP" : "START", uart.active ? kRed : ui::accent, ui::ink);
        const String midText = uart.active ? (uart.paused ? "RUN" : "PAUSE") : String(uart.baud);
        drawPillButton(c, {180, 136, 128, 34}, midText, uart.paused ? kAmber : ui::surface, uart.paused ? ui::ink : ui::white);
        drawPillButton(c, {316, 136, 78, 34}, "CLR", ui::surface, ui::white);

        c.fillRoundRect(66, 180, 334, 162, 12, ui::surface);
        c.drawRoundRect(66, 180, 334, 162, 12, ui::line);
        const size_t total = uart.lineCount();
        if (total == 0) {
            ui::label(c, uart.active ? (i18n::italian ? "In attesa di dati seriali..." : "Waiting for serial data...") : (i18n::italian ? "Premi START per monitorare" : "Tap START to listen"), 233, 260, ui::Font::Small, ui::muted, ui::surface, 310);
        } else {
            const size_t visible = std::min<size_t>(total, 6);
            const size_t first = total - visible;
            for (size_t row = 0; row < visible; ++row) {
                const auto sv = uart.lineAt(first + row);
                drawLeftText(c, sv.empty() ? "" : sv.data(), 76, 196 + int(row) * 24, ui::white, ui::surface, 314);
            }
        }
        char sub[48];
        std::snprintf(sub, sizeof(sub), "G%u TX / G%u RX · %lu B", unsigned(uart.txPin), unsigned(uart.rxPin), (unsigned long)uart.totalBytes());
        ui::label(c, sub, 233, 358, ui::Font::Small, ui::muted, ui::black, 310);
    }

    void handleDirectional(int dir) {
        if(tab_==5) {selectedPin_=(int(selectedPin_)+int(gpio_lab::kPins.size())+dir)%gpio_lab::kPins.size();return;}
        auto& svc = gpio_hw::service();
        if (tab_ == 0) {
            selectedPin_ = (selectedPin_ + gpio_lab::kPins.size() + size_t(dir >= 0 ? 1 : -1)) % gpio_lab::kPins.size();
            svc.sampleAllInputs();
        } else if (tab_ == 1) {
            svc.mutableState().scope.selectNextPin(dir);
        } else if (tab_ == 2) {
            const size_t totalPages = std::max<size_t>(1, (svc.state().i2cCount + 3) / 4);
            i2cPage_ = (i2cPage_ + totalPages + size_t(dir >= 0 ? 1 : -1)) % totalPages;
        } else if (tab_ == 3) {
            cycleNeoPin(dir);
        } else if (tab_ == 4) {
            if (svc.state().uart.active) svc.mutableState().uart.paused = !svc.state().uart.paused;
            else cycleUartBaud(dir);
        }
    }

    void handleButtonSelect() {
        if(tab_==5) {runBench();return;}
        auto& svc = gpio_hw::service();
        const auto& meta = gpio_lab::kPins[selectedPin_];
        const auto& pin = svc.state().pins[selectedPin_];
        String err;
        if (tab_ == 0) {
            if (pin.mode == gpio_lab::PinMode::Output) {
                if (!svc.setOutputLevel(meta.gpio, !pin.outputLevel, err)) setError(err);
            } else if (pin.mode == gpio_lab::PinMode::Pwm) {
                const uint8_t nextDuty = pin.pwmDuty >= 100 ? 0 : uint8_t(std::min<int>(100, int(pin.pwmDuty) + 25));
                if (!svc.setPwm(meta.gpio, pin.pwmFreq, nextDuty, err)) setError(err);
            } else if (pin.mode == gpio_lab::PinMode::Servo) {
                const uint8_t nextAngle = pin.servoAngle < 45 ? 90 : pin.servoAngle < 135 ? 180 : 0;
                if (!svc.setServo(meta.gpio, nextAngle, err)) setError(err);
            } else {
                svc.sampleAllInputs();
            }
        } else if (tab_ == 1) {
            svc.mutableState().scope.paused = !svc.state().scope.paused;
        } else if (tab_ == 2) {
            i2cPage_ = 0;
            svc.scanI2c();
        } else if (tab_ == 3) {
            cycleNeoEffect();
        } else if (tab_ == 4) {
            const auto& u = svc.state().uart;
            if (u.active) svc.stopUart();
            else if (!svc.startUart(u.txPin, u.rxPin, u.baud, err)) setError(err);
        }
    }

    void cycleNeoPin(int dir) {
        auto& svc = gpio_hw::service();
        auto next = svc.state().neo;
        const int cur = gpio_lab::pinIndex(next.pin);
        const int idx = (std::max(0, cur) + int(gpio_lab::kPins.size()) + (dir >= 0 ? 1 : -1)) % int(gpio_lab::kPins.size());
        next.pin = gpio_lab::kPins[size_t(idx)].gpio;
        String err;
        if (!svc.setNeoPixel(next, err)) setError(err); else setError("");
    }

    void cycleNeoEffect() {
        auto& svc = gpio_hw::service();
        auto next = svc.state().neo;
        constexpr gpio_lab::NeoEffect order[4] = {
            gpio_lab::NeoEffect::Off, gpio_lab::NeoEffect::Solid,
            gpio_lab::NeoEffect::Rainbow, gpio_lab::NeoEffect::Chase};
        int pos = 0;
        for (int i = 0; i < 4; ++i) if (order[i] == next.effect) { pos = i; break; }
        next.effect = order[(pos + 1) % 4];
        String err;
        if (!svc.setNeoPixel(next, err)) setError(err); else setError("");
    }

    void cycleUartBaud(int dir) {
        auto& u = gpio_hw::service().mutableState().uart;
        int pos = 4;
        for (size_t i = 0; i < gpio_lab::UartMonitor::kBaudRates.size(); ++i) {
            if (gpio_lab::UartMonitor::kBaudRates[i] == u.baud) { pos = int(i); break; }
        }
        const int n = int(gpio_lab::UartMonitor::kBaudRates.size());
        u.baud = gpio_lab::UartMonitor::kBaudRates[size_t((pos + n + (dir >= 0 ? 1 : -1)) % n)];
    }

    bool tapIoTab(int x, int y) {
        auto& svc = gpio_hw::service();
        const auto& meta = gpio_lab::kPins[selectedPin_];
        const auto& pin = svc.state().pins[selectedPin_];
        String err;

        if (inRect({74, 136, 46, 34}, x, y)) { handleDirectional(-1); return true; }
        if (inRect({346, 136, 46, 34}, x, y)) { handleDirectional(1); return true; }
        if (inRect({108, 178, 250, 34}, x, y)) { cyclePinMode(1); return true; }

        if (pin.mode == gpio_lab::PinMode::Input ||
            pin.mode == gpio_lab::PinMode::InputPullUp ||
            pin.mode == gpio_lab::PinMode::InputPullDown ||
            pin.mode == gpio_lab::PinMode::Adc) {
            svc.sampleAllInputs();
            return y >= 220 && y <= 340;
        }
        if (pin.mode == gpio_lab::PinMode::Output) {
            if (inRect({78, 240, 148, 48}, x, y)) {
                if (!svc.setOutputLevel(meta.gpio, !pin.outputLevel, err)) setError(err);
                return true;
            }
            if (inRect({240, 240, 148, 48}, x, y)) {
                if (!svc.triggerPulse(meta.gpio, 200, millis(), err)) setError(err);
                return true;
            }
            return false;
        }
        if (pin.mode == gpio_lab::PinMode::Pwm) {
            if (inRect({76, 266, 82, 42}, x, y)) {
                const uint8_t d = uint8_t(std::max(0, int(pin.pwmDuty) - 10));
                if (!svc.setPwm(meta.gpio, pin.pwmFreq, d, err)) setError(err);
                return true;
            }
            if (inRect({166, 266, 82, 42}, x, y)) {
                const uint8_t d = uint8_t(std::min(100, int(pin.pwmDuty) + 10));
                if (!svc.setPwm(meta.gpio, pin.pwmFreq, d, err)) setError(err);
                return true;
            }
            if (inRect({256, 266, 134, 42}, x, y)) {
                int pos = 0;
                for (size_t i = 0; i < kPwmFreqs.size(); ++i) if (kPwmFreqs[i] == pin.pwmFreq) { pos = int(i); break; }
                const uint32_t nextFreq = kPwmFreqs[size_t((pos + 1) % kPwmFreqs.size())];
                if (!svc.setPwm(meta.gpio, nextFreq, pin.pwmDuty, err)) setError(err);
                return true;
            }
            return false;
        }
        if (pin.mode == gpio_lab::PinMode::Servo) {
            int nextAngle = -1;
            if (inRect({74, 266, 70, 42}, x, y)) nextAngle = 0;
            else if (inRect({152, 266, 76, 42}, x, y)) nextAngle = std::max(0, int(pin.servoAngle) - 15);
            else if (inRect({236, 266, 76, 42}, x, y)) nextAngle = std::min(180, int(pin.servoAngle) + 15);
            else if (inRect({320, 266, 70, 42}, x, y)) nextAngle = 180;
            if (nextAngle >= 0) {
                if (!svc.setServo(meta.gpio, uint8_t(nextAngle), err)) setError(err);
                return true;
            }
        }
        return false;
    }

    bool tapAdcTab(int x, int y) {
        auto& scope = gpio_hw::service().mutableState().scope;
        if (inRect({74, 136, 42, 34}, x, y)) { scope.selectNextPin(-1); return true; }
        if (inRect({278, 136, 42, 34}, x, y)) { scope.selectNextPin(1); return true; }
        if (inRect({326, 136, 70, 34}, x, y)) { scope.paused = !scope.paused; return true; }
        return false;
    }

    bool tapI2cTab(int x, int y) {
        auto& svc = gpio_hw::service();
        if (inRect({286, 136, 104, 34}, x, y)) {
            i2cPage_ = 0;
            svc.scanI2c();
            return true;
        }
        if (inRect({68, 184, 330, 178}, x, y) && svc.state().i2cCount > 4) {
            handleDirectional(1);
            return true;
        }
        return false;
    }

    bool tapLedTab(int x, int y) {
        auto& svc = gpio_hw::service();
        auto next = svc.state().neo;
        String err;
        if (inRect({76, 136, 150, 34}, x, y)) { cycleNeoPin(1); return true; }
        if (inRect({240, 136, 150, 34}, x, y)) {
            int pos = 2;
            for (size_t i = 0; i < kNeoCounts.size(); ++i) if (kNeoCounts[i] == next.count) { pos = int(i); break; }
            next.count = kNeoCounts[size_t((pos + 1) % kNeoCounts.size())];
            if (!svc.setNeoPixel(next, err)) setError(err);
            return true;
        }
        if (inRect({106, 180, 254, 34}, x, y)) { cycleNeoEffect(); return true; }
        for (size_t i = 0; i < kNeoColors.size(); ++i) {
            const int cx = 108 + int(i) * 50;
            if ((ui::Circle{cx, 248, 22}).contains(x, y)) {
                next.r = kNeoColors[i].r; next.g = kNeoColors[i].g; next.b = kNeoColors[i].b;
                if (next.effect == gpio_lab::NeoEffect::Off) next.effect = gpio_lab::NeoEffect::Solid;
                if (!svc.setNeoPixel(next, err)) setError(err);
                return true;
            }
        }
        if (inRect({96, 294, 64, 38}, x, y) || inRect({306, 294, 64, 38}, x, y)) {
            const bool up = x >= 233;
            int pos = 2;
            for (size_t i = 0; i < kNeoBrightness.size(); ++i) if (kNeoBrightness[i] >= next.brightness) { pos = int(i); break; }
            pos = std::clamp(pos + (up ? 1 : -1), 0, int(kNeoBrightness.size()) - 1);
            next.brightness = kNeoBrightness[size_t(pos)];
            if (!svc.setNeoPixel(next, err)) setError(err);
            return true;
        }
        return false;
    }

    bool tapUartTab(int x, int y) {
        auto& svc = gpio_hw::service();
        String err;
        if (inRect({72, 136, 100, 34}, x, y)) {
            const auto& u = svc.state().uart;
            if (u.active) svc.stopUart();
            else if (!svc.startUart(u.txPin, u.rxPin, u.baud, err)) setError(err);
            return true;
        }
        if (inRect({180, 136, 128, 34}, x, y)) {
            if (svc.state().uart.active) svc.mutableState().uart.paused = !svc.state().uart.paused;
            else cycleUartBaud(1);
            return true;
        }
        if (inRect({316, 136, 78, 34}, x, y)) {
            svc.mutableState().uart.clear();
            lastDrawBytes_ = 0;
            return true;
        }
        return false;
    }
};

GpioPage page;
modular::Registration registration(page);

} // namespace

#endif
