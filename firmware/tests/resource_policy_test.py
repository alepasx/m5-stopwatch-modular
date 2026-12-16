"""Exercise actual microphone demand and worker-result failure handling without hardware."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
main=(root/'src/main.cpp').read_text()
a=main.index('bool microphonePreviewNeeded() {');mic=main[a:main.index('\n}',a)+2]
s=(root/'src/home_assistant.cpp').read_text();a=s.index('bool HomeAssistant::poll(');poll=s[a:s.index('\n}',a)+2]
s=(root/'src/music_artwork.cpp').read_text();a=s.index('    Result* finished;',s.index('bool MusicArtwork::update'))
art=s[a:s.index('    if(!visible',a)]
harness=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
bool screenOff=false,quickPanelOpen=false;int diagnostic=0;
enum class Screen{Home,Notes,Diagnostics,Module,Clock};Screen screen=Screen::Home;
struct Page{const char* name="imu";const char* id(){return name;}}page;
namespace modular{struct Registry{Page* p=nullptr;static Registry& instance(){static Registry r;return r;}Page* active(){return p;}};}
'''+mic+r'''
bool available=false;void* event=nullptr;constexpr int pdTRUE=1;
template<class T>int xQueueReceive(int,T** target,int){if(!available)return 0;*target=static_cast<T*>(event);available=false;return 1;}
struct HomeResult{size_t favorite=0;uint32_t requestedAt=0;std::string message;bool success=false;};
struct HomeAssistant{int results_=1;bool busy_=true;size_t pendingFavorite_=7;uint32_t pendingRequestedAt_=123;bool poll(HomeResult&);};
'''+poll+r'''
uint32_t millis(){return 1000;}
struct Result{std::string url;uint8_t* bytes=nullptr;size_t size=0;};
struct Artwork{int results_=1;bool busy_=true;uint32_t retryAt_=0;std::string desired_="demo";int decodes=0;
 void decode(const uint8_t*,size_t){++decodes;}
 bool poll(){bool dirty=false;
'''+art+r'''
return dirty;}};
int main(){
 assert(!microphonePreviewNeeded());screen=Screen::Notes;assert(microphonePreviewNeeded());
 screenOff=true;assert(!microphonePreviewNeeded());screenOff=false;quickPanelOpen=true;assert(!microphonePreviewNeeded());quickPanelOpen=false;
 screen=Screen::Diagnostics;diagnostic=4;assert(!microphonePreviewNeeded());diagnostic=5;assert(microphonePreviewNeeded());
 screen=Screen::Module;modular::Registry::instance().p=&page;assert(!microphonePreviewNeeded());page.name="fft";assert(microphonePreviewNeeded());
 HomeAssistant home;HomeResult result;available=true;event=nullptr;
 assert(home.poll(result)&&!home.busy_&&!result.success&&result.favorite==7&&result.requestedAt==123&&!result.message.empty());
 assert(!home.poll(result));
 home.busy_=true;event=new HomeResult{2,456,"ok",true};available=true;
 assert(home.poll(result)&&result.success&&result.favorite==2&&!home.busy_);
 Artwork artwork;available=true;event=nullptr;
 assert(artwork.poll()&&!artwork.busy_&&artwork.retryAt_==31000);
 artwork.busy_=true;available=true;event=new Result{"demo",nullptr,10};
 assert(artwork.poll()&&!artwork.busy_&&artwork.decodes==1);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(harness)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('OK: on-demand microphone/spectrum policy and HA/artwork allocation-failure recovery')
