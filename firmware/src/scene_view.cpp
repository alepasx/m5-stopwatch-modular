#include "i18n.h"
#include "scene_view.h"
#include "ui_gradient.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string_view>

namespace scene_ui {
namespace {
constexpr float degToRad = 3.14159265358979323846f / 180.0f;

uint32_t blend(uint32_t from, uint32_t to, int amount) {
    uint32_t result = 0;
    for (int shift : {16, 8, 0}) {
        result |= uint32_t((((from >> shift) & 255) * (255 - amount) + ((to >> shift) & 255) * amount) / 255) << shift;
    }
    return result;
}

struct ModuleVisual {
    const char* id;
    ui::Icon icon;
    uint32_t color;
};

constexpr std::array<ModuleVisual, 17> moduleVisuals = {{
    {"home", ui::Icon::House, 0x64d2ff},
    {"notes", ui::Icon::Mic, 0xffb36b},
    {"badge", ui::Icon::Badge, 0x6ce1e9},
    {"clock", ui::Icon::Clock, 0xf2f6ff},
    {"media", ui::Icon::Music, 0x5be487},
    {"usb", ui::Icon::Usb, 0x8cc8ff},
    {"key", ui::Icon::Key, 0xffd377},
    {"system", ui::Icon::Sliders, 0xb6c2d4},
    {"focus", ui::Icon::Focus, 0xbca6ff},
    {"slides", ui::Icon::Display, 0xff9fc7},
    {"stopwatch", ui::Icon::Stopwatch, 0xcbf65e},
    {"timer", ui::Icon::Timer, 0xff8993},
    {"alarms", ui::Icon::Bell, 0xffd166},
    {"imu", ui::Icon::Compass, 0x73e2a7},
    {"fft", ui::Icon::Spectrum, 0x78acff},
    {"wheel", ui::Icon::Wheel, 0xff9ec7},
    {"gpio", ui::Icon::Chip, 0x4de6c6},
}};

ModuleVisual visualFor(int app) {
    const char* id = (app >= 0 && size_t(app) < launcher::appCount) ? launcher::ids[size_t(app)] : "";
    for (const auto& entry : moduleVisuals) {
        if (std::string_view(id) == entry.id) return entry;
    }
    return {"", ui::Icon::Sliders, ui::accent};
}

String formatCompactMs(uint64_t ms) {
    const unsigned totalSeconds = unsigned((ms + 999) / 1000);
    const unsigned hours = totalSeconds / 3600;
    const unsigned minutes = (totalSeconds / 60) % 60;
    const unsigned seconds = totalSeconds % 60;
    char buf[16];
    if (hours) std::snprintf(buf, sizeof(buf), "%u:%02u:%02u", hours, minutes, seconds);
    else std::snprintf(buf, sizeof(buf), "%02u:%02u", minutes, seconds);
    return buf;
}

String liveBadge(int app, const HomeLive& live, bool& activeDot) {
    activeDot = false;
    if (app < 0 || size_t(app) >= launcher::appCount) return "";
    const std::string_view id(launcher::ids[size_t(app)]);
    if (id == "stopwatch" && (live.stopwatchRunning || live.stopwatchMs > 0)) {
        activeDot = live.stopwatchRunning;
        return formatCompactMs(live.stopwatchMs);
    }
    if (id == "timer" && (live.timerRunning || live.timerPaused)) {
        activeDot = live.timerRunning;
        return formatCompactMs(live.timerRemainingMs);
    }
    if (id == "focus" && live.focusRunning) {
        activeDot = true;
        return formatCompactMs(live.focusRemainingMs);
    }
    if (id == "alarms" && live.armedAlarms > 0) {
        activeDot = true;
        return String(live.armedAlarms) + i18n::text(live.armedAlarms == 1 ? " attiva" : " attive");
    }
    if (id == "notes" && live.noteCount > 0) {
        return String(unsigned(live.noteCount)) + (live.noteCount == 1 ? " " + String(i18n::text("Nota")) : " " + String(i18n::text("Note")));
    }
    if (id == "media" && (live.mediaPlaying || !live.mediaTitle.isEmpty())) {
        activeDot = live.mediaPlaying;
        return !live.mediaTitle.isEmpty() ? live.mediaTitle : String(i18n::text("In riproduzione"));
    }
    if (id == "usb" && live.usb) {
        activeDot = true;
        return i18n::text("Connesso");
    }
    if (id == "home" && (live.wifi || live.relayReady)) {
        return i18n::text("Pronto");
    }
    if (id == "system" && live.ble) {
        activeDot = true;
        return "BLE";
    }
    if (id == "gpio" && (live.gpioActive || live.gpioExt5v)) {
        activeDot = true;
        return live.gpioExt5v ? "5V LIVE" : "LIVE";
    }
    return "";
}

void neonGlow(M5Canvas& canvas, int cx, int cy, int outerRadius, uint32_t color, int peakStrength) {
    if (outerRadius <= 0 || peakStrength <= 0) return;
    std::array<lgfx::rgb565_t, 466> row{};
    for (int dy = -outerRadius; dy <= outerRadius; ++dy) {
        const int py = cy + dy;
        if (py < 0 || py >= 466) continue;
        const int half = int(std::sqrt(float(outerRadius * outerRadius - dy * dy)));
        const int x0 = std::max(0, cx - half);
        const int x1 = std::min(465, cx + half);
        if (x1 < x0) continue;
        for (int px = x0; px <= x1; ++px) {
            const float dx = float(px - cx);
            const float dist = std::sqrt(dx * dx + float(dy * dy));
            const float t = std::max(0.0f, 1.0f - dist / float(outerRadius));
            const int strength = std::clamp(int(t * t * float(peakStrength)), 0, 255);
            row[size_t(px - x0)] = ui::dither565(blend(ui::black, color, strength), px, py);
        }
        canvas.pushImage(x0, py, x1 - x0 + 1, 1, row.data());
    }
}

void glassDisc(M5Canvas& canvas, ui::Circle circle, uint32_t accentColor, bool selected, float settle = 1.0f, bool withGlow = false) {
    const int radius = std::max(8, circle.radius - int((1.0f - settle) * 3.0f));
    const uint32_t surface = selected ? blend(0x11151b, accentColor, 36) : 0x11151b;
    const uint32_t rim = selected ? accentColor : blend(0x232b36, accentColor, 32);
    if (selected && withGlow) {
        neonGlow(canvas, circle.x, circle.y, radius + 22, accentColor, 48);
    }
    canvas.fillSmoothCircle(circle.x, circle.y, radius, surface);
    std::array<lgfx::rgb565_t, 466> row{};
    const int inner = radius - 2;
    for (int dy = -inner; dy <= inner; ++dy) {
        const int py = circle.y + dy;
        if (py < 0 || py >= 466) continue;
        const int half = int(std::sqrt(float(inner * inner - dy * dy)));
        const int x0 = std::max(0, circle.x - half);
        const int x1 = std::min(465, circle.x + half);
        if (x1 < x0) continue;
        const int highlight = std::max(0, (selected ? 52 : 24) - (dy + inner) * (selected ? 52 : 24) / std::max(1, inner * 2));
        const uint32_t shade = blend(surface, accentColor, highlight);
        for (int px = x0; px <= x1; ++px) row[size_t(px - x0)] = ui::dither565(shade, px, py);
        canvas.pushImage(x0, py, x1 - x0 + 1, 1, row.data());
    }
    canvas.drawCircle(circle.x, circle.y, radius, rim);
    if (selected) canvas.drawCircle(circle.x, circle.y, radius - 1, blend(rim, ui::white, 30));
}

void drawArcProgress(M5Canvas& canvas, int radius, float startDeg, float endDeg, float width, uint32_t color) {
    for (float deg = startDeg; deg < endDeg; deg += 3.0f) {
        const float a = (deg - 90.0f) * degToRad;
        const float b = (std::min(deg + 3.0f, endDeg) - 90.0f) * degToRad;
        canvas.drawWideLine(233 + radius * std::cos(a), 233 + radius * std::sin(a),
                            233 + radius * std::cos(b), 233 + radius * std::sin(b), width, color);
    }
}

void drawBottomTrack(M5Canvas& canvas, int radius, float halfSpan, int selected, int count, uint32_t color) {
    if (count <= 1) return;
    const float leftDeg = 180.0f + halfSpan;
    const float rightDeg = 180.0f - halfSpan;
    const float totalSpan = halfSpan * 2.0f;
    drawArcProgress(canvas, radius, rightDeg, leftDeg, 3.0f, ui::line);
    const float segW = std::max(4.0f, totalSpan / float(count));
    const float segEnd = leftDeg - (totalSpan - segW) * float(std::clamp(selected, 0, count - 1)) / float(count - 1);
    const float segStart = std::max(rightDeg, segEnd - segW);
    drawArcProgress(canvas, radius, segStart, segEnd, 4.0f, color);
}

void drawBatteryGlyph(M5Canvas& canvas, int x, int y, int battery, bool charging, uint32_t bg) {
    if (charging) {
        ui::icon(canvas, ui::Icon::Charging, x + 12, y, 25, ui::accent, bg);
        return;
    }
    canvas.drawRoundRect(x, y - 7, 24, 14, 3, ui::muted);
    canvas.fillRect(x + 24, y - 2, 2, 4, ui::muted);
    if (battery > 0) {
        const int fillW = std::max(1, 18 * std::min(battery, 100) / 100);
        const uint32_t barColor = battery <= 20 ? 0xff8993 : ui::muted;
        canvas.fillRoundRect(x + 3, y - 4, fillW, 8, 1, barColor);
    }
}

void drawArcClock(M5Canvas& canvas, const HomeLive& live) {
    static M5Canvas glyph(&canvas);
    if (!glyph.getBuffer()) {
        glyph.setColorDepth(16);
        glyph.createSprite(28, 34);
    }
    if (!glyph.getBuffer()) {
        ui::label(canvas, live.timeText, 233, 30, ui::Font::Body, ui::white, ui::black, 140);
    } else {
        constexpr std::array<float, 5> angles = {-10.2f, -5.2f, 0.0f, 5.2f, 10.2f};
        constexpr float arcRadius = 204.0f;
        const size_t len = std::min(size_t(5), std::strlen(live.timeText));
        glyph.setPivot(14.0f, 17.0f);
        for (size_t i = 0; i < len; ++i) {
            const float angle = angles[i];
            const float rad = angle * degToRad;
            const float dstX = 233.0f + arcRadius * std::sin(rad);
            const float dstY = 233.0f - arcRadius * std::cos(rad);
            char buf[2] = {live.timeText[i], '\0'};
            glyph.fillSprite(0x0000);
            ui::label(glyph, buf, 14, 17, ui::Font::Body, live.timeText[i] == ':' ? ui::accent : ui::white, ui::black, 26);
            glyph.pushRotateZoom(&canvas, dstX, dstY, angle, 1.0f, 1.0f, uint16_t(0x0000));
        }
    }
    const uint32_t linkColor = live.charging ? ui::accent : (live.wifi || live.relayReady || live.ble) ? ui::navigation : ui::line;
    if (live.dnd) {
        ui::icon(canvas, ui::Icon::Moon, 226, 56, 12, ui::accent, ui::black);
        canvas.fillSmoothCircle(240, 56, 3, linkColor);
    } else {
        canvas.fillSmoothCircle(233, 56, 3, linkColor);
    }
}

void drawGridHome(M5Canvas& canvas, const ui::HomeMenu& menu, const HomeLive& live, float settle) {
    const int items = menu.pageItems();
    const int pageStart = menu.pageStart();
    for (int slot = 0; slot < items; ++slot) {
        const int idx = pageStart + slot;
        if (idx != menu.selected) continue;
        const auto vis = visualFor(menu.appAt(idx));
        const auto c = menu.gridSlot(slot, items);
        neonGlow(canvas, c.x, c.y, c.radius + 20, vis.color, 48);
    }
    for (int slot = 0; slot < items; ++slot) {
        const int idx = pageStart + slot;
        const int app = menu.appAt(idx);
        const auto vis = visualFor(app);
        const auto c = menu.gridSlot(slot, items);
        const bool selected = idx == menu.selected;
        const uint32_t discBg = selected ? blend(0x11151b, vis.color, 36) : 0x11151b;
        glassDisc(canvas, c, vis.color, selected, settle, false);
        const int iconSize = items <= 1 ? 52 : items == 2 ? 44 : 38;
        ui::icon(canvas, vis.icon, c.x, c.y, iconSize, selected ? ui::white : vis.color, discBg);
        bool activeDot = false;
        liveBadge(app, live, activeDot);
        if (activeDot) {
            const int dx = int(std::lround(float(c.radius - 4) * 0.707f));
            canvas.fillSmoothCircle(c.x + dx, c.y - dx, 4, vis.color);
        }
        const int labelY = c.y + c.radius + 14;
        const int maxW = items <= 2 ? 132 : 104;
        const uint32_t labelColor = selected ? ui::white : ui::muted;
        ui::label(canvas, i18n::text(launcher::names[app]), c.x, labelY, ui::Font::Small,
                  labelColor, labelColor, maxW);
    }
    if (menu.pageCount() > 1) {
        ui::dots(canvas, menu.page(), menu.pageCount(), 420, ui::navigation, ui::line);
    }
}

void drawCarouselHome(M5Canvas& canvas, const ui::HomeMenu& menu, const HomeLive& live, float settle) {
    const int count = menu.count();
    if (count <= 0) return;
    const int app = menu.app();
    const auto vis = visualFor(app);
    const auto center = menu.carouselCenter();
    neonGlow(canvas, center.x, center.y, center.radius + 36, vis.color, 64);

    if (count > 1) {
        for (bool isNext : {false, true}) {
            const int neighbor = menu.appAt(menu.selected + (isNext ? 1 : -1));
            const auto nVis = visualFor(neighbor);
            const auto side = menu.carouselSide(isNext);
            canvas.fillSmoothCircle(side.x, side.y, side.radius, 0x0f1319);
            canvas.drawCircle(side.x, side.y, side.radius, blend(0x1c232d, nVis.color, 40));
            ui::icon(canvas, nVis.icon, side.x, side.y, 30, blend(nVis.color, ui::muted, 90), 0x0f1319);
        }
    }

    glassDisc(canvas, center, vis.color, true, settle, false);
    ui::icon(canvas, vis.icon, center.x, center.y, 62, ui::white, blend(0x11151b, vis.color, 36));

    bool activeDot = false;
    const String badge = liveBadge(app, live, activeDot);
    if (activeDot) {
        canvas.fillSmoothCircle(center.x + 56, center.y - 56, 5, vis.color);
    }

    ui::label(canvas, i18n::text(launcher::names[app]), 233, 336, ui::Font::Title, ui::white, ui::white, 270);
    const String sub = badge.isEmpty()
        ? (String(menu.selected + 1) + " / " + String(count))
        : badge;
    const uint32_t subColor = badge.isEmpty() ? ui::muted : vis.color;
    ui::label(canvas, sub, 233, 374, ui::Font::Small, subColor, subColor, 250);

    drawBottomTrack(canvas, 212, 24.0f, menu.selected, count, vis.color);
}

void drawListHome(M5Canvas& canvas, const ui::HomeMenu& menu, const HomeLive& live, float settle) {
    const int count = menu.count();
    if (count <= 0) return;

    const int app = menu.app();
    const auto vis = visualFor(app);
    const auto r = menu.listRow(1);
    const int cy = r.y + r.height / 2;
    neonGlow(canvas, 233, cy, 118, vis.color, 44);

    const auto drawSmallPill = [&](int slot, int delta) {
        if ((slot == 0 && count < 2) || (slot == 2 && count < 3)) return;
        const int neighborApp = menu.appAt(menu.selected + delta);
        const auto nVis = visualFor(neighborApp);
        const auto pr = menu.listRow(slot);
        const int pcy = pr.y + pr.height / 2;
        canvas.fillSmoothRoundRect(pr.x, pr.y, pr.width, pr.height, pr.height / 2, 0x0f1319);
        canvas.drawRoundRect(pr.x, pr.y, pr.width, pr.height, pr.height / 2, 0x202732);
        ui::icon(canvas, nVis.icon, pr.x + 36, pcy, 26, blend(nVis.color, ui::muted, 70), 0x0f1319);
        ui::label(canvas, i18n::text(launcher::names[neighborApp]), pr.x + 150, pcy, ui::Font::Body, ui::muted, ui::muted, 166);
    };

    drawSmallPill(0, -1);
    drawSmallPill(2, 1);

    const int inset = int((1.0f - settle) * 3.0f);
    const int rx = r.x + inset, ry = r.y + inset, rw = r.width - inset * 2, rh = r.height - inset * 2;
    const uint32_t fill = blend(0x11151b, vis.color, 34);
    canvas.fillSmoothRoundRect(rx, ry, rw, rh, rh / 2, fill);
    canvas.drawRoundRect(rx, ry, rw, rh, rh / 2, vis.color);
    canvas.drawRoundRect(rx + 1, ry + 1, rw - 2, rh - 2, rh / 2 - 1, blend(vis.color, ui::white, 24));

    const uint32_t badgeBg = blend(0x161c24, vis.color, 48);
    canvas.fillSmoothCircle(rx + 46, cy, 28, badgeBg);
    ui::icon(canvas, vis.icon, rx + 46, cy, 32, ui::white, badgeBg);

    bool activeDot = false;
    const String sub = liveBadge(app, live, activeDot);
    if (sub.isEmpty()) {
        ui::label(canvas, i18n::text(launcher::names[app]), rx + 186, cy, ui::Font::Label, ui::white, ui::white, 200);
    } else {
        ui::label(canvas, i18n::text(launcher::names[app]), rx + 186, cy - 13, ui::Font::Label, ui::white, ui::white, 200);
        ui::label(canvas, sub, rx + 186, cy + 17, ui::Font::Small, vis.color, vis.color, 200);
    }
    ui::icon(canvas, ui::Icon::Next, rx + rw - 28, cy, 18, activeDot ? vis.color : ui::muted, fill);

    ui::label(canvas, String(menu.selected + 1) + " / " + String(count), 233, 404, ui::Font::Small, ui::muted, ui::muted, 120);
    drawBottomTrack(canvas, 214, 22.0f, menu.selected, count, vis.color);
}

void drawRadialHome(M5Canvas& canvas, const ui::HomeMenu& menu, const HomeLive& live, float settle) {
    const int items = menu.pageItems();
    const int pageStart = menu.pageStart();
    if (items <= 0) return;

    const auto hub = menu.radialCenter();
    const int activeApp = menu.app();
    const auto activeVis = visualFor(activeApp);
    canvas.drawCircle(hub.x, hub.y, 146, 0x1b222c);

    for (int slot = 0; slot < items; ++slot) {
        const int idx = pageStart + slot;
        if (idx != menu.selected) continue;
        const auto vis = visualFor(menu.appAt(idx));
        const auto node = menu.radialNode(slot);
        neonGlow(canvas, node.x, node.y, node.radius + 20, vis.color, 46);
    }
    neonGlow(canvas, hub.x, hub.y, hub.radius + 20, activeVis.color, 46);

    for (int slot = 0; slot < items; ++slot) {
        const int idx = pageStart + slot;
        const int app = menu.appAt(idx);
        const auto vis = visualFor(app);
        const auto node = menu.radialNode(slot);
        const bool selected = idx == menu.selected;
        const uint32_t nodeBg = selected ? blend(0x11151b, vis.color, 36) : 0x11151b;
        glassDisc(canvas, node, vis.color, selected, settle, false);
        ui::icon(canvas, vis.icon, node.x, node.y, 30, selected ? ui::white : vis.color, nodeBg);
        bool activeDot = false;
        liveBadge(app, live, activeDot);
        if (activeDot) {
            canvas.fillSmoothCircle(node.x + 21, node.y - 21, 3, vis.color);
        }
    }

    const uint32_t hubFill = blend(0x10141a, activeVis.color, 30);
    canvas.fillSmoothCircle(hub.x, hub.y, hub.radius, hubFill);
    canvas.drawCircle(hub.x, hub.y, hub.radius, activeVis.color);
    ui::icon(canvas, activeVis.icon, hub.x, hub.y - 22, 36, ui::white, hubFill);
    ui::label(canvas, i18n::text(launcher::names[activeApp]), hub.x, hub.y + 18, ui::Font::Body, ui::white, ui::white, 128);
    bool activeDot = false;
    const String sub = liveBadge(activeApp, live, activeDot);
    ui::label(canvas, sub.isEmpty() ? String(i18n::text("Apri")) : sub, hub.x, hub.y + 42, ui::Font::Small,
              activeVis.color, activeVis.color, 112);

    if (menu.pageCount() > 1) {
        ui::dots(canvas, menu.page(), menu.pageCount(), 424, ui::navigation, ui::line);
    }
}
}

void statusBar(M5Canvas& canvas, const HomeLive& live) {
    if (live.statusStyle == ui::StatusStyle::Arc) {
        drawArcClock(canvas, live);
        return;
    }

    const String batStr = live.battery < 0 ? String("--") : (String(live.battery) + "%");
    const int timeW = ui::textWidth(canvas, live.timeText, ui::Font::Small);
    const int batW = ui::textWidth(canvas, batStr, ui::Font::Small);

    if (live.statusStyle == ui::StatusStyle::Pill) {
        constexpr uint32_t pillBg = 0x151920;
        const uint32_t pillRim = live.charging ? ui::accent : 0x2b3442;
        const int contentW = timeW + 14 + 18 + 12 + batW + 8 + 26;
        const int pillW = std::clamp(contentW + 28, 160, 200);
        const int pillX = 233 - pillW / 2;
        constexpr int pillY = 24, pillH = 30, cy = 39;
        canvas.fillSmoothRoundRect(pillX, pillY, pillW, pillH, pillH / 2, pillBg);
        canvas.drawRoundRect(pillX, pillY, pillW, pillH, pillH / 2, pillRim);
        int x = 233 - contentW / 2;
        const int timeX = x + timeW / 2;
        x += timeW + 14;
        const int wifiX = x + 9;
        x += 18 + 12;
        const int batX = x + batW / 2;
        const int iconX = x + batW + 8;
        ui::label(canvas, live.timeText, timeX, cy, ui::Font::Small, ui::white, pillBg, timeW + 8);
        ui::connectionIcon(canvas, wifiX, cy, live.wifi, live.relayReady || live.ble, pillBg);
        ui::label(canvas, batStr, batX, cy, ui::Font::Small, live.charging ? ui::accent : ui::muted, pillBg, 58);
        drawBatteryGlyph(canvas, iconX, cy, live.battery, live.charging, pillBg);
        if (live.dnd) ui::icon(canvas, ui::Icon::Moon, 233, 12, 12, ui::accent, ui::black);
        return;
    }

    if (live.dnd) ui::icon(canvas, ui::Icon::Moon, 233, 14, 14, ui::accent, ui::black);
    const auto layout = ui::statusLayout(timeW, batW);
    ui::label(canvas, live.timeText, layout.dateX, 36, ui::Font::Small, ui::muted, ui::black);
    ui::connectionIcon(canvas, layout.wifiX, 36, live.wifi, live.relayReady || live.ble, ui::black);
    ui::label(canvas, batStr, layout.batteryX, 36, ui::Font::Small, live.charging ? ui::accent : ui::muted, ui::black, 58);
    drawBatteryGlyph(canvas, layout.batteryIconX, 36, live.battery, live.charging, ui::black);
}

void home(M5Canvas& canvas, const ui::HomeMenu& menu, const HomeLive& live, uint32_t age) {
    const float progress = std::min(1.0f, float(age) / 180.0f);
    const float settle = 1.0f - (1.0f - progress) * (1.0f - progress);
    switch (menu.layout) {
    case ui::HomeLayout::Grid: drawGridHome(canvas, menu, live, settle); break;
    case ui::HomeLayout::Carousel: drawCarouselHome(canvas, menu, live, settle); break;
    case ui::HomeLayout::List: drawListHome(canvas, menu, live, settle); break;
    case ui::HomeLayout::Radial: drawRadialHome(canvas, menu, live, settle); break;
    }
    statusBar(canvas, live);
}

void row(M5Canvas& canvas, ui::Rect bounds, const String& title, ui::Icon icon, const String& detail, bool selected) {
    const uint32_t fill = selected ? ui::accent : ui::surface, color = selected ? ui::ink : ui::white;
    const int y = bounds.y + bounds.height / 2;
    canvas.fillSmoothRoundRect(bounds.x, bounds.y, bounds.width, bounds.height, 32, fill);
    ui::icon(canvas, icon, bounds.x + 35, y, 35, selected ? ui::ink : ui::accent, fill);
    ui::label(canvas, title, 247, detail.length() == 0 ? y : y - 13, ui::Font::Body, color, fill, 204);
    if (detail.length() != 0) ui::label(canvas, detail, 247, y + 17, ui::Font::Small, selected ? ui::ink : ui::muted, fill, 204);
    ui::icon(canvas, ui::Icon::Next, bounds.x + bounds.width - 19, y, 18, selected ? ui::ink : ui::muted, fill);
}

void pages(M5Canvas& canvas, int page, int totalPages) {
    ui::circleButton(canvas, ui::pagePrevious, ui::Icon::Back, 36, ui::surface, ui::navigation);
    ui::circleButton(canvas, ui::pageNext, ui::Icon::Next, 36, ui::surface, ui::navigation);
    ui::label(canvas, String(page + 1) + " / " + String(totalPages), 233, 387, ui::Font::Small, ui::muted, ui::black, 70);
}

void notice(M5Canvas& canvas, const String& title, const String& detail, ui::Icon icon) {
    const auto card = ui::noticeCard;
    const uint32_t fill = ui::selectionSurface, shadow = blend(fill, ui::black, 160);
    canvas.fillSmoothRoundRect(card.x - 3, card.y + 5, card.width + 6, card.height + 6, 31, shadow);
    canvas.fillSmoothRoundRect(card.x, card.y, card.width, card.height, 28, fill);
    ui::icon(canvas, icon, card.x + 36, card.y + card.height / 2, 37, ui::accent, fill);
    ui::label(canvas, title, card.x + 175, card.y + (detail.length() == 0 ? 42 : 29), ui::Font::Body, ui::white, fill, 212);
    if (detail.length() != 0) ui::label(canvas, detail, card.x + 175, card.y + 57, ui::Font::Small, ui::muted, fill, 212);
}
}
