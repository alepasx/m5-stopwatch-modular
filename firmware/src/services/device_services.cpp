#include "device_services.h"
#include <Preferences.h>
#include <cstring>
#include <ctime>
namespace modular {
Services& services() { static Services state;return state; }
namespace {
bool bounded(JsonObjectConst input,const char* key,String& out,size_t max) {
    if(!input[key].is<const char*>()) return false;
    const auto value=input[key].as<JsonString>();
    if(value.size()>max || strlen(value.c_str())!=value.size()) return false;
    for(size_t i=0;i<value.size();++i) if(uint8_t(value.c_str()[i])<32) return false;
    out=value.c_str();return true;
}
}
void BadgeProfile::json(JsonObject out) const {
    out["name"]=name;out["line1"]=line1;out["line2"]=line2;out["url"]=url;
    out["image_digest"]=imageDigest;
    out["qr_seconds"]=qrSeconds;out["card"]=card;
}
bool BadgeProfile::update(JsonObjectConst value,String& error) {
    BadgeProfile next=*this;
    if(!bounded(value,"name",next.name,48) || next.name.isEmpty() ||
       !bounded(value,"line1",next.line1,96) || !bounded(value,"line2",next.line2,96) ||
       !bounded(value,"url",next.url,192) ||
       !(next.url.startsWith("https://") || next.url.startsWith("http://")) ||
       next.url.indexOf(' ')>=0 || next.url.indexOf('@')>=0 || next.url.indexOf('\\')>=0 ||
       !value["qr_seconds"].is<int>() || value["qr_seconds"].as<int>()<5 || value["qr_seconds"].as<int>()>60 ||
       !value["card"].is<bool>()) { error="Invalid badge profile";return false; }
    const size_t host=next.url.indexOf("://")+3;
    if(host>=next.url.length() || next.url[host]=='/' || next.url[host]=='?' || next.url[host]=='#') { error="Invalid portfolio URL";return false; }
    next.qrSeconds=value["qr_seconds"];next.card=value["card"];*this=next;return true;
}
void Services::alarmsJson(JsonArray out) const {
    for(size_t i=0;i<alarmCount;++i) {
        auto item=out.add<JsonObject>();item["hour"]=alarms[i].hour;item["minute"]=alarms[i].minute;
        item["days"]=alarms[i].days;item["enabled"]=alarms[i].enabled;
    }
}
bool Services::save() {
    JsonDocument doc;profile.json(doc["badge"].to<JsonObject>());alarmsJson(doc["alarms"].to<JsonArray>());
    doc["startup"]=startup;String text;serializeJson(doc,text);
    Preferences prefs;if(!prefs.begin("sw-modular",false)) return false;
    const bool ok=prefs.putString("settings",text)==text.length();prefs.end();return ok;
}
void Services::begin() {
    Preferences prefs;if(!prefs.begin("sw-modular",true)) return;
    const String text=prefs.getString("settings","");prefs.end();JsonDocument doc;
    if(text.isEmpty() || deserializeJson(doc,text)) return;
    String error;profile.update(doc["badge"].as<JsonObjectConst>(),error);
    const String digest=doc["badge"]["image_digest"] | "";
    bool valid=digest.length()==64;for(char c:digest) valid&=(c>='0' && c<='9') || (c>='a' && c<='f');
    if(valid) profile.imageDigest=digest;
    if(doc["startup"].is<const char*>()) startup=doc["startup"].as<String>();
    if(doc["alarms"].is<JsonArray>() && doc["alarms"].size()<=alarms.size()) {
        JsonDocument ignored;command("alarms.validate",doc["alarms"].isNull()?JsonObjectConst():doc.as<JsonObjectConst>(),ignored.to<JsonObject>(),error);
    }
}
bool Services::due(time_t epoch) {
    if(epoch<1704067200) return false;
    tm now{};localtime_r(&epoch,&now);bool result=false;
    for(size_t i=0;i<alarmCount;++i) {
        if(alarms[i].due(now,epoch/60)) result=true;
    }
    return result;
}
void Services::times(JsonObject out) const {
    out["timer_state"]=int(timer.state());out["timer_remaining_ms"]=timer.remaining();out["timer_duration_ms"]=timer.duration();
    out["focus_state"]=int(focus.timer().state());out["focus_remaining_ms"]=focus.timer().remaining();out["focus_sessions"]=focus.sessions();out["focus_phase"]=int(focus.phase());
    out["stopwatch_running"]=stopwatch.running();out["stopwatch_ms"]=stopwatch.elapsed();
    auto laps=out["laps"].to<JsonArray>();for(size_t i=0;i<stopwatch.lapCount();++i) {
        auto lap=laps.add<JsonObject>();lap["number"]=stopwatch.lap(i).number;lap["split_ms"]=stopwatch.lap(i).split;
    }
}
bool Services::command(const String& op,JsonObjectConst input,JsonObject out,String& error) {
    if(op=="badge.profile.get") profile.json(out);
    else if(op=="badge.profile.set") {
        const auto previous=profile;
        if(profile.update(input,error) && !save()) { profile=previous;error="Could not save badge profile"; }
        profile.json(out);
    } else if(op=="alarms.get") alarmsJson(out["alarms"].to<JsonArray>());
    else if(op=="alarms.set" || op=="alarms.validate") {
        const auto list=input["alarms"];
        if(!list.is<JsonArrayConst>() || list.size()>alarms.size()) { error="Invalid alarms";return true; }
        std::array<Alarm,16> next{};size_t count=0;
        for(auto item:list.as<JsonArrayConst>()) {
            if(!item["hour"].is<int>() || !item["minute"].is<int>() || !item["days"].is<int>() || !item["enabled"].is<bool>() ||
               item["hour"].as<int>()<0 || item["hour"].as<int>()>23 || item["minute"].as<int>()<0 || item["minute"].as<int>()>59 ||
               item["days"].as<int>()<1 || item["days"].as<int>()>127) { error="Invalid alarm time or weekdays";return true; }
            auto& alarm=next[count++];alarm={item["hour"].as<uint8_t>(),item["minute"].as<uint8_t>(),item["days"].as<uint8_t>(),item["enabled"].as<bool>(),-1};
            for(size_t old=0;old<alarmCount;++old) if(alarms[old].hour==alarm.hour && alarms[old].minute==alarm.minute && alarms[old].days==alarm.days) alarm.lastMinute=alarms[old].lastMinute;
        }
        const auto previous=alarms;const auto oldCount=alarmCount;alarms=next;alarmCount=count;
        if(op=="alarms.set" && !save()) { alarms=previous;alarmCount=oldCount;error="Could not save alarms"; }
        alarmsJson(out["alarms"].to<JsonArray>());
    } else if(op=="clock.status") times(out);
    else if(op=="clock.command") {
        const String target=input["target"] | "",action=input["action"] | "";
        const uint32_t now=millis();
        if(target=="timer") {
            if(action=="toggle") timer.toggle(now);
            else if(action=="reset") timer.reset();
            else if(action=="set" && input["seconds"].is<uint32_t>() && timer.setSeconds(input["seconds"].as<uint32_t>())) {}
            else error="Invalid timer command or timer running";
        } else if(target=="stopwatch") {
            if(action=="toggle") stopwatch.toggle(now);
            else if(action=="lap" && stopwatch.mark(now)) {}
            else if(action=="reset" && stopwatch.reset()) {}
            else error="Invalid stopwatch command";
        } else if(target=="focus") {
            if(action=="toggle") focus.toggle(now);
            else if(action=="reset" && focus.reset()) {}
            else error="Invalid focus command";
        } else error="Unknown clock target";
        times(out);
    } else return false;
    return true;
}
}
