#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace music {
enum class Target : uint8_t { Auto = 0, Phone = 1, Usb = 2, HomeAssistant = 3 };
inline constexpr std::array<const char*, 4> targetIds = {"auto", "phone", "usb", "ha"};
inline int targetIndex(std::string_view id) {
    for (size_t i = 0; i < targetIds.size(); ++i) if (id == targetIds[i]) return int(i);
    return -1;
}
enum class Command { Refresh, Play, Pause, Toggle, Next, Previous, VolumeUp, VolumeDown, Mute, Source, Playlists, Playlist };
inline constexpr uint32_t playlistPageSize=8;
struct Playlist { std::string name,uri; };
struct PlaylistPage {
    std::vector<Playlist> items;
    uint32_t offset=0,total=0;
    bool loaded=false;
    bool hasNext() const { return offset+items.size()<total; }
};
struct Playback {
    std::string title, artist, source, app, image, server;
    std::vector<std::string> sources;
    uint32_t positionMs=0, durationMs=0, observedAt=0;
    int volume = -1;
    bool playing=false, available=false, muted=false, phoneRich=false;
    bool canPlay=false, canPause=false, canNext=false, canPrevious=false, canVolume=false, canMute=false, canSource=false, canPlaylist=false;

    uint32_t position(uint32_t now) const {
        const uint64_t elapsed=playing?uint32_t(now-observedAt):0;
        return uint32_t(std::min(uint64_t(positionMs)+elapsed,uint64_t(durationMs)));
    }
    bool fresh(uint32_t now) const { return available && uint32_t(now-observedAt)<15000; }
    bool allows(Command command,uint32_t now) const {
        if(!fresh(now)) return false;
        switch(command) {
        case Command::Play: return canPlay;
        case Command::Pause: return canPause;
        case Command::Toggle: return canPlay || canPause;
        case Command::Next: return canNext;
        case Command::Previous: return canPrevious;
        case Command::VolumeUp:
        case Command::VolumeDown: return canVolume;
        case Command::Mute: return canMute;
        case Command::Source: return canSource;
        case Command::Playlist: return canPlaylist;
        case Command::Playlists: return true;
        case Command::Refresh: return true;
        }
        return false;
    }
};
}
