#include "core/page.h"
#include "services/device_services.h"
namespace {
class AlarmPage final:public modular::Page {
    size_t selected_=0;
public:
    const char* id() const override { return "alarms"; }
    bool action(modular::Action action,int,int) override {
        auto& service=modular::services();
        if(action==modular::Action::Next && service.alarmCount) selected_=(selected_+1)%service.alarmCount;
        else if(action==modular::Action::Select && selected_<service.alarmCount) {
            auto& alarm=service.alarms[selected_];alarm.enabled=!alarm.enabled;
            if(!service.save()) alarm.enabled=!alarm.enabled;
        }
        return true;
    }
    void draw(modular::Context& c) override {
        auto& service=modular::services();c.title(i18n::italian?"Sveglie":"Alarms");
        if(!service.alarmCount) { c.line(i18n::italian?"Aggiungi sveglie dall'app":"Add alarms in the app",233);return; }
        selected_%=service.alarmCount;
        const auto& alarm=service.alarms[selected_];char time[8];snprintf(time,sizeof(time),"%02u:%02u",alarm.hour,alarm.minute);
        ui::label(c.canvas,time,233,215,ui::Font::Clock,ui::accent);
        c.line(alarm.enabled?"ON":"OFF",300);c.line(String(selected_+1)+" / "+String(service.alarmCount),350,ui::muted);
        c.line("B ON/OFF    A NEXT",397,ui::muted);
    }
} page;
modular::Registration registration(page);
}
