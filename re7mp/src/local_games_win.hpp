#pragma once
// (13.91) LOCAL CO-OP, the Windows part: the games of the local players as processes and windows, and which controllers there are. The folders are local_coop.hpp's.
// A game is only ever looked for by the full path of its re7.exe inside a player's copy, so the player's normal game is never closed or moved by any of this.
#include <windows.h>

#include <filesystem>
#include <string>
#include <vector>

#include "local_coop.hpp"

namespace re7mp {

DWORD local_game_pid(const std::filesystem::path& dir);                       // 0 = that copy does not run
bool start_local_game(const std::filesystem::path& dir, std::string& err);    // without Steam's start (that would open the normal game); Steam itself must be running
bool place_local_game(DWORD pid, const LocalRect& r);                         // borderless at r; true when it is there already. Never waits for the game's window
void front_local_game(DWORD pid);
DWORD front_pid();                                                            // whose window is in front
void close_local_game(const std::filesystem::path& dir);                      // asks its window first, then ends it
std::vector<LocalRect> screen_rects(bool whole);                              // the main screen first; whole = under the task bar too
double free_memory_gb();
struct PadSeen { bool there = false; bool pressed = false; };
std::vector<PadSeen> look_at_pads();                                          // four: Xbox controllers and those that act as one

}  // namespace re7mp
