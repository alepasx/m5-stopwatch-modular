#include "badge_publication.h"
#include <cassert>
#include <set>
#include <stdexcept>
#include <string>
#include <iostream>
int main() {
    using S=std::string;
    for(int failure=0;failure<5;++failure) {
        std::set<S> disk={"old","upload"};S selected="old";
        try {
            bool result=badge::publish(S("old"),S("new"),[&](const S& path) {return disk.count(path)!=0;},
                [&](const S& path) {if(failure==1) return false;disk.erase("upload");disk.insert(path);if(failure==2) throw std::runtime_error("reset before selection");return true;},
                [&]() {assert(disk.count("old") && disk.count("new"));if(failure==3) return false;selected="new";if(failure==4) throw std::runtime_error("reset after selection");return true;},
                [&](const S& path) {return disk.erase(path)!=0;});
            assert(result==(failure==0));
        } catch(const std::runtime_error&) {}
        assert(disk.count(selected));
        if(failure!=0 && failure!=4) assert(selected=="old");
    }
    std::set<S> disk={"same"};int writes=0,removes=0;
    assert(badge::publish(S("same"),S("same"),[&](const S& p){return disk.count(p)!=0;},[&](const S&){++writes;return true;},[]{return true;},[&](const S&){++removes;return true;}));
    assert(writes==0 && removes==0 && disk.count("same"));
    std::cout<<"OK: badge publication survives file failure, NVS failure and reset at both commit boundaries\n";
}
