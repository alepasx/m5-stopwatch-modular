"""Exercise production RGB validation/ownership with GPIO/LEDC spies."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/services/bench_service.cpp').read_text()
helpers=s[s.index('bool pinField'):s.index('bool i2cWrite')]
stop=s[s.index('void GpioService::stopRgb'):s.index('void GpioService::stopIr')]
release=s[s.index('void GpioService::benchReleasePin'):s.index('void GpioService::benchStatus')]
command=s[s.index('bool GpioService::benchCommand'):s.index('    } else if(action=="meter")')]+'    } else return false;\n    statusJson(out);return true;\n}\n'
command=command.replace('uint8_t pin=0;', '[[maybe_unused]] uint8_t pin=0;')
harness=r'''
#include "gpio_model.h"
#include "bench_model.h"
#include <ArduinoJson.h>
#include <string>
#include <cassert>
using String=std::string;
std::array<uint16_t,50> duties{};
void ledcWrite(uint8_t pin,uint16_t duty){duties.at(pin)=duty;}
struct GpioService {
 bool rgbActive_=false,rgbAnode_=false;
 int irPin_=-1,failPin=-1;
 std::array<int,3> rgbPins_{{-1,-1,-1}};
 std::array<uint8_t,3> rgbValues_{};
 gpio_lab::State state_{};
 void stopRgb();void benchReleasePin(uint8_t);
 void stopIr(){irPin_=-1;}
 bool setPinMode(uint8_t pin,gpio_lab::PinMode mode,String&){
  benchReleasePin(pin);state_.pins.at(gpio_lab::pinIndex(pin)).mode=mode;return true;
 }
 bool setPwm(uint8_t pin,uint32_t,uint8_t,String& e){
  if(pin==failPin){e="no channel";return false;}
  return setPinMode(pin,gpio_lab::PinMode::Pwm,e);
 }
 bool benchCommand(JsonObjectConst,JsonObject,String&);
 void statusJson(JsonObject out){out["active"]=rgbActive_;}
};
'''+helpers+stop+release+command+r'''
int main(){
 GpioService service;JsonDocument in,out;String error;
 assert(!deserializeJson(in,R"({"action":"rgb","r_pin":3,"g_pin":4,"b_pin":5,"common_anode":true,"r":255,"g":128,"b":0})"));
 assert(service.benchCommand(in.as<JsonObjectConst>(),out.to<JsonObject>(),error));
 assert(service.rgbActive_&&duties[3]==0&&duties[4]==bench::rgbDuty(128,true)&&duties[5]==4095);
 in["r_pin"]=4;assert(!service.benchCommand(in.as<JsonObjectConst>(),out.to<JsonObject>(),error));
 assert(service.rgbActive_); // Invalid request does not destroy the live group.
 in["r_pin"]=19;assert(!service.benchCommand(in.as<JsonObjectConst>(),out.to<JsonObject>(),error));
 in["r_pin"]=3;in["r"]=-1;assert(!service.benchCommand(in.as<JsonObjectConst>(),out.to<JsonObject>(),error));
 service.setPinMode(4,gpio_lab::PinMode::Input,error);
 assert(!service.rgbActive_);
 for(int pin:{3,4,5}) assert(service.state_.pins[gpio_lab::pinIndex(pin)].mode==gpio_lab::PinMode::Input);
 in["r"]=255;service.failPin=4;
 assert(!service.benchCommand(in.as<JsonObjectConst>(),out.to<JsonObject>(),error));
 assert(!service.rgbActive_ && service.state_.pins[gpio_lab::pinIndex(3)].mode==gpio_lab::PinMode::Input);
 service.failPin=-1;service.irPin_=3;
 assert(service.benchCommand(in.as<JsonObjectConst>(),out.to<JsonObject>(),error));assert(service.irPin_==-1);
 service.stopRgb();assert(!service.rgbActive_);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(harness)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(root/'include'),'-I'+str(root/'.pio/libdeps/stopwatch/ArduinoJson/src'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('OK: RGB anode inversion, strict validation, pin conflict cleanup and failed attach rollback')
