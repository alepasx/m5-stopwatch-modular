#include "module_catalog.h"
#if STOPWATCH_WITH_IMU
#include "core/page.h"
namespace {
class ImuPage final:public modular::Page {
    uint32_t last_=0;
public:
    const char* id() const override { return "imu"; }
    bool update(uint32_t now,bool) override { if(now-last_<100) return false;last_=now;M5.Imu.update();return true; }
    void draw(modular::Context& c) override {
        c.title("IMU");const auto data=M5.Imu.getImuData();
        c.line("ACCELEROMETER / g",145,ui::accent);
        c.line(String(data.accel.x,2)+"   "+String(data.accel.y,2)+"   "+String(data.accel.z,2),195);
        c.line("GYROSCOPE / deg/s",265,ui::accent);
        c.line(String(data.gyro.x,1)+"   "+String(data.gyro.y,1)+"   "+String(data.gyro.z,1),315);
    }
} page;
modular::Registration registration(page);
}

#endif
