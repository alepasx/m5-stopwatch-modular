#pragma once
#include <ArduinoJson.h>
#include "clock_model.h"
#include "focus_model.h"
#include "settings.h"
#include "alarm_model.h"
namespace modular {
struct BadgeProfile {
    String name="Demo Maker", line1="Open source enthusiast", line2="Scan to explore my work", url="https://example.com";
    String imageDigest;
    uint8_t qrSeconds=20;
    bool card=true;
    void json(JsonObject out) const;
    bool update(JsonObjectConst value,String& error);
};
struct Services {
    clockwork::Timer timer;
    clockwork::Stopwatch stopwatch;
    clockwork::Focus focus;
    BadgeProfile profile;
    std::array<Alarm,16> alarms{};
    size_t alarmCount=0;
    String startup="launcher";
    void begin();
    bool save();
    bool due(time_t epoch);
    bool command(const String& op,JsonObjectConst input,JsonObject out,String& error);
    void times(JsonObject out) const;
    void alarmsJson(JsonArray out) const;
};
Services& services();
// Called from the main loop, including authenticated BLE requests.
bool extension(const String& op,JsonObjectConst input,JsonObject out,String& error);
void notifyChanged();
}
