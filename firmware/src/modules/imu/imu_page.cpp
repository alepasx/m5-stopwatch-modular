#include "module_catalog.h"
#if STOPWATCH_WITH_IMU
#include "core/page.h"
#include "imu_level.h"
#include <Preferences.h>
namespace {
class ImuPage final:public modular::Page {
    uint32_t last_=0,lastDraw_=0;
    int view_=0;
    imu_level::Model model_;
    bool saveFailed_=false;
    void save() {
        Preferences p;
        if(!p.begin("imu_level",false)) {saveFailed_=true;return;}
        // Store a versioned, fixed-size calibration payload atomically as one blob.
        const auto& c=model_.calibration;
        float values[]={1,c.rollZero,c.pitchZero,c.gyroBias.x,c.gyroBias.y,c.gyroBias.z};
        saveFailed_=p.putBytes("zero",values,sizeof(values))!=sizeof(values);p.end();
    }
    void calibrate(){model_.startCalibration(millis());saveFailed_=false;}
public:
    const char* id() const override { return "imu"; }
    void enter() override {
        model_.resetFilter();model_.calibrating=false;saveFailed_=false;model_.calibration={};
        Preferences p;
        if(p.begin("imu_level",true)) {
            float v[6]{};
            if(p.getBytesLength("zero")==sizeof(v)&&p.getBytes("zero",v,sizeof(v))==sizeof(v)&&v[0]==1) {
                bool valid=true;for(float x:v) valid=valid&&std::isfinite(x);
                valid=valid&&std::fabs(v[1])<=180&&std::fabs(v[2])<=90&&std::fabs(v[3])<=3&&std::fabs(v[4])<=3&&std::fabs(v[5])<=3;
                if(valid) model_.calibration={v[1],v[2],{v[3],v[4],v[5]},true};
            }
            p.end();
        }
    }
    void leave() override {model_.calibrating=false;model_.resetFilter();}
    bool update(uint32_t now,bool) override {
        if(uint32_t(now-last_)<50) return false;last_=now;
        if(!M5.Imu.isEnabled()||!M5.Imu.update()) {
            model_.valid=false;
            if(uint32_t(now-lastDraw_)<500) return false;
            lastDraw_=now;return true;
        }
        const auto data=M5.Imu.getImuData();
        model_.update({data.accel.x,data.accel.y,data.accel.z},{data.gyro.x,data.gyro.y,data.gyro.z},now);
        if(model_.calibrationDone) save();
        if(uint32_t(now-lastDraw_)<100)return false;lastDraw_=now;return true;
    }
    bool action(modular::Action action,int x,int y) override {
        if(action==modular::Action::Next||action==modular::Action::Previous){view_=(view_+(action==modular::Action::Next?1:2))%3;return true;}
        if(view_==0&&(action==modular::Action::Select||(action==modular::Action::Tap&&ui::Rect{113,350,240,46}.contains(x,y)))){calibrate();return true;}
        if(action==modular::Action::Tap&&y>=105&&y<=137){view_=(view_+1)%3;return true;}
        return false;
    }
    void draw(modular::Context& c) override {
        c.title(view_==0?"Level":view_==1?"Acceleration":"Motion info");
        ui::label(c.canvas,"A: VIEW",233,120,ui::Font::Small,ui::muted);
        if(!M5.Imu.isEnabled()||!model_.valid){c.line("IMU unavailable / no fresh sample",230);return;}
        if(view_==0) {
            c.canvas.drawCircle(233,231,69,ui::muted);c.canvas.drawCircle(233,231,12,ui::muted);
            c.canvas.drawLine(154,231,312,231,ui::muted);c.canvas.drawLine(233,152,233,310,ui::muted);
            const int dx=int(std::clamp(model_.rollDegrees,-15.0f,15.0f)*3.2f),dy=int(std::clamp(model_.pitchDegrees,-15.0f,15.0f)*3.2f);
            c.canvas.fillCircle(233+dx,231+dy,9,model_.stationary?ui::accent:ui::focus);
            ui::label(c.canvas,"Roll "+String(model_.rollDegrees,1)+" / Pitch "+String(model_.pitchDegrees,1),233,330,ui::Font::Small,ui::white);
            c.canvas.fillSmoothRoundRect(113,350,240,46,22,ui::surface);
            const String label=model_.calibrating?"HOLD STILL "+String(model_.samples)+"/64":"ZERO ON LEVEL SURFACE";
            ui::label(c.canvas,label,233,373,ui::Font::Small,ui::white,ui::surface,224);
            ui::label(c.canvas,saveFailed_?"Zero not saved":!model_.stationary?"Moving: level is only an estimate":model_.calibrationFailed?"Movement: calibration timed out":model_.calibration.valid?"Relative zero saved":"Absolute tilt / no user zero",233,412,ui::Font::Small,ui::muted,300);
        } else if(view_==1) {
            c.line("ACCEL (includes gravity) m/s2",160,ui::accent);
            c.line(String(model_.acceleration.x,2)+" / "+String(model_.acceleration.y,2)+" / "+String(model_.acceleration.z,2),201);
            c.line("Total "+String(model_.totalG,3)+" g",242);
            c.line("LINEAR ESTIMATE m/s2",286,ui::accent);
            c.line(String(model_.linear.x,2)+" / "+String(model_.linear.y,2)+" / "+String(model_.linear.z,2),326);
            ui::label(c.canvas,"Gyro "+String(model_.angular.x,1)+" / "+String(model_.angular.y,1)+" / "+String(model_.angular.z,1)+" deg/s",233,375,ui::Font::Small,ui::muted,320);
            ui::label(c.canvas,"Dynamic motion reduces accuracy",233,412,ui::Font::Small,ui::muted,310);
        } else {
            c.line("Speed: needs GNSS / phone GPS",185);
            c.line("Altitude: needs barometer / GNSS",235);
            c.line("IMU-only integration drifts",290,ui::accent);
            ui::label(c.canvas,"Zero removes tilt reference and gyro bias",233,344,ui::Font::Small,ui::muted,320);
            ui::label(c.canvas,"Not a full accelerometer scale calibration",233,378,ui::Font::Small,ui::muted,320);
        }
    }
} page;
modular::Registration registration(page);
}
#endif
