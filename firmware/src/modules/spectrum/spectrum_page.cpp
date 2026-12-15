#include "module_catalog.h"
#if STOPWATCH_WITH_SPECTRUM
#include "core/page.h"
#include <cmath>
namespace {
class SpectrumPage final:public modular::Page {
    int16_t samples_[256]{};float levels_[20]{};uint32_t last_=0;bool pending_=false,busy_=false;
public:
    const char* id() const override { return "fft"; }
    void leave() override { if(pending_) { M5.Mic.end();pending_=false; } }
    bool update(uint32_t now,bool audioBusy) override {
        busy_=audioBusy;
        if(audioBusy) { pending_=false;return true; }
        if(now-last_<100) return false;last_=now;
        if(pending_ && !M5.Mic.isRecording()) {
            for(int band=0;band<20;++band) {
                float re=0,im=0;const int bin=1+int(powf(1.25f,band));
                for(int n=0;n<256;++n) { const float a=6.2831853f*bin*n/256;const float x=samples_[n]*(0.5f-0.5f*cosf(6.2831853f*n/255));re+=x*cosf(a);im-=x*sinf(a); }
                levels_[band]=std::min(190.0f,20*log10f(1+sqrtf(re*re+im*im)/256)*3);
            }
            pending_=false;
        }
        if(!M5.Speaker.isPlaying() && !pending_) { if(!M5.Mic.isRunning()) M5.Mic.begin();pending_=M5.Mic.record(samples_,256,16000); }
        return true;
    }
    void draw(modular::Context& c) override {
        c.title("Audio spectrum");
        if(busy_) { c.line("Microphone in use",235);return; }
        for(int i=0;i<20;++i) c.canvas.fillRoundRect(76+i*16,350-int(levels_[i]),11,std::max(3,int(levels_[i])),4,ui::accent);
        c.line("16 kHz / 20 bands",395,ui::muted);
    }
} page;
modular::Registration registration(page);
}

#endif
