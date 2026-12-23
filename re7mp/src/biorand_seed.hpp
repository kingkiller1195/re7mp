#pragma once
// (13.55, 23 Dec) BIORAND SEEDS (stage R1 of docs/BIORAND.md): is this ZIP a BioRand 7 seed, what is in it, put it into the RE7 folder, take exactly those files out
// again, and say whether two players have the same one.
//
// What a seed is (read in BioRand's own source, github.com/biorand/re7 at da783a32a1, 5 Nov 2026; nothing of it is used here): the "Patch" ZIP holds, for the folder with
// re7.exe, re_chunk_000.pak.patch_001.pak (the seed), usually patch_002 (shared pictures and models), reframework/autorun/BioRand7.lua with its BioRand7/ folder, and
// reframework/data/BioRand7/config.json + spawn_groups.json; beside them logs, spoilers and a config.json for reading, which the game does not need.
//
// WHERE THE SECOND PAK GOES. Steam's own file list for RE7 has re_chunk_000.pak.patch_002.pak to patch_008.pak, all 0 bytes; patch_001 is not in it. BioRand's guide has the
// player overwrite the empty 002. We never overwrite a file of the game. Read in re7.exe (0x2510de0): the game tries patch_000, 001, 002 ... 099 and stops at the first number
// ABOVE 0 that cannot be opened (an empty file cannot: its first 16 bytes are asked for); 000 may be missing. The later number wins. So with the empty 002 there, only 000 and
// 001 are ever read: the seed goes to 001 and the shared files to 000. That order only matters for a file that is in both, and then this refuses (the two PAKs of a seed never
// share one: BioRand leaves the shared copy out). READ IN THE CODE (13.60: read a second time, with the order and the search: docs/BIORAND.md), NOT TRIED IN THE GAME.
//
// Safety: only the names listed in wanted_name() are ever written, never over a file that is there; the list of what was written (names, sizes, SHA-256) is kept in
// reframework/data/re7mp_biorand.json, which the game script reads as well; an install that stops half-way is undone, now or at the next start; only unchanged files are deleted.
// (13.60) One launcher at a time (a lock file); a file never gets a name that is taken; a changed script or settings file is kept under another name when the seed is taken out.
// Nothing here knows about windows or threads (tests/core_tests.cpp, test_biorand_seed).
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace re7mp {

std::string sha256_hex(const uint8_t* data, size_t n);
// The SHA-256 of a file, read in pieces. False when it cannot be read.
bool sha256_file(const std::filesystem::path& p, std::string& hex, uint64_t& size);

struct SeedFile {
    std::string path;  // under the RE7 folder, with '/': "reframework/autorun/BioRand7.lua"
    uint64_t size = 0;
    std::string sha;
    std::vector<uint8_t> data;  // only while a ZIP is being installed
    std::filesystem::path from;  // (13.66) or: the contents lie in this file, on the way in from the host (never in memory)
};

// What a seed's settings say, in words for players.
struct SeedAbout {
    std::vector<std::string> shuffles;     // "items", "key items" ...
    std::vector<std::string> unsupported;  // parts that do not work in co-op yet
};

struct SeedPack {
    bool ok = false;
    std::string err;          // for the player, when not ok
    std::string seed;         // the seed number as text; "" = the ZIP does not say
    std::string fingerprint;  // 16 hex digits
    std::vector<SeedFile> files;
    std::vector<std::string> left_out;  // names in the ZIP that are not installed (logs, spoilers)
    bool has_scripts = false;
    bool paks_apart = true;  // the PAKs share no file (needed for the 000 / 001 order)
    uint64_t bytes = 0;
    SeedAbout about;
};

// Checks a ZIP held in memory and unpacks what would be installed. Never touches the disk.
SeedPack read_seed_zip(const std::vector<uint8_t>& zip);

// ---- (13.66) the host's seed for everybody else: what is offered, and what came (seed_share.hpp carries it) -----------------
// Sent are the INSTALLED files, not a copy of the ZIP: a copy would take the same space again on the host's drive, and the ZIP's logs and settings name the person who made the seed. The one
// installed file that can name somebody (config.json: "username", "tags") is sent without those two; the check code never counted them, so it stays the same.
struct SeedOffer {
    uint32_t id = 0;  // from the text below, so it stands for exactly this list
    std::string seed, fingerprint;
    std::vector<SeedFile> files;  // (names, sizes, SHA-256; the host's own: `from` or `data` as well, never sent)
    uint64_t bytes = 0;
    std::vector<std::filesystem::file_time_type> when;  // (host) a file that was written since is not sent
    bool has_scripts() const;
};
// The offer for the seed this program put in. Reads every file and compares it with the list: not on the window's thread. False with a reason when it may not be sent.
bool offer_of_installed(const std::filesystem::path& game_dir, SeedOffer& out, std::string& why);
std::string seed_offer_text(const SeedOffer& o);
// As strict as the check of a ZIP: the names of wanted_name(), each once, the same limits of size, at least one PAK. `why` is for the player.
bool parse_seed_offer(const std::string& text, SeedOffer& out, std::string& why);
// Are these BioRand's own scripts? They are the same files in every seed of one BioRand version (only the PAKs and the two .json files differ), so their SHA-256 can be compared with those of the
// versions known here. Returns the names that are not known; `scripts` = how many there are.
std::vector<std::string> unknown_seed_scripts(const std::vector<SeedFile>& files, int& scripts);
// The files that came, named "0", "1" ... in `dir`: sizes, SHA-256 against the offer, then every check a ZIP gets. The PAKs stay on the disk.
SeedPack read_seed_folder(const std::filesystem::path& dir, const SeedOffer& offer);

// The newest BioRand 7 "Patch" ZIP in a folder (Downloads), or an empty path: only names like biorand-re7-123.zip are looked at, and of those only the list of names at the end of the file.
std::filesystem::path find_seed_zip(const std::filesystem::path& dir, const std::string& not_this_seed);

// Where the PAKs of a seed can go in this folder. numbers[i] is for the i-th PAK (lowest number of the ZIP first).
struct PakSlots {
    bool ok = false;
    std::vector<int> numbers;
    std::string why;
};
PakSlots choose_pak_slots(const std::filesystem::path& game_dir, size_t count, bool paks_apart, const std::vector<std::string>& going = {});  // (13.66) `going`: names that will be gone by then
std::string pak_patch_name(int number);  // 1 -> "re_chunk_000.pak.patch_001.pak"

enum class SeedState {
    None,    // no seed
    Ours,    // put in by this program, every file still there
    Broken,  // put in by this program, but half-way, or files are missing or changed size
    ByHand,  // BioRand's files are there, not put in by this program
};
struct InstalledSeed {
    SeedState state = SeedState::None;
    std::string seed, fingerprint;  // fingerprint "" = not worked out
    std::string text;               // one line for the page
    SeedAbout about;
    std::vector<SeedFile> files;    // (Ours, Broken) the list that was kept
    std::vector<std::string> dirs;  // folders this program made for it
    std::string foreign_pak;        // a PAK patch with something in it that is not the seed's: another mod, or an update of the game (13.60: also looked for with a seed of ours in)
};
std::filesystem::path seed_record_path(const std::filesystem::path& game_dir);
// `deep`: a seed that was put in by hand gets its fingerprint worked out (reads its PAKs: not on the window's thread) and noted for the game script. (13.60) One that this program put in has its
// contents compared with the list.
InstalledSeed installed_seed(const std::filesystem::path& game_dir, bool deep);

struct SeedHooks {
    std::function<bool()> game_running;  // true = refuse
    int fail_after = -1;                 // tests only: writing stops with an error after this many files
    bool die_after_fail = false;         // tests only: ... and nothing is undone, as after a power cut
    std::function<uint64_t(const std::filesystem::path&)> free_space;  // (13.66) tests only: empty = the drive is asked
    bool no_links = false;               // (13.66) tests only: a drive without hard links
};
struct SeedResult {
    bool ok = false;
    std::string message;             // for the player
    std::vector<std::string> lines;  // for the log
};
// Puts a checked ZIP in (its data is used up). Refuses while the game runs, over any existing file, with a seed in already, or without a free PAK place.
SeedResult install_seed(const std::filesystem::path& game_dir, SeedPack& pack, const SeedHooks& hooks);
// (13.66) Our own seed that is in goes out, `pack` goes in. Everything that can be known before (free space, the places of the PAKs, files in the way) is asked BEFORE the old one is touched.
SeedResult replace_seed(const std::filesystem::path& game_dir, SeedPack& pack, const SeedHooks& hooks);
// Takes out the files this program put in, each only when it is unchanged.
SeedResult remove_seed(const std::filesystem::path& game_dir, const SeedHooks& hooks);
// An install that was cut off (the program or the PC stopped) is undone. True when there was one; the result says how it went.
bool recover_seed(const std::filesystem::path& game_dir, const SeedHooks& hooks, SeedResult& out);

// ---- the same seed on both sides -------------------------------------------------------------------

struct SeedNote {
    std::string state;  // "none", "in", "unread"; "" = nothing was ever heard (an older version)
    std::string seed, fingerprint;
};
SeedNote note_of(const InstalledSeed& s);

enum class SeedMatch {
    NoSeeds,      // nobody has one
    Same,
    OnlyMe,       // I have one, they have none
    OnlyThem,
    OtherSeed,    // other seed numbers
    OtherFiles,   // the same number, other files (other settings, another BioRand version)
    NotChecked,   // one of the two could not be read: said, never blocked
    Unknown,      // I have one, and their version says nothing about seeds
};
SeedMatch compare_seeds(const SeedNote& mine, const SeedNote& theirs);
bool seeds_clash(SeedMatch m);  // the clear mismatches: a new game is not started with these (the game script holds it)
std::string seed_match_text(SeedMatch m, const std::string& who, const SeedNote& mine, const SeedNote& theirs);  // "" for NoSeeds
std::string seed_row_note(SeedMatch m);  // a few words behind a player's row in the lobby list, "" = nothing to say

// Launcher to launcher (never handed to the script; an older launcher hands it to its script, which has no handler for it): "seed|1|<whose id>|<state>|<seed>|<fingerprint>".
// Each says its own to the host, the host says everybody's to everybody.
constexpr uint16_t kMsgSeed = 65006;
std::string seed_msg_text(uint64_t whose, const SeedNote& n);
bool parse_seed_msg(const std::string& s, uint64_t& whose, SeedNote& n);

// ---- the page's words (plain text for players) -----------------------------------------------------

std::string seed_page_heading();
std::string seed_page_text();
constexpr char kBioRandSite[] = "https://re7.biorand.net";  // (13.66) opened in the browser by the first button; nothing is ever fetched from it by this program
std::string seed_site_button();
std::string seed_site_note();
std::string seed_add_note();
std::string seed_others_note();
std::string seed_add_button();
std::string seed_remove_button();
std::string seed_confirm_text(const SeedPack& pack, const InstalledSeed& now);  // before anything is written
std::string seed_remove_text(const InstalledSeed& now);

}  // namespace re7mp
