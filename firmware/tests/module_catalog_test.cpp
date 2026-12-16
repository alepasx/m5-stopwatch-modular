#include "home_layout.h"
#include <cassert>
#include <iostream>

int main() {
#ifdef STOPWATCH_FIDO_LAB
    assert(launcher::index("key") >= 0);
#else
    assert(launcher::index("key") == -1);
#endif
    assert(launcher::systemIndex >= 0);
    std::array<bool, launcher::appCount> seen{};
    for (auto index : launcher::defaultOrder) {
        assert(index >= 0 && size_t(index) < seen.size() && !seen[size_t(index)]);
        seen[size_t(index)] = true;
    }
    std::cout << "OK: build-specific key catalog and unique valid default page order\n";
}
