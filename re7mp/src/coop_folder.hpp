#pragma once
// (12.158) CO-OP SAVES IN A FOLDER OF THEIR OWN (docs/superpowers/specs/2026-12-17-coop-saves-design.md).
// RE7's engine can be told which folder it saves in (the Lua script does that once, as RE7 starts). The single-player folder win64_save is only ever READ here; the co-op
// saves are in win64_save_coop beside it. Nothing that is already in the co-op folder is replaced.
// Why not swap the files: Steam Cloud downloads every save that was taken out of the folder again before RE7 starts (tested 17 Dec).
// Portable (std::filesystem only) so it can be tested anywhere.
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "save_sync.hpp"

namespace re7mp {

struct SaveRow {
    std::string file;  // "data003Slot.bin"
    int slot = 0;      // 0 = the autosave (data000.bin)
    std::filesystem::file_time_type when{};
};
struct CopyOutcome {
    bool ok = false;
    std::string why;  // in words, when !ok
    int placed = -1;  // copy_to_coop: the slot it went into
};

// <...>/userdata/<id>/418370/remote/win64_save -> <...>/remote/win64_save_coop. Empty for a path of any other shape (RE7 would not find a folder made there).
std::filesystem::path coop_dir_for(const std::filesystem::path& save_dir);
// The first-time window was answered and everything it asked for was copied.
bool coop_dir_ready(const std::filesystem::path& coop_dir);
// The autosave and the manual saves in a folder, by slot.
std::vector<SaveRow> save_rows(const std::filesystem::path& dir);
// (13.181, 1 Jan, the owner: "make sure that only 15 saves can be put in the co op saves folder") AT MOST kMaxSlot (15) MANUAL SAVES; the autosave comes on top. RE7's Load screen shows no more: a 16th would lie there unseen.
// Whatever does not fit is not copied, and that is said. Nothing is ever deleted or replaced to make room.
int manual_saves(const std::filesystem::path& dir);     // how many are in a folder (the autosave is not counted)
int room_for_saves(const std::filesystem::path& dir);   // how many more fit
// Put in by hand under a number above 15: RE7 never shows these. They stay where they are, and Steam is not told about them.
std::vector<std::string> saves_past_limit(const std::filesystem::path& dir);
// The first time: makes the co-op folder and copies the ticked saves, and the options and unlocks (data00-N.bin), into it.
CopyOutcome prepare_coop_dir(const std::filesystem::path& save_dir, const std::vector<std::string>& ticked);
// (13.91) The same into any other save folder of this account (a local player's): the ticked saves of `from`, and its options and unlocks. What is there already stays.
// (13.181) More ticked than fit: nothing at all is copied. A save numbered above 15 gets the lowest free number.
CopyOutcome prepare_saves_dir(const std::filesystem::path& from, const std::filesystem::path& to, const std::vector<std::string>& ticked);
// One more manual save: the same number if that is free in the co-op folder, else the lowest free one (the Load screen lists kMaxSlot).
CopyOutcome copy_to_coop(const std::filesystem::path& save_dir, int slot);

// (13.182, 1 Jan, the owner: "add a save delete option in the saves menu") Before a co-op save is deleted it is copied into `into` (a folder of its own, made here) and read back; its name there, or empty and `why` when that
// did not work: then nothing may be deleted. Only a save of a folder called win64_save_coop (or a local player's, win64_save_coop...), never one of win64_save.
std::filesystem::path keep_before_delete(const std::filesystem::path& coop_dir, int slot, const std::filesystem::path& into, std::string& why);

// (12.159) The files in the co-op folder that are not in Steam's own list (remotecache.vdf beside "remote"). RE7 sees only what is in that list.
std::vector<std::string> saves_steam_misses(const std::filesystem::path& coop_dir);

// Who each co-op save was made with (a CoopManifest). One file per Steam account: the data folder is the game's, and two accounts can share a PC.
std::filesystem::path coop_notes_file(const std::filesystem::path& data_dir, const std::filesystem::path& coop_dir);
// (12.160) Who a copied save was made with: the older list knows it by its content. Fills in what `notes` does not know yet; returns how many names were added.
int carry_partners(const CoopManifest& older, const std::filesystem::path& coop_dir, CoopManifest& notes);
// (13.155) CO-OP SAVES THAT WENT INTO THE SINGLE-PLAYER FOLDER. Until 13.119 (v0.13 alpha 89) RE7 read its saves before the script could name the other folder on some PCs: every co-op save landed in win64_save, was noted
// there as made with the other player, and after the update the Load screen showed the real co-op folder, days behind ("our saves are way back"). These are the slots whose file is still the one that was noted and that is
// in no slot of the co-op folder. Reads only.
std::vector<int> strayed_saves(const CoopManifest& older, const std::filesystem::path& save_dir, const std::filesystem::path& coop_dir);
// (13.114) WHAT A SAVE WAS PLAYED ON. The script says it when RE7 has finished saving (re7mp_saved.json: bal, diff, run); it is noted for the files written within kSavedWithinS of that.
struct SavedInfo { std::string balance, run, seed; int difficulty = -1; std::filesystem::file_time_type at{}; bool have = false; };
constexpr int kSavedWithinS = 20;
SavedInfo read_saved_info(const std::filesystem::path& file);
std::string save_stamp(const SaveRow& row);
bool note_saved_info(const SavedInfo& info, const std::vector<SaveRow>& rows, CoopManifest& notes);  // true: something was added
// The entry that still belongs to this file, or nullptr ("not tracked").
const CoopEntry* tracked(const CoopManifest& notes, const SaveRow& row);
std::string played_on(const CoopEntry* e);  // "Two players, Madhouse"; "" = not tracked
// (13.138) "BioRand seed 1234", "BioRand"; "" = no seed, or not known
std::string seed_of_save(const CoopEntry* e);
// (12.160) re7mp_coop_labels.json for the script: each save's slot, who it was made with, and when it was really saved ("2026-12-02 23:01:35", local time). RE7's Load screen shows
// the time Steam was given the file, which for a copied save is the time of the copy.
bool write_coop_labels(const std::filesystem::path& data_dir, const std::filesystem::path& coop_dir, const CoopManifest& notes);
// re7mp_saveset.json, which the script reads as RE7 starts: {"coop":true,"time":<unix seconds>}. An old time means the launcher is gone, and the script ignores it.
bool write_saveset_flag(const std::filesystem::path& data_dir, bool coop, int64_t unix_seconds);
// (13.119) The script's answer (the text of re7mp_savefolder.json): 1 = RE7 uses the co-op folder, 0 = it does not, -1 = not decided yet ("waiting":true: RE7 has to read its saves again) or not readable.
int save_folder_answer(const std::string& json);

}  // namespace re7mp
