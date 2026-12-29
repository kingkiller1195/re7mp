#pragma once
// (13.17) THE PICTURE IN THE BANNER. The launcher carries no art of the games. Steam keeps a wide picture of every game in the player's library on their own PC
// (<Steam>\appcache\librarycache\<app id>\library_hero.jpg, 1920 x 620; newer Steam clients put it one folder deeper), and the banner shows that one. Not there (a game that is not
// in the library, Steam never opened its page, another store): no picture, and the banner is the plain dark band it was before.
#include <cstdint>
#include <filesystem>
#include <vector>

namespace re7mp {

struct BannerArt {
    int w = 0, h = 0;
    std::vector<uint32_t> px;  // 0x00RRGGBB, top row first
    bool ok() const { return w > 0 && h > 0 && px.size() == static_cast<size_t>(w) * static_cast<size_t>(h); }
};

// Steam's picture of a game under one Steam folder, or an empty path.
std::filesystem::path find_library_hero(const std::filesystem::path& steam_root, uint32_t app_id);
// Reads a picture file with Windows' own decoder (WIC). COM has to be started on this thread. An empty picture when it cannot be read.
BannerArt load_banner_art(const std::filesystem::path& file);
BannerArt load_banner_art(const void* data, size_t size, bool see_through = false);  // (13.132) the same from memory

}  // namespace re7mp
