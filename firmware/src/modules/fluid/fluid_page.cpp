#include "module_catalog.h"
#if STOPWATCH_WITH_FLUID
#include "core/page.h"
#include "FluidBox.h"
#include <memory>
#include <esp_heap_caps.h>
#include <new>
namespace {
class FluidPage final:public modular::Page {
    struct Delete {void operator()(FluidBox* value) const {if(value) {value->~FluidBox();heap_caps_free(value);}}};
    std::unique_ptr<FluidBox,Delete> simulation_;uint32_t last_=0;
public:
    const char* id() const override { return "fluid"; }
    void enter() override { void* memory=heap_caps_malloc(sizeof(FluidBox),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!memory) return;simulation_.reset(new(memory) FluidBox());if(!simulation_->begin(466,466)) simulation_.reset();last_=millis(); }
    void leave() override { simulation_.reset(); }
    bool action(modular::Action action,int x,int y) override {
        if(!simulation_) return false;
        if(action==modular::Action::Tap) simulation_->applyTouchImpulse(x,y);
        else if(action==modular::Action::Select) simulation_->reset();
        return true;
    }
    bool update(uint32_t now,bool) override {
        if(!simulation_ || now-last_<40) return false;
        const float dt=std::min(0.06f,(now-last_)/1000.0f);last_=now;
        M5.Imu.update();const auto imu=M5.Imu.getImuData();
        simulation_->setImuSample(imu.accel.x,imu.accel.y,imu.accel.z,imu.gyro.x,imu.gyro.y,imu.gyro.z,dt);
        simulation_->step(dt);return true;
    }
    void draw(modular::Context& c) override { if(simulation_) simulation_->render(c.canvas);else c.line("FluidBox unavailable",233); }
} page;
modular::Registration registration(page);
}

#endif
