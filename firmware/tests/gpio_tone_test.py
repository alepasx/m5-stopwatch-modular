"""Exercise production tone scheduling/expiry with hardware spies."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/services/gpio_service.cpp').read_text()
play=s[s.index('bool GpioService::playTone'):s.index('bool GpioService::setOutputLevel')]
tick=s[s.index('bool GpioService::tick'):s.index('    if ((state_.neo.effect',s.index('bool GpioService::tick'))]+'    return changed;\n}\n'
harness=r'''
#include "gpio_model.h"
#include <cassert>
#include <string>
#include <limits>
using String=std::string;
uint32_t clockNow=100;
uint32_t millis(){return clockNow;}
constexpr int LOW=0;
void digitalWrite(int,int){}
struct GpioService {
 gpio_lab::State state_{};
 bool setPwm(uint8_t pin,uint32_t,uint8_t,String&) {
  int i=gpio_lab::pinIndex(pin); if(i<0)return false;
  state_.pins[i].mode=gpio_lab::PinMode::Pwm;state_.pins[i].pulseUntil=0;return true;
 }
 bool setPinMode(uint8_t pin,gpio_lab::PinMode mode,String&) {
  state_.pins[gpio_lab::pinIndex(pin)].mode=mode;return true;
 }
 bool playTone(uint8_t,uint32_t,uint32_t,String&);
 bool tick(uint32_t);
};
'''+play+tick+r'''
int main(){
 GpioService service;String error;
 auto& pin=service.state_.pins[gpio_lab::pinIndex(10)];
 assert(!service.playTone(19,1000,500,error));
 assert(!service.playTone(10,10001,500,error));
 assert(service.playTone(10,1000,500,error));
 assert(!service.tick(599) && pin.mode==gpio_lab::PinMode::Pwm);
 assert(service.tick(600) && pin.mode==gpio_lab::PinMode::Input && !pin.pulseUntil);
 assert(!service.tick(601));
 clockNow=std::numeric_limits<uint32_t>::max()-100;
 assert(service.playTone(10,440,500,error));
 assert(!service.tick(clockNow+499));
 assert(service.tick(clockNow+500) && pin.mode==gpio_lab::PinMode::Input);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(harness)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(root/'include'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('OK: blocked pins, tone bounds, automatic PWM release and timer wraparound')
