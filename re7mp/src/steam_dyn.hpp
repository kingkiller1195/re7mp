// (10.10) STEAM on Windows: the ISteamApi (steam_api.hpp) implemented with LoadLibrary on a steam_api64.dll and Valve's "flat" C interface.
// Only the Windows exe uses this; the tests use a mock and the Linux command-line build has no Steam.
// (10.13) One Steam connection for the whole exe, started once and kept (the friends menu and the link used to start and shut Steam down in turn), and
// the app id it runs as is a parameter: 480 (Spacewar, the id every Steam program without its own uses) by default. As 418370 the exe and the game were
// the same "program" to Steam on the same account, and a request from the other player could be handed to the game, which ignores it.
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "steam_api.hpp"

namespace re7mp {

constexpr int kSteamAppIdDefault = 480;      // Spacewar: free for every Steam account
constexpr int kSteamAppIdRe7 = 418370;       // Resident Evil 7 (what a friend who is playing it shows as)

// `dirs` are the folders to look for steam_api64.dll in, best first (the RE7 folder, then Steam's own folder). Nothing is loaded until init().
std::unique_ptr<ISteamApi> make_steam_api_dynamic(const std::vector<std::filesystem::path>& dirs, int app_id = kSteamAppIdDefault);

// The friends list for the window's "Pick a Steam friend" menu. Uses the exe's one Steam connection (started here if it is not yet). Empty (with `err`)
// when Steam cannot be reached. (Used only when no transport is running; while one is, its own interface is asked.)
std::vector<SteamFriendInfo> steam_friends_once(const std::vector<std::filesystem::path>& dirs, std::string& err, int app_id = kSteamAppIdDefault);
// (13.88) The medium (64 x 64) Steam picture of any player, friend or not (a lobby has friends of the host too), read with the connection that is already open: never starts Steam.
// false = not here yet (Steam was asked for it: try again a second later), or no Steam connection.
bool steam_avatar_now(uint64_t id, SteamFriendInfo& out);
// (13.207) Steam's voice calls for the proximity voice chat (voice_win.cpp), on the connection that is already open. record: err says why not. read: one packed piece, false = nothing now.
bool steam_voice_ready();
bool steam_voice_record(bool on, std::string& err);
bool steam_voice_read(std::vector<uint8_t>& out);
bool steam_voice_unpack(const std::vector<uint8_t>& packed, int rate, std::vector<int16_t>& pcm);
bool steam_invite_once(const std::vector<std::filesystem::path>& dirs, int app_id, uint64_t friend_id, const std::string& connect, std::string& err);  // (12.120)

// (12.159) TELLS STEAM ABOUT SAVES THAT WERE COPIED INTO A FOLDER. RE7 does not look in its save folder: it asks Steam which files there are (17 Dec: 11 copied saves in the folder,
// the Load screen showed only the one RE7 had written itself, and Steam's list had only that one). Each data*.bin in `coop_dir` that Steam does not list is written through Steam,
// with the content it already has. Runs as RE7, so it must be a process of its own (the launcher's connection is another app id) and RE7 must be closed.
enum SaveListResult { kSavesListed = 0, kSavesNoSteam = 2, kSavesOtherAccount = 3, kSavesNotWritten = 4, kSavesChanged = 5, kSavesOtherFolder = 6 };
// (13.182) remove: one file of that folder ("data003Slot.bin") that Steam is to delete, here and in the cloud, instead of listing anything: taken out by hand only, Steam would bring it back before RE7 starts.
int steam_list_saves(const std::vector<std::filesystem::path>& dirs, const std::filesystem::path& coop_dir, uint32_t account, const std::string& remove = {});

}  // namespace re7mp
