#pragma once
#include <M5Unified.h>
#include <ArduinoJson.h>
#include "ui_drawing.h"
namespace modular {
enum class Action { Select, Next, Previous, Back, Tap };
struct Context {
    M5Canvas& canvas;
    bool audioBusy;
    bool dirty=false;
    void title(const char* value) { ui::label(canvas,value,233,83,ui::Font::Title); }
    void line(const String& value,int y,uint32_t color=ui::white) { ui::label(canvas,value,233,y,ui::Font::Body,color,ui::black,340); }
};
class Page {
public:
    virtual ~Page()=default;
    virtual const char* id() const=0;
    virtual void enter() {}
    virtual void leave() {}
    virtual void draw(Context&)=0;
    virtual bool action(Action,int=0,int=0) { return false; }
    virtual bool update(uint32_t,bool) { return false; }
};
class Registry {
public:
    static Registry& instance() { static Registry value;return value; }
    bool install(Page& page) {
        if(count_==24 || find(page.id())) return false;
        pages_[count_++]=&page;return true;
    }
    Page* find(const char* id) const {
        for(size_t i=0;i<count_;++i) if(!strcmp(id,pages_[i]->id())) return pages_[i];
        return nullptr;
    }
    void open(const char* id) { if(active_) active_->leave();active_=find(id);if(active_) active_->enter(); }
    void close() { if(active_) active_->leave();active_=nullptr; }
    Page* active() const { return active_; }
private:
    Page* pages_[24]{};size_t count_=0;Page* active_=nullptr;
};
struct Registration { explicit Registration(Page& page) { Registry::instance().install(page); } };
}
