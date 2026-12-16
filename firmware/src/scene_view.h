#pragma once
#include "ui_drawing.h"

namespace scene_ui {
struct HomeLive {
    char timeText[8] = "--:--";
    int battery = -1;
    bool charging = false;
    bool dnd = false;
    bool wifi = false;
    bool ble = false;
    bool relayReady = false;
    bool usb = false;
    bool stopwatchRunning = false;
    uint64_t stopwatchMs = 0;
    bool timerRunning = false;
    bool timerPaused = false;
    uint64_t timerRemainingMs = 0;
    bool focusRunning = false;
    uint64_t focusRemainingMs = 0;
    int armedAlarms = 0;
    size_t noteCount = 0;
    bool mediaPlaying = false;
    String mediaTitle;
    bool gpioActive = false;
    bool gpioExt5v = false;
    ui::StatusStyle statusStyle = ui::StatusStyle::Minimal;
};

void home(M5Canvas& canvas, const ui::HomeMenu& menu, const HomeLive& live, uint32_t age);
void statusBar(M5Canvas& canvas, const HomeLive& live);
void row(M5Canvas& canvas, ui::Rect bounds, const String& title, ui::Icon icon, const String& detail, bool selected);
void pages(M5Canvas& canvas, int page, int totalPages = 2);
void notice(M5Canvas& canvas, const String& title, const String& detail, ui::Icon icon);
}
