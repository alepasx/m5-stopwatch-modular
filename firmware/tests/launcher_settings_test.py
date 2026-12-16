"""Exercise the production optional Home/Slide/Style configuration validation atomically."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
source=(root/'src/settings.cpp').read_text()
a=source.index('    if (!input["home_layout"].isUnbound()')
b=source.index('    String ssidValue',a)
harness=r'''
#include "home_layout.h"
#include "launcher_style.h"
#include <ArduinoJson.h>
#include <cstring>
#include <string>
#include <cassert>
struct String:std::string {
    using std::string::string;
    String(const std::string& s):std::string(s) {}
    String(const char* s):std::string(s?s:"") {}
    int indexOf(char c) const { auto p=find(c); return p==npos?-1:int(p); }
};
struct Settings {
    std::array<int,launcher::appCount> homeApps=launcher::defaultOrder;
    size_t homeAppCount=launcher::appCount;
    bool presentationPageKeys=false;
    uint8_t homeLayout=0,statusStyle=0,homeButtons=0;
    String startupPage="launcher";
} settings;
String error;
bool stringField(JsonObjectConst input, const char* key, String& target, size_t limit, String& err) {
    if (!input[key].is<const char*>()) { err = key; return false; }
    const JsonString text = input[key].as<JsonString>();
    String value = input[key].as<String>();
    if (value.length() > limit || std::strlen(text.c_str()) != text.size() ||
        value.indexOf('\r') >= 0 || value.indexOf('\n') >= 0) { err = key; return false; }
    target = value;
    return true;
}
bool update(JsonObjectConst input) { Settings next=settings;
'''+source[a:b]+r'''
settings=next;return true; }
int main() {
 JsonDocument document;
 for(auto bad:{R"({"home_apps":null})",R"({"home_apps":[]})",R"({"home_apps":["home"]})",R"({"home_apps":["system","system"]})",R"({"home_apps":["system",1]})",R"({"home_apps":["system","missing"]})",R"({"home_apps":["system\u0000bad"]})",R"({"presentation_page_keys":"true"})",R"({"home_layout":"bad"})",R"({"status_style":"bad"})",R"({"home_buttons":"bad"})"}) {
  assert(!deserializeJson(document,bad));assert(!update(document.as<JsonObjectConst>()));
  assert(settings.homeApps==launcher::defaultOrder && !settings.presentationPageKeys && settings.homeLayout==0 && settings.statusStyle==0 && settings.homeButtons==0);
 }
 assert(!deserializeJson(document,R"({"home_apps":["system","focus","home"],"presentation_page_keys":true,"home_layout":"radial","status_style":"arc","home_buttons":"prev_next"})"));
 assert(update(document.as<JsonObjectConst>()));
 assert(settings.homeAppCount==3 && settings.homeApps[0]==launcher::index("system") && settings.homeApps[1]==launcher::index("focus") && settings.presentationPageKeys);
 assert(settings.homeLayout==3 && settings.statusStyle==2 && settings.homeButtons==1);
 assert(!deserializeJson(document,"{}"));assert(update(document.as<JsonObjectConst>()));
 assert(settings.homeAppCount==3 && settings.presentationPageKeys && settings.homeLayout==3 && settings.statusStyle==2 && settings.homeButtons==1);
}
'''
with tempfile.TemporaryDirectory(prefix='stopwatch-launcher-') as folder:
    path=Path(folder);(path/'test.cpp').write_text(harness)
    subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(root/'include'),'-I'+str(root/'.pio/libdeps/stopwatch/ArduinoJson/src'),str(path/'test.cpp'),'-o',str(path/'test')],check=True)
    subprocess.run([str(path/'test')],check=True)
print('OK: Home/Slide/Style, ID validi, unicità, Sistema sempre visibile, aggiornamento atomico e client precedenti')
