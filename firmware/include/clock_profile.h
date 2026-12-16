#pragma once
#include <cstdint>
struct ClockProfile {
    uint64_t idle80Ms=0,boost240Ms=0,otherMs=0;
    uint32_t previous=0;
    bool started=false;
    void sample(uint32_t now,uint32_t mhz) {
        if(started) {
            const uint32_t elapsed=now-previous;
            if(mhz==80) idle80Ms+=elapsed;else if(mhz==240) boost240Ms+=elapsed;else otherMs+=elapsed;
        }
        previous=now;started=true;
    }
};
