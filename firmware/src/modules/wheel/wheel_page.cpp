#include "module_catalog.h"
#if STOPWATCH_WITH_WHEEL
#include "core/page.h"
#include <esp_random.h>
namespace {
class WheelPage final:public modular::Page {
    int choices_=6,result_=1;uint32_t until_=0,last_=0;
public:
    const char* id() const override { return "wheel"; }
    bool action(modular::Action action,int,int) override {
        if(action==modular::Action::Next) choices_=choices_==12?2:choices_+1;
        else if(action==modular::Action::Select || action==modular::Action::Tap) until_=millis()+1500;
        return true;
    }
    bool update(uint32_t now,bool) override {
        if(!until_ || now-last_<70) return false;last_=now;
        result_=1+esp_random()%choices_;if(int32_t(now-until_)>=0) until_=0;return true;
    }
    void draw(modular::Context& c) override {
        c.title(i18n::italian?"Ruota casuale":"Lucky wheel");
        for(int i=0;i<choices_;++i) {
            const float a=6.2831853f*i/choices_;const int x=233+int(sinf(a)*125),y=230-int(cosf(a)*125);
            c.canvas.fillSmoothCircle(x,y,20,i+1==result_?ui::accent:ui::surface);
            ui::label(c.canvas,String(i+1),x,y,ui::Font::Small,i+1==result_?ui::ink:ui::white);
        }
        ui::label(c.canvas,String(result_),233,230,ui::Font::Clock,ui::accent);
        c.line(String(choices_)+" choices / B spin",391,ui::muted);
    }
} page;
modular::Registration registration(page);
}

#endif
