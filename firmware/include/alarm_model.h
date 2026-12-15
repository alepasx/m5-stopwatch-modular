#pragma once
#include <cstdint>
#include <ctime>
namespace modular {
struct Alarm {
    uint8_t hour=8,minute=0,days=127;
    bool enabled=false;
    int64_t lastMinute=-1;
    bool valid() const { return hour<24 && minute<60 && days>0 && days<=127; }
    bool due(const tm& local,int64_t epochMinute) {
        if(!valid() || !enabled || local.tm_wday<0 || local.tm_wday>6 || local.tm_hour!=hour || local.tm_min!=minute || !(days & (1<<((local.tm_wday+6)%7))) || lastMinute==epochMinute) return false;
        lastMinute=epochMinute;return true;
    }
};
}
