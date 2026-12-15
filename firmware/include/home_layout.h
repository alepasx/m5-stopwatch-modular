#pragma once
#include "i18n.h"
#include "module_catalog.h"
#include <array>
#include <cstddef>
#include <string_view>
namespace launcher {
#define COUNT_MODULE(id, name, group, screen) +1
inline constexpr size_t appCount=0 STOPWATCH_MODULES(COUNT_MODULE);
#undef COUNT_MODULE
#define MODULE_ID(id, name, group, screen) id,
inline constexpr std::array<const char*,appCount> ids={STOPWATCH_MODULES(MODULE_ID)};
#undef MODULE_ID
#define MODULE_NAME(id, name, group, screen) name,
inline constexpr std::array<const char*,appCount> names={STOPWATCH_MODULES(MODULE_NAME)};
#undef MODULE_NAME
#define MODULE_GROUP(id, name, group, screen) group,
inline constexpr std::array<int,appCount> groups={STOPWATCH_MODULES(MODULE_GROUP)};
#undef MODULE_GROUP
inline constexpr int index(const char* id) {
 if(!id) return -1;
 for(size_t i=0;i<ids.size();++i) if(std::string_view(id)==ids[i]) return int(i);
 return -1;
}
inline constexpr int systemIndex=index("system");
inline constexpr auto defaultOrder=[] {
    std::array<int,appCount> order{};std::array<bool,appCount> seen{};size_t at=0;
    for(const char* id:{"home","spotify","notes","badge","clock","focus","system","usb","key","slides"}) {
        const int item=index(id);if(item>=0) {order[at++]=item;seen[item]=true;}
    }
    for(size_t i=0;i<appCount;++i) if(!seen[i]) order[at++]=int(i);
    return order;
}();
}
