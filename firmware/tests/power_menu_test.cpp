#include "power_menu.h"
#include <cassert>
#include <limits>
int main() {
    using namespace power_menu;
    Model model;
    assert(model.consume(1000)==Choice::None);
    model.request(Choice::Restart,100);
    assert(model.consume(449)==Choice::None);
    assert(model.consume(450)==Choice::Restart);
    assert(model.consume(451)==Choice::None);
    model.request(Choice::Shutdown,1000);model.reset();
    assert(model.consume(2000)==Choice::None);
    uint32_t start=std::numeric_limits<uint32_t>::max()-100;
    model.request(Choice::Shutdown,start);
    assert(model.consume(start+349)==Choice::None);
    assert(model.consume(start+350)==Choice::Shutdown);
    assert(!confirm.contains(restart.x+10,shutdown.y+10));
    for(auto rect:{entry,sleep,restart,shutdown,confirm,cancel}) {
        for(auto point:{std::pair{rect.x,rect.y},std::pair{rect.x+rect.width,rect.y+rect.height}})
            assert((ui::Circle{233,233,233}.contains(point.first,point.second)));
    }
}
