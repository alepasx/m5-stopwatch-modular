#include "clock_profile.h"
#include <cassert>
#include <limits>
int main(){
 ClockProfile p;p.sample(100,240);p.sample(200,240);p.sample(500,80);p.sample(550,160);
 assert(p.boost240Ms==100&&p.idle80Ms==300&&p.otherMs==50);
 ClockProfile wrap;uint32_t t=std::numeric_limits<uint32_t>::max()-10;
 wrap.sample(t,80);wrap.sample(t+20,80);assert(wrap.idle80Ms==20);
}
