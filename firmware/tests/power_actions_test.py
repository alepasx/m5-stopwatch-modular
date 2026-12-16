"""Run actual power action/gesture handlers with hardware spies, never real hardware."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/main.cpp').read_text()
handlers=s[s.index('void executePowerChoice('):s.index('void handleTouch(const ui::Gesture&')]
harness=r'''
#define STOPWATCH_WITH_GPIO 1
#include "power_menu.h"
#include <cassert>
uint32_t now=1000;uint32_t millis(){return now;}
power_menu::Model powerMenu;
bool dirty=false,screenOff=false,displayDimmed=false,quietSavePending=false,quietSaveFailed=false,canSaveFlag=true;
struct { bool busyFlag=false;bool busy(){return busyFlag;} void stop(){} } notes;
struct { bool uploadingFlag=false;bool uploading(){return uploadingFlag;} } badgeApp;
bool canSave(){return canSaveFlag;}
struct { bool ok=true;bool save(){return ok;} } settings;
void toast(const char*){}
struct {void suppressTapUntilReleased(){} } controls;
struct {void suppressUntilReleased(){} } touchInput;
namespace sfx {void stop(){} }
struct {
 struct {int brightness=100;void setBrightness(int n){brightness=n;}} Display;
 struct {void end(){} } Mic;
 struct {void stop(){} } Speaker;
 struct {int offCalls=0;void powerOff(){++offCalls;}void setVibration(int){} } Power;
} M5;
struct {int restarts=0;void restart(){++restarts;} } ESP;
void setPowerLed(bool){}
int closed=0;
void closePowerMenu(){powerMenu.reset();++closed;}
void backAction(){closePowerMenu();}
namespace gpio_hw {
 struct Service {int stops=0;void safeOffAll(){++stops;} };
 Service& service(){static Service s;return s;}
}
'''+handlers+r'''
void tap(int x,int y,int ox=-1,int oy=-1){
 ui::Gesture g;g.kind=ui::GestureKind::Tap;g.x=x;g.y=y;g.originX=ox<0?x:ox;g.originY=oy<0?y:oy;
 handlePowerTouch(g);
}
int main(){
 using power_menu::Choice;
 tap(233,250); // Request restart, no action yet.
 assert(powerMenu.pending==Choice::Restart && ESP.restarts==0);
 tap(233,250);assert(ESP.restarts==0); // No immediate double-tap confirmation.
 now+=350;tap(233,250,10,10);assert(ESP.restarts==0); // Drag-in cannot confirm.
 tap(233,376);assert(powerMenu.pending==Choice::None && ESP.restarts==0);
 notes.busyFlag=true;executePowerChoice(Choice::Shutdown);assert(M5.Power.offCalls==0);
 notes.busyFlag=false;badgeApp.uploadingFlag=true;executePowerChoice(Choice::Restart);assert(ESP.restarts==0);
 badgeApp.uploadingFlag=false;quietSavePending=true;settings.ok=false;
 executePowerChoice(Choice::Restart);assert(ESP.restarts==0 && quietSavePending);
 quietSavePending=false;quietSaveFailed=true;executePowerChoice(Choice::Shutdown);assert(M5.Power.offCalls==0);
 settings.ok=true;tap(233,250);now+=350;tap(233,250);
 assert(ESP.restarts==1 && gpio_hw::service().stops==1 && !quietSavePending);
 executePowerChoice(Choice::Shutdown);assert(M5.Power.offCalls==1 && gpio_hw::service().stops==2);
 executePowerChoice(Choice::ScreenOff);assert(screenOff && M5.Display.brightness==0);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(harness)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(root/'include'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('OK: power confirmation, cancel, busy/save guards, GPIO cleanup and manual display sleep')
