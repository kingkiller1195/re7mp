#pragma once
// (13.91) LOCAL CO-OP, the Windows part: the games of the local players as processes and windows. The folders are local_coop.hpp's.
// A game is only ever looked for by the full path of its re7.exe inside a player's copy, so the player's normal game is never closed or moved by any of this.
#include <windows.h>

#include <filesystem>
#include <string>
#include <vector>

#include "local_coop.hpp"

namespace re7mp {

DWORD local_game_pid(const std::filesystem::path& dir);                       // 0 = that copy does not run
bool start_local_game(const std::filesystem::path& dir, std::string& err);    // without Steam's start (that would open the normal game); Steam itself must be running
bool place_local_game(DWORD pid, const LocalRect& r, bool passive);           // borderless at r; true when it is there already. Never waits for the game's window. passive = a click does not put it in front
void front_local_game(DWORD pid);
DWORD front_pid();                                                            // whose window is in front
void close_local_game(const std::filesystem::path& dir);                      // asks its window first, then ends it
HWND local_game_window(DWORD pid);                                            // its largest window, nullptr = none yet
// (13.200) The shared picture: a live view of `game` (Windows' own thumbnail of a window, so the game is neither resized nor told) over `area`, black around `picture`. It has a thread of its own and lasts kSharedLastsMs after the
// last call: a launcher that hangs can not leave it there. Clicks go through it and it never takes the keyboard. false = Windows can not do it here.
constexpr DWORD kSharedLastsMs = 1200;
bool show_shared_picture(HWND game, const LocalRect& area, const LocalRect& picture);
void hide_shared_picture();
std::vector<LocalRect> screen_rects(bool whole);                              // the main screen first; whole = under the task bar too
double free_memory_gb();                                                      // what Windows can still promise, a page file it manages grown to its full size (13.95)

}  // namespace re7mp
