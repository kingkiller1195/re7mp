#pragma once
// One install, start to finish (9.45). install_mod() checks the REFramework in the game folder against the version this
// mod is tested with, asks before installing it, then puts the Lua script, the built-in clips and settings and (when the
// pack is at hand) the full character models where they belong. The updater uses the same pieces, so a new
// program always brings its own script. Everything here is portable code behind HttpClient and an `ask` callback, so it
// is tested without Windows; the window only calls it and prints `lines`.
#include <filesystem>
#include <functional>
#include <string>
#include <cstdint>
#include <vector>

#include "updater.hpp"

namespace re7mp {

// What a program (or a downloaded update) carries for the game folder.
struct ModFiles {
    std::string lua;       // -> reframework/autorun/re7mp.lua
    std::string defaults;  // -> reframework/data/re7mp/defaults.json (may be empty)
    std::vector<uint8_t> models_zip;  // (10.13) the full character models, packed in the exe (resource 103); empty = none carried
    std::string friend_lua;  // (12.157) addons/friend.lua (resource 105): Ethan's friend, refreshed by "Install / update mod" when it is there, like the probe
    std::string vr_lua;      // (13.36) addons/vr.lua (resource 106): the VR add-on, refreshed while it is there, put in while vr_wanted
    bool vr_wanted = false;  // (13.36) the "VR support" box is ticked: a missing VR add-on is put in
    std::string probe;     // (12.54) tools/probes/re7mp_probe.lua (resource 104): installed only with the developer button; "Install / update mod" refreshes it when it is there
};

// ---- (12.54, 4 Dec: "make the re7 probe a part of the exe and any future probing gets written to it, then mark it as a developer tool in the exe with a seperate button")
// The probe is a separate, read-only REFramework script (reframework/autorun/re7mp_probe.lua) so re7mp.lua does not grow with research code. These only put it in, take it
// out, or tell whether it is there. Lines for the log are added to `lines`.
std::filesystem::path probe_path(const std::filesystem::path& game_dir);
bool probe_installed(const std::filesystem::path& game_dir);
bool install_probe(const std::filesystem::path& game_dir, const std::string& probe, std::vector<std::string>& lines);
bool remove_probe(const std::filesystem::path& game_dir, std::vector<std::string>& lines);
// (12.65) true when the installed probe is byte for byte this program's copy
bool probe_up_to_date(const std::filesystem::path& game_dir, const std::string& probe);

// ---- (12.157, 17 Dec, the owner: "offload ethans friend feature to a seperate installable lua from the exe since most people wont use it")
// addons/friend.lua (resource 105) goes to reframework/autorun/re7mp/friend.lua: a subfolder, so REFramework does not run it by itself; re7mp.lua loads it. Never added by
// "Install / update mod", only refreshed when it is there.
std::filesystem::path friend_path(const std::filesystem::path& game_dir);
bool friend_installed(const std::filesystem::path& game_dir);
bool friend_up_to_date(const std::filesystem::path& game_dir, const std::string& script);
bool install_friend(const std::filesystem::path& game_dir, const std::string& script, std::vector<std::string>& lines);
bool remove_friend(const std::filesystem::path& game_dir, std::vector<std::string>& lines);

// ---- (13.36, 21 Dec, the owner: "make the vr additions a seperate lua like ethans friend that uninstalls and reinstalls when the vr part of the exe is ticked and updates on auto update
// for any fixes") addons/vr.lua (resource 106) goes to reframework/autorun/re7mp/vr.lua; re7mp.lua loads it. The "VR support" box installs it when ticked and removes it when unticked;
// "Install / update mod" (and with it the launcher's own update) refreshes it when it is there and puts it in when the box is ticked (ModFiles::vr_wanted).
std::filesystem::path vr_path(const std::filesystem::path& game_dir);
bool vr_installed(const std::filesystem::path& game_dir);
bool vr_up_to_date(const std::filesystem::path& game_dir, const std::string& script);
bool install_vr(const std::filesystem::path& game_dir, const std::string& script, std::vector<std::string>& lines);
bool remove_vr(const std::filesystem::path& game_dir, std::vector<std::string>& lines);

// ---- REFramework ----------------------------------------------------------------------------------

enum class RefwVerdict {
    Correct,       // installed by this program, at the version the mod is tested with
    Missing,       // no dinput8.dll
    OtherVersion,  // installed by this program, at another version
    Unknown,       // a dinput8.dll this program did not install: its version can't be told
};

struct RefwCheck {
    RefwVerdict verdict = RefwVerdict::Missing;
    std::string found;   // the tag we installed, for OtherVersion
    std::string wanted;  // kReframeworkTag
    std::string text;    // one plain-English line for the log
};

// (12.53) `wanted`: the REFramework to have (the newest nightly, else kReframeworkTag). ANY nightly this program installed counts as ready (they come out several times
// a day; a newer one is only mentioned), and so does a nightly when only the stable tag could be asked for.
RefwCheck check_reframework(const std::filesystem::path& game_dir, const std::string& wanted = kReframeworkTag);

// ---- the full character models (Nexus RE7 mod 86 by AfroJackX) -------------------------------------
// The mod's Permissions page lets others use its assets without permission or credit (not in anything sold or earning
// donation points, and not converted to other games), but not upload the file itself to other sites. So the assets
// ship inside re7mp's own folder (modpack/third-person-full-models/natives/...), with credit to the author anyway, and
// the installer also accepts the author's zip from Downloads. They are never used for RE8 or any other game.
// (10.13) The exe carries the pack itself (ModFiles::models_zip, built by tools/pack_models.py), so a player downloads nothing: the order is the
// embedded pack, then a modpack folder beside the program, then the author's zip in Downloads.

constexpr const char* kModelsName = "Third Person Full Model Placeholders";
constexpr const char* kModelsPage = "https://www.nexusmods.com/residentevil7/mods/86?tab=files";
// (12.41) VR Reloaded (Andyalpa): its files may not be shipped, so the launcher only links to its page (the button next to the VR support box).
// (13.97) Is it in this folder? It brings a dinput8.dll and a re8_vr.lua of its own that belong together: "Install / update mod" leaves them alone. Told by the names of two of its scripts.
bool vr_reloaded_installed(const std::filesystem::path& game_dir);
constexpr const char* kVrReloadedPage = "https://www.nexusmods.com/residentevil7/mods/309";
constexpr const char* kModelsProbe = "natives/stm/coop/character/player/pl2000/pl2001/pl2001.mesh.220128762";

// <dir>/modpack/third-person-full-models for the first dir that has it (with a natives folder inside). Empty if none.
std::filesystem::path find_model_folder(const std::vector<std::filesystem::path>& dirs);

// The newest zip in `dirs` whose name starts with kModelsName and that has a natives folder. Empty path if none.
std::filesystem::path find_model_pack(const std::vector<std::filesystem::path>& dirs);

struct ModelPackResult {
    bool ok = false;
    int written = 0;        // files put in place
    int unchanged = 0;      // files that were already exactly this
    int models_moved = 0;   // meshes and materials placed under natives/stm/coop
    std::string message;
};

// The same placement from a folder that holds a natives folder (the pack shipped with re7mp).
ModelPackResult install_model_folder(const std::filesystem::path& game_dir, const std::filesystem::path& folder);

// Unpacks the zip in memory (every checksum verified) and writes its natives files into the game folder. Meshes and
// materials (.mesh, .mdf2) under natives/stm/character, ch8 and ch9 go under natives/stm/coop, so the player's own
// first-person body is not replaced (the same layout the other developer's installer uses). Textures stay at their own
// paths. Names that could escape the game folder are skipped.
ModelPackResult install_model_pack(const std::filesystem::path& game_dir, const std::vector<uint8_t>& zip);

// REFramework only reads loose files when its Loose File Loader is on (re2_fw_config.txt). Returns false when the file
// could not be written. `note` says what was done.
bool enable_loose_file_loader(const std::filesystem::path& game_dir, std::string& note);

// ---- the one install ------------------------------------------------------------------------------

struct InstallOptions {
    // Asked when REFramework is missing or not the tested version. true = install it now. Left empty, or when
    // prompt_refw is false, nothing is downloaded: the check is only reported.
    std::function<bool(const std::string& title, const std::string& question)> ask;
    bool prompt_refw = true;
    bool refw_dll_only = false;  // re7mp.ini: reframework_files=dll
    bool refw_nightly = false;   // (12.53) ask GitHub for the newest REFramework nightly and install that (the launcher sets it; off = the tested stable kReframeworkTag)
    bool install_models = true;  // use the pack in the program, a shipped folder, or the author's zip, when found
    std::vector<std::filesystem::path> model_dirs;  // where to look (next to the program, Downloads)
    Progress progress;                              // REFramework download
};

struct InstallReport {
    bool ok = false;                // the script is in place (also when REFramework still has to be installed)
    bool refw_ready = false;        // REFramework at the tested version is there afterwards
    bool refw_installed_now = false;
    bool lua_changed = false;
    std::string lua_before, lua_after;  // build labels ("9.44" -> "9.45")
    bool models_installed = false;
    std::vector<std::string> lines;     // for the log, in order
};

InstallReport install_mod(HttpClient& http, const std::filesystem::path& game_dir, const ModFiles& files,
                          const InstallOptions& opt);

// Writes the script and the defaults, reporting what changed ("build 9.44 -> 9.45"). Returns false only when the script
// could not be written.
bool install_script_files(const std::filesystem::path& game_dir, const ModFiles& files, std::vector<std::string>& lines,
                          bool* changed = nullptr);

// When a script is already installed, brings it (and the defaults) up to date quietly. Nothing is installed for the first time
// and nothing is downloaded. Returns true when something was written. (The window uses
// check_mod_files and the whole install instead, so REFramework is checked too: 13.14.)
bool refresh_existing_install(const std::filesystem::path& game_dir, const ModFiles& files, std::vector<std::string>& lines);

// ---- (13.14) is the mod in the game folder the one this program carries? ---------------------------
// 20 Dec, the owner: "make sure that after an update or install in the launcher the launcher will automatically install/update the scripts and check the framework to prevent
// issues like scripts being out of date while the launcher is new". Only reads; the window decides what to do about it (keep_mod_current in gui_win.cpp).
enum class ModFilesState {
    Current,  // the script, the defaults (and Ethan's friend, when it is installed) are this program's copies
    Missing,  // no re7mp.lua there
    Older,    // something is older than, or not the same as, this program's copy
    Newer,    // the script there has a higher build number (a test build put in by hand, or an older launcher opened)
};
struct ModFilesCheck {
    ModFilesState state = ModFilesState::Missing;
    std::string there, here;  // build labels
};
ModFilesCheck check_mod_files(const std::filesystem::path& game_dir, const ModFiles& files);

// "13.8" < "13.13" < "13.13b" < "13.14": -1, 0 or 1. A label that does not start with a number counts as the oldest.
// (13.100) "13.99" < "13.991" < "13.9991" < "13.999994" < "13.100" < "13.101".
int compare_builds(const std::string& a, const std::string& b);

// ---- updating the program -------------------------------------------------------------------------

struct UpdateApply {
    bool ok = false;
    std::string err;
    std::vector<std::string> lines;
};

// Swaps in the new program and then installs the script that came with it into `game_dir` (skipped when it is empty or
// the package has no script). If the swap fails nothing else is touched, so the script and the program never disagree.
UpdateApply apply_update_package(const std::filesystem::path& current_exe, const UpdatePackage& pkg,
                                 const std::filesystem::path& game_dir);

}  // namespace re7mp
