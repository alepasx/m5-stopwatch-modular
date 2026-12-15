#include "alarm_model.h"
#include <cassert>
#include <iostream>
int main() {
    modular::Alarm alarm{8,30,1,true,-1};
    tm now{};now.tm_wday=1;now.tm_hour=8;now.tm_min=30;
    assert(alarm.due(now,1000));assert(!alarm.due(now,1000));
    now.tm_min=31;assert(!alarm.due(now,1001));
    now.tm_min=30;now.tm_wday=2;assert(!alarm.due(now,2440));
    now.tm_wday=1;assert(alarm.due(now,11080));
    alarm.enabled=false;assert(!alarm.due(now,21160));
    alarm.enabled=true;alarm.days=64;now.tm_wday=0;assert(alarm.due(now,21160));
    alarm.hour=24;assert(!alarm.valid() && !alarm.due(now,22000));
    alarm.hour=8;alarm.days=0;assert(!alarm.valid());
    alarm.days=128;assert(!alarm.valid());
    std::cout<<"OK: weekly alarms, Monday-first masks, duplicate suppression and invalid schedules\n";
}
