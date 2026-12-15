#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace ui {
enum class HomeLayout : uint8_t { Grid = 0, Carousel = 1, List = 2, Radial = 3 };
inline constexpr std::array<const char*, 4> layoutIds = {"grid", "carousel", "list", "radial"};
inline constexpr std::array<const char*, 4> layoutNames = {"Griglia", "Carosello", "Lista", "Ghiera"};
inline int layoutIndex(std::string_view id) {
    for (size_t i = 0; i < layoutIds.size(); ++i) if (id == layoutIds[i]) return int(i);
    return -1;
}

enum class StatusStyle : uint8_t { Minimal = 0, Pill = 1, Arc = 2 };
inline constexpr std::array<const char*, 3> statusIds = {"minimal", "pill", "arc"};
inline constexpr std::array<const char*, 3> statusNames = {"Minimale", "Pillola", "Arco"};
inline int statusIndex(std::string_view id) {
    for (size_t i = 0; i < statusIds.size(); ++i) if (id == statusIds[i]) return int(i);
    return -1;
}

enum class HomeButtons : uint8_t { NextOpen = 0, PrevNext = 1 };
inline constexpr std::array<const char*, 2> buttonIds = {"next_open", "prev_next"};
inline constexpr std::array<const char*, 2> buttonNames = {"A Avanti · B Apri", "A/B Scorri · Tap"};
inline int buttonIndex(std::string_view id) {
    for (size_t i = 0; i < buttonIds.size(); ++i) if (id == buttonIds[i]) return int(i);
    return -1;
}
}
