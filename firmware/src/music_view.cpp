#include "i18n.h"
#include "music_view.h"
#include <cstdio>

namespace music_ui {
namespace {
String timeLabel(uint32_t ms) {
    char result[16];
    snprintf(result,sizeof(result),"%lu:%02lu",(unsigned long)(ms/60000),(unsigned long)(ms/1000%60));
    return result;
}
void heading(M5Canvas& c,const String& title,uint32_t background=ui::black) {
    ui::circleButton(c,ui::backButton,ui::Icon::Back,24,ui::surface,ui::navigation);
    ui::label(c,title,245,75,ui::Font::Body,ui::white,background,210);
}
void skip(M5Canvas& c,ui::Circle target,bool next,bool enabled) {
    c.fillSmoothCircle(target.x,target.y,target.radius,ui::surface);
    ui::icon(c,next?ui::Icon::Next:ui::Icon::Back,target.x+(next?-2:2),target.y,24,enabled?ui::white:ui::line,ui::surface);
    c.drawWideLine(target.x+(next?9:-9),target.y-10,target.x+(next?9:-9),target.y+10,1.3,enabled?ui::white:ui::line);
}
void volumeButton(M5Canvas& c,ui::Circle target,bool up,bool enabled) {
    c.fillSmoothCircle(target.x,target.y,target.radius,ui::surface);
    const uint32_t ink=enabled?ui::white:ui::line;
    c.drawWideLine(target.x-9,target.y,target.x+9,target.y,2.0f,ink);
    if(up) c.drawWideLine(target.x,target.y-9,target.x,target.y+9,2.0f,ink);
}
uint32_t appAccentColor(const music::Playback& p,music::Target target) {
    if(target==music::Target::Usb) return 0x64d2ff;
    if(p.app=="Spotify") return 0x1db954;
    if(p.app=="VLC") return 0xff8800;
    if(p.app=="YouTube") return 0xff453a;
    if(p.app=="YT Music") return 0xff2d55;
    return ui::accent;
}
uint32_t blendRgb(uint32_t from,uint32_t to,int amount) {
    uint32_t result=0;
    for(int shift:{16,8,0}) {
        result|=uint32_t((((from>>shift)&255)*(255-amount)+((to>>shift)&255)*amount)/255)<<shift;
    }
    return result;
}
String targetLabel(music::Target target) {
    switch(target) {
    case music::Target::Auto: return i18n::text("Auto");
    case music::Target::Phone: return i18n::text("Telefono");
    case music::Target::Usb: return "USB PC";
    case music::Target::HomeAssistant: return "Home Assistant";
    }
    return "Media";
}
String modeSummary(const music::Playback& p,music::Target target,bool ready) {
    if(target==music::Target::Usb) return ready?"USB · PC":i18n::text("USB · scollegato");
    if(target==music::Target::Phone) {
        if(!ready) return i18n::text("Telefono · scollegato");
        if(!p.app.empty()) return String(i18n::text("Telefono")) + " · " + p.app.c_str();
        return i18n::text("Telefono · Media");
    }
    if(!p.source.empty()) return String("HA · ") + p.source.c_str();
    return i18n::text("HA · Nessun lettore");
}
}
void player(M5Canvas& c,const music::Playback& p,uint32_t now,bool busy,const String& message,music::Target target,bool targetReady,bool artwork,uint32_t background) {
    const uint32_t tint=appAccentColor(p,target);
    heading(c,"Media",background);
    ui::icon(c,ui::Icon::Music,174,75,22,tint,background);
    ui::icon(c,ui::Icon::Next,315,75,14,ui::muted,background);
    if(!artwork) {
        constexpr uint32_t cardBg=0x111513;
        c.fillSmoothRoundRect(139,111,188,188,28,cardBg);
        c.drawRoundRect(139,111,188,188,28,blendRgb(cardBg,tint,90));
        const String badge=target==music::Target::Usb?"USB PC":!p.app.empty()?String(p.app.c_str()):target==music::Target::Phone?i18n::text("Telefono"):"Home Assistant";
        ui::label(c,badge,233,142,ui::Font::Small,tint,cardBg,164);
        ui::icon(c,target==music::Target::Usb?ui::Icon::Usb:ui::Icon::Music,233,205,60,tint,cardBg);
        if(p.muted || p.volume>=0) {
            char vol[24];
            if(p.muted) snprintf(vol,sizeof(vol),"%s",i18n::text("Muto"));
            else snprintf(vol,sizeof(vol),"Vol %d%%",p.volume);
            ui::label(c,vol,233,270,ui::Font::Small,ui::muted,cardBg,160);
        }
    }
    const bool fresh=target==music::Target::Usb?targetReady:target==music::Target::Phone?targetReady:p.fresh(now);
    String title;
    String subtitle;
    if(target==music::Target::Usb) {
        title=i18n::text("Media PC via USB");
        subtitle=targetReady?"Spotify · VLC · YouTube · YT Music":i18n::text("Collega il cavo USB dati");
    } else if(target==music::Target::Phone) {
        title=!p.title.empty()?String(p.title.c_str()):p.playing?i18n::text("In riproduzione"):i18n::text("Media telefono");
        subtitle=!p.artist.empty()?String(p.artist.c_str()):!targetReady?i18n::text("Collega l'app Android via BLE"):p.phoneRich?i18n::text("Apri Spotify, VLC o YouTube"):i18n::text("Attiva Accesso Media nell'app");
    } else {
        title=!p.title.empty()?String(p.title.c_str()):i18n::text("Nessun media attivo");
        subtitle=!p.artist.empty()?String(p.artist.c_str()):i18n::text("Apri un lettore in Home Assistant");
    }
    ui::label(c,title,233,324,ui::Font::Label,ui::white,background,352);
    ui::label(c,subtitle,233,351,ui::Font::Small,ui::muted,background,350);
    if(p.durationMs && target!=music::Target::Usb) {
        c.drawWideLine(132,375,334,375,2,ui::line);
        const int x=132+int(uint64_t(p.position(now))*202/p.durationMs);
        if(x>132) c.drawWideLine(132,375,x,375,2,fresh?tint:ui::muted);
        ui::label(c,timeLabel(p.position(now)),103,375,ui::Font::Small,ui::muted,background,54);
        ui::label(c,timeLabel(p.durationMs),363,375,ui::Font::Small,ui::muted,background,54);
    }
    const bool canVol=!busy && targetReady && (target!=music::Target::HomeAssistant || p.allows(music::Command::VolumeUp,now));
    volumeButton(c,ui::musicVolDown,false,canVol);
    volumeButton(c,ui::musicVolUp,true,canVol);
    const bool canPrev=!busy && targetReady && (target!=music::Target::HomeAssistant || p.allows(music::Command::Previous,now));
    const bool canNext=!busy && targetReady && (target!=music::Target::HomeAssistant || p.allows(music::Command::Next,now));
    const bool canToggle=!busy && targetReady && (target!=music::Target::HomeAssistant || p.allows(p.playing?music::Command::Pause:music::Command::Play,now));
    skip(c,ui::musicPrevious,false,canPrev);
    skip(c,ui::musicNext,true,canNext);
    const uint32_t fill=canToggle?tint:ui::surface,ink=canToggle?ui::ink:ui::muted;
    c.fillSmoothCircle(ui::musicPlay.x,ui::musicPlay.y,ui::musicPlay.radius,fill);
    if(busy) ui::label(c,"…",233,416,ui::Font::Label,ink,fill,50);
    else if(target==music::Target::Usb) {
        ui::icon(c,ui::Icon::Play,226,416,20,ink,fill);
        c.drawWideLine(241,407,241,425,2.2f,ink);c.drawWideLine(247,407,247,425,2.2f,ink);
    } else if(p.playing) {
        c.drawWideLine(227,407,227,425,2.3,ink);c.drawWideLine(239,407,239,425,2.3,ink);
    } else ui::icon(c,ui::Icon::Play,233,416,25,ink,fill);
    const String status=message.length()?message:modeSummary(p,target,targetReady);
    ui::label(c,status,245,98,ui::Font::Small,ui::muted,background,220);
}
void sources(M5Canvas& c,const music::Playback& p,size_t selected,bool busy,music::Target target) {
    heading(c,i18n::text("Lettori"));
    if(p.sources.empty()) {
        ui::icon(c,target==music::Target::Usb?ui::Icon::Usb:ui::Icon::Speaker,233,210,64,ui::accent);
        if(target==music::Target::Usb) {
            ui::label(c,i18n::text("Controllo USB attivo sul PC"),233,295,ui::Font::Body,ui::white);
            ui::label(c,i18n::text("Usa i tasti media direttamente"),233,327,ui::Font::Small,ui::muted);
        } else if(target==music::Target::Phone) {
            ui::label(c,i18n::text("Nessun lettore rilevato"),233,295,ui::Font::Body,ui::white);
            ui::label(c,i18n::text("Apri Spotify, VLC o YouTube"),233,327,ui::Font::Small,ui::muted);
        } else {
            ui::label(c,i18n::text("Apri un lettore in HA"),233,295,ui::Font::Body,ui::white);
            ui::label(c,i18n::text("Poi torna qui per sceglierlo"),233,327,ui::Font::Small,ui::muted);
        }
        return;
    }
    const size_t first=selected>1?selected-1:0;
    for(size_t i=first;i<p.sources.size() && i<first+3;++i) {
        const int y=165+int(i-first)*77;
        const bool active=i==selected;
        const uint32_t bg=active?ui::selectionSurface:ui::surface;
        c.fillSmoothRoundRect(85,y-31,296,62,24,bg);
        ui::icon(c,ui::Icon::Speaker,116,y,23,active?ui::accent:ui::muted,bg);
        ui::label(c,p.sources[i].c_str(),245,y,ui::Font::Body,ui::white,bg,234);
    }
    ui::pill(c,233,399,218,busy?i18n::text("Attendi…"):i18n::text("B · Scegli lettore"));
}
void menu(M5Canvas& c,size_t selected,music::Target configuredTarget,music::Target activeTarget) {
    heading(c,"Media");
    ui::icon(c,ui::Icon::Music,174,75,22,ui::accent);
    String modeText=String(i18n::text("Modo: "))+targetLabel(configuredTarget);
    if(configuredTarget==music::Target::Auto) modeText+=" ("+targetLabel(activeTarget)+")";
    const String row2=activeTarget==music::Target::HomeAssistant?"Playlist":i18n::text("Muto / Riattiva");
    const String titles[]={modeText,i18n::text("Lettori"),row2};
    const ui::Icon icons[]={ui::Icon::Sliders,ui::Icon::Speaker,activeTarget==music::Target::HomeAssistant?ui::Icon::Music:ui::Icon::Moon};
    for(size_t i=0;i<3;++i) {
        const int y=165+int(i)*77;
        const uint32_t bg=i==selected?ui::selectionSurface:ui::surface;
        c.fillSmoothRoundRect(85,y-31,296,62,24,bg);
        ui::icon(c,icons[i],116,y,23,i==selected?ui::accent:ui::muted,bg);
        ui::label(c,titles[i],245,y,ui::Font::Body,ui::white,bg,234);
    }
    ui::pill(c,233,399,220,i18n::text("A · Scorri  B · Scegli"));
}
void playlists(M5Canvas& c,const music::PlaylistPage& page,size_t selected,bool busy,const String& message) {
    heading(c,"Playlist");
    ui::icon(c,ui::Icon::Music,174,75,22,ui::accent);
    if(page.items.empty()) {
        ui::icon(c,ui::Icon::Music,233,218,60,ui::accent);
        ui::label(c,busy?i18n::text("Caricamento…"):page.loaded?i18n::text("Nessuna playlist"):i18n::text("Apri la tua libreria"),233,292,ui::Font::Label,ui::white);
        ui::label(c,message.length()?message:String(i18n::text("Le playlist del lettore HA")),233,328,ui::Font::Small,ui::muted,ui::black,300);
        ui::pill(c,233,399,140,busy?i18n::text("Attendi…"):i18n::text("B · Riprova"));
        return;
    }
    const size_t first=selected>1?selected-1:0;
    for(size_t i=first;i<page.items.size() && i<first+3;++i) {
        const int y=171+int(i-first)*77;
        const uint32_t bg=i==selected?ui::selectionSurface:ui::surface;
        c.fillSmoothRoundRect(85,y-31,296,62,24,bg);
        ui::icon(c,ui::Icon::Music,116,y,23,i==selected?ui::accent:ui::muted,bg);
        ui::label(c,page.items[i].name.c_str(),245,y,ui::Font::Body,ui::white,bg,234);
    }
    char count[32];snprintf(count,sizeof(count),"%lu / %lu",(unsigned long)(page.offset+selected+1),(unsigned long)page.total);
    ui::label(c,busy?i18n::text("Caricamento…"):count,233,117,ui::Font::Small,ui::muted,ui::black,210);
    ui::circleButton(c,ui::playlistPrevious,ui::Icon::Back,20,ui::surface,page.offset?ui::navigation:ui::line);
    ui::circleButton(c,ui::playlistNext,ui::Icon::Next,20,ui::surface,page.hasNext()?ui::navigation:ui::line);
    ui::pill(c,233,399,140,busy?i18n::text("Attendi…"):i18n::text("B · Ascolta"));
}
}
