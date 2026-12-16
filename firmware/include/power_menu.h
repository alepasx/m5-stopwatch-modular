#pragma once
#include "ui_layout.h"
namespace power_menu {
enum class Choice { None, ScreenOff, Restart, Shutdown };
inline constexpr ui::Rect entry{133,320,200,40};
inline constexpr ui::Rect sleep{103,164,260,48};
inline constexpr ui::Rect restart{103,226,260,48};
inline constexpr ui::Rect shutdown{103,288,260,48};
inline constexpr ui::Rect confirm{103,226,260,56};
inline constexpr ui::Rect cancel{133,354,200,44};
struct Model {
    Choice pending=Choice::None;
    uint32_t openedAt=0;
    void reset() { pending=Choice::None; }
    void request(Choice choice,uint32_t now) { pending=choice;openedAt=now; }
    Choice consume(uint32_t now) {
        if(pending==Choice::None || !ui::confirmationReady(now,openedAt)) return Choice::None;
        auto result=pending;reset();return result;
    }
};
}
