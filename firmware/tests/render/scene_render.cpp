// Render the current production Home, without extracting obsolete main.cpp settings.
#include "scene_view.h"
#include <filesystem>
#include <fstream>
#include "scene_widths.inc"

namespace ui {
void label(M5Canvas& c,const String& value,int x,int y,Font font,uint32_t color,uint32_t bg,int width) {
    c.text(value,x,y,int(font),color,bg,width);
}
int textWidth(M5Canvas&,const String& text,Font) {
    int width=0;for(unsigned char ch:text) if(ch<128) width+=sceneWidths[ch];return width;
}
#include "drawing_primitives.inc"
void dots(M5Canvas& c,int selected,int count,int y,uint32_t active,uint32_t inactive) {
    const int step=count>6?14:18, first=233-(count-1)*step/2;
    for(int i=0;i<count;++i) {
        if(i==selected)c.fillSmoothRoundRect(first+i*step-7,y-3,14,6,3,active);
        else c.fillSmoothCircle(first+i*step,y,3,inactive);
    }
}
}

int main(int argc,char** argv) {
    if(argc<2 || argc>3) return 1;
    i18n::italian=argc==3 && std::string(argv[2])=="it";
    const std::filesystem::path root=argv[1];std::filesystem::create_directories(root);
    std::ofstream manifest(root/"manifest.jsonl");
    scene_ui::HomeLive live;
    std::snprintf(live.timeText,sizeof(live.timeText),"12:34");
    live.battery=63;live.ble=true;
    live.stopwatchRunning=true;live.stopwatchMs=72000;
    live.timerRunning=true;live.timerRemainingMs=300000;
    live.focusRunning=true;live.focusRemainingMs=120000;
    live.armedAlarms=2;live.noteCount=3;
    live.mediaPlaying=true;live.mediaTitle="Example track";
    live.gpioActive=true;
    ui::HomeMenu menu;
    const auto frame=[&](const std::string& name,unsigned age) {
        std::ofstream output(root/(name+".jsonl"));M5Canvas canvas(output);
        scene_ui::home(canvas,menu,live,age);
        manifest<<"["<<std::quoted(name)<<','<<int(menu.layout)<<','<<age<<','
                <<std::quoted(i18n::text(launcher::names[menu.app()]))<<",[";
        for(int i=0;i<menu.count();++i) {
            if(i) manifest<<',';
            manifest<<std::quoted(i18n::text(launcher::names[menu.appAt(i)]));
        }
        manifest<<"]]\n";
    };
    for(int layout=0;layout<4;++layout) {
        menu=ui::HomeMenu{};menu.layout=ui::HomeLayout(layout);
        // Every selected module, including wraparound neighbors, at both animation
        // endpoints and mid-settle. Covers navigation in either direction.
        for(int selected=0;selected<menu.count();++selected) {
            menu.selected=selected;
            for(unsigned age:{0u,90u,180u})
                frame("home-"+std::to_string(layout)+"-"+std::to_string(selected)+"-"+std::to_string(age),age);
        }
        // Sparse grids and single/empty recovery catalogs must remain drawable.
        for(size_t count=0;count<=6;++count) {
            menu.configure(launcher::defaultOrder,count);
            frame("home-count-"+std::to_string(layout)+"-"+std::to_string(count),180);
        }
        std::array<int,launcher::appCount> custom=launcher::defaultOrder;
        custom[0]=launcher::index("gpio");custom[1]=launcher::systemIndex;
        menu.configure(custom,2);menu.selected=0;
        frame("home-custom-"+std::to_string(layout),180);
    }
    menu=ui::HomeMenu{};
    for(int style=0;style<3;++style) {
        live.statusStyle=ui::StatusStyle(style);live.dnd=true;live.charging=style==1;
        frame("home-status-"+std::to_string(style),180);
    }
}
