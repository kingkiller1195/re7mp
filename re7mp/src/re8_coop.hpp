#pragma once
// (12.31, 29 Nov) The Resident Evil 8 tab, without the GUI. RE8 co-op is croissant's own mod (github.com/xXCroissantXx/RE8-coop, "village-coop"); this program
// does not contain it: it finds the newest release on GitHub when you press Install, downloads the package for THIS computer's system (a .zip with Install.cmd
// for Windows, a .tar.gz with install-linux.sh for Linux / SteamOS) and runs that package's own installer. Everything that can be decided without a window
// is here so the tests can run it (the network is behind HttpClient, as in updater.hpp); gui_win.cpp only shows, asks and starts programs.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "updater.hpp"

namespace re7mp {

constexpr const char* kRe8Repo = "xXCroissantXx/RE8-coop";
constexpr const char* kRe8ReleaseApi = "https://api.github.com/repos/xXCroissantXx/RE8-coop/releases/latest";
constexpr const char* kRe8ReleaseListApi = "https://api.github.com/repos/xXCroissantXx/RE8-coop/releases?per_page=10";
constexpr const char* kRe8ReleasesPage = "https://github.com/xXCroissantXx/RE8-coop/releases";
constexpr int kRe8SteamAppId = 1196590;  // Resident Evil Village on Steam (the same number is in croissant's installer: steamapps/compatdata/1196590)
// What Linux / SteamOS needs in Steam's launch options for REFramework to load under Proton (from croissant's README; the program cannot set it for you).
constexpr const char* kRe8LaunchOption = "WINEDLLOVERRIDES=\"dinput8=n,b\" %command%";

// ---- which system ------------------------------------------------------------------------------------------------------------------------------

// This program is a Windows program. On SteamOS and other Linux it runs through Wine / Proton, and Linux is then the system to install for.
enum class HostOs { Windows, Linux };
const char* host_os_label(HostOs os);  // "Windows" / "Linux / SteamOS"
// re7mp.ini's re8_os= ("windows", "linux", "steamos", "steam deck", "deck", "proton", "wine"; any case). False for "", "auto" or anything else: the program looks.
bool parse_host_os(const std::string& text, HostOs& out);

// ---- what to download --------------------------------------------------------------------------------------------------------------------------

struct Re8Pick {
    bool ok = false;
    ReleaseAsset asset;
    std::string why;  // when !ok: a plain-English line that says what the release has instead
};
// Windows: a .zip that is not for Linux and not source code. Linux / SteamOS: a .tar.gz / .tgz whose name says linux, steamos or deck. Nothing else is ever
// chosen (a Windows player is never given the Linux file, and the other way round); !ok says what the release does have.
Re8Pick choose_re8_asset(const ReleaseInfo& rel, HostOs os);

// The newest release of RE8-coop (releases/latest, or the newest in the list when GitHub has no "latest").
bool fetch_re8_release(HttpClient& http, ReleaseInfo& out, std::string& err);
// Only files of RE8-coop's own releases are downloaded (https://github.com/xXCroissantXx/RE8-coop/releases/download/...), whatever the API says.
bool re8_url_ok(const std::string& url);
// Downloads the asset and checks it: the link, the size GitHub gave, and that it is a zip (Windows) or gzip (Linux) and not a web page.
bool download_re8_asset(HttpClient& http, const ReleaseAsset& asset, HostOs os, std::vector<uint8_t>& bytes, std::string& err, const Progress& progress);

// ---- unpacking and running (Windows) -----------------------------------------------------------------------------------------------------------

// Unpacks a zip into `dest` (every name is checked with zip_safe_name: nothing can land outside `dest`). `names` gets the files written, relative to dest.
bool extract_zip_to(const std::vector<uint8_t>& zip, const std::filesystem::path& dest, std::vector<std::string>& names, std::string& err);
// The shortest of `names` whose last part is `want` ("Install.cmd"), or "".
std::string find_in_names(const std::vector<std::string>& names, const std::string& want);
// A folder name made from a release tag: letters, digits, '.', '-' and '_' stay, anything else becomes '_' ("v0.3" -> "v0.3", "a b/c" -> "a_b_c").
std::string safe_folder_name(const std::string& text);
// A SteamID64: 17 digits starting with 7656119 (what both installers ask for).
bool is_steam_id64(const std::string& text);
// The arguments for Install.cmd: "-FriendId <id>" for a good id, "" otherwise (then the installer asks in its own window). (12.31, 30 Nov) `game_dir`: the folder with
// re8.exe from the tab's folder box; it is added as -GameDir "<folder>", which croissant's installer takes for the case that it cannot find the game itself. A folder
// is left out when its text could be read by cmd.exe as something else (a " % & ^ ! | < > ), and a closing \ is cut off (it would eat the closing quote).
std::string windows_installer_args(const std::string& friend_id, const std::string& game_dir = std::string());
// The game folder as it may be handed to cmd.exe: "" when it should not be (see above).
std::string cmd_safe_game_dir(const std::string& game_dir);

// ---- unpacking and running (Linux / SteamOS, through Wine / Proton) ---------------------------------------------------------------------------------

// '...' for a shell, with any ' inside written as '\'' .
std::string sh_quote(const std::string& text);
// "/home/deck/x y" -> "Z:\home\deck\x y": the Unix folder as this Windows program sees it (Wine maps Z: to /).
std::string unix_to_wine_path(const std::string& unix_path);
// The text of the small shell script the program writes and runs (no window to type in, so nothing is asked): it unpacks the tarball in `dir`, goes into the
// folder it made and runs "bash install-linux.sh --yes --friend-id <id>", all output going to `log_name` in `dir`; its last line is the done-marker below.
// --yes only answers the one question about replacing another mod's dinput8.dll (the old file is kept as dinput8.dll.backup); the program says so first.
// (12.31, 30 Nov) `game_dir_unix`: the game folder as a Unix path (the tab's folder box, turned back with wine_to_unix_path); when it is not empty the script passes
// --game-dir '<folder>' (croissant's install-linux.sh takes it for the case that it cannot find the game itself).
std::string linux_install_script(const std::string& dir, const std::string& tarball_name, const std::string& friend_id, const std::string& log_name,
                                 const std::string& game_dir_unix = std::string());
constexpr const char* kRe8DoneMarker = "== re8 installer finished, exit status ";
// Reads the done-marker from the log text: true when it is there (status gets the number), so the program knows the script ended and how.
bool parse_linux_done(const std::string& log_text, int& status);
// The log text after the first `already` bytes, cut back to whole lines and without the marker line (what to show in the program's log as the script goes).
std::string log_news(const std::string& log_text, size_t& already);

// ---- the game folder, and what the installer left in it (12.31, 30 Nov) ------------------------------------------------------------------------

// What the Resident Evil 8 tab looks at BEFORE it trusts anything it was told: where re8.exe is, and what croissant's installer put next to it (read from his
// install-village-coop.ps1 / install-linux.sh: dinput8.dll, reframework/autorun/coop8_*.lua, reframework/plugins/source/CoopNet.cs). Nothing is written, nothing is run.
constexpr const char* kRe8GameFolderName = "Resident Evil Village BIOHAZARD VILLAGE";  // the folder name under steamapps/common (his installer looks for the same one)

// The folders Steam keeps games in: the Steam folder itself and every library in its libraryfolders.vdf. `vdf_paths_are_unix`: this program runs inside Wine /
// Proton, where the paths in that file (/home/deck/..., /run/media/...) are Unix paths: each is turned into the Z:\... path this program can open.
std::vector<std::filesystem::path> steam_library_roots(const std::filesystem::path& steam_root, bool vdf_paths_are_unix);
// The first library with Resident Evil Village in it (app 1196590's own folder name from its appmanifest, else the usual one), and only when re8.exe is in there.
std::optional<std::filesystem::path> find_re8_in_libraries(const std::vector<std::filesystem::path>& libraries);
bool looks_like_re8(const std::filesystem::path& dir);  // re8.exe is in it

// Turns a path of this Windows program that lies on Wine's Unix drive (Z:\home\deck\x y, or Z:/home/deck/x y) into the Unix path (/home/deck/x y). False for any
// other drive (C:\... lives inside the Wine prefix and has no Unix path this program can name), for a relative path and for an empty one.
bool wine_to_unix_path(const std::string& wine_path, std::string& unix_path);

struct Re8Install {
    bool folder_ok = false;   // re8.exe is in the folder
    bool refw = false;        // dinput8.dll (REFramework) is in the folder
    bool menu = false;        // reframework/autorun/coop8_menu.lua (the mod's menu script: it also says which version this is)
    bool plugin = false;      // reframework/plugins/source/CoopNet.cs (the network plugin)
    int scripts = 0;          // how many reframework/autorun/coop8_*.lua are there
    std::string version;      // "0.3": read from coop8_menu.lua; "" when it cannot be read
    std::vector<std::string> dev_files;  // research files of a development build (they block saving); the installer removes them
    // It counts as installed when the three things every release has are all there. (A later release may add or drop a script: that is not a reason to say "missing".)
    bool installed() const { return folder_ok && refw && menu && plugin; }
    // Some of it is there, some is not.
    bool partly() const { return folder_ok && !installed() && (refw || menu || plugin || scripts > 0); }
    std::vector<std::string> missing() const;  // dinput8.dll, coop8_menu.lua, CoopNet.cs, whichever are not there
};
Re8Install inspect_re8_install(const std::filesystem::path& game_dir);
// 'local VERSION = "0.3"' in coop8_menu.lua -> "0.3"; "" when there is no such line (or its text is not a version).
std::string re8_version_in_script(const std::string& lua_text);

enum class Re8Compare { Unknown, UpToDate, UpdateAvailable, Ahead };
// Installed version ("0.3", or "v0.3") against the newest release's tag ("v0.4"): Unknown when either has no number.
Re8Compare compare_re8_versions(const std::string& installed, const std::string& newest_tag);

// The two rows of the tab, as plain English.
// "Installed:" row. `folder_text` is what the folder box says (empty = nothing picked); `last_tag` is the release this program last installed from here (from re7mp.ini).
std::string describe_re8_install(const std::string& folder_text, const Re8Install& inst, const std::string& last_tag);
// "Updates:" row. `installed_version` is what the folder says ("" = not installed or not readable), `newest_tag` what GitHub says ("" = not asked yet), `error` the
// reason the last look failed ("" = it did not); `checking`: a look is running now.
// (13.9991, the owner: "the re8 section of the mod should have the latest release notes in the empty space") GitHub's release notes as plain text for a text box:
// no #, ** or `, a link keeps its words, "- " becomes a bullet, and lines that were only broken to fit an editor are joined again. Lines end in \r\n.
std::string plain_release_notes(const std::string& markdown);
// The line above the box: "What's new in v0.6.5:", or "What's new:" while no release is known.
std::string re8_news_title(const std::string& tag);
// What the box says: the notes; without them why there are none (still looking, GitHub could not be read, not looked yet, a release without notes).
std::string re8_news_text(const std::string& tag, const std::string& notes, const std::string& error, bool checking);
std::string describe_re8_update(const std::string& installed_version, const std::string& newest_tag, const std::string& error, bool checking);

// ---- finding the game on Linux / SteamOS better, and saying what was looked at (12.32, 2 Dec) -------------------------------------------------------
// The owner's 2 Dec notes: "the installer for Linux cant detect the game properly". The installer (croissant's install-linux.sh) looks for the game by itself when it is not
// told where it is, and the Detect button only knew five Steam folders. These are the other places Steam lives on Linux / SteamOS, as Unix paths (this program turns them into
// Z:\ paths): Steam's own data folder (XDG_DATA_HOME), the Debian / Ubuntu package, the Flatpak (both of its layouts), the Snap, and the two usual links. `home` is $HOME ("" = none).
std::vector<std::string> linux_steam_root_guesses(const std::string& home, const std::string& xdg_data_home);

// ---- finding the Linux home folder from inside Wine / Proton (12.51, 4 Dec, alpha 11) ---------------------------------------------------------------------
// The owner's 4 Dec notes: the RE8 installer on Linux said "Could not find your Linux home folder (HOME is not set inside this program)". Cause: Wine does not hand the Unix
// HOME to a Windows program on purpose (Wine's bug 13062, closed as "a feature": a Windows program is not meant to have HOME), so GetEnvironmentVariable("HOME") is empty on a
// Deck, in Proton and in plain Wine alike. The old code treated an empty HOME as "give up" (installer) or "guess /home/deck" (Detect). These are the places the answer IS,
// tried in this order; the program reads them (it can see the whole Linux drive as Z:\) and hands the text here, so the choice is a pure function that the tests can drive.
struct LinuxHomeHints {
    std::string home_env;        // HOME as this program sees it (empty under Wine, but a launcher may set it)
    std::string wine_home_dir;   // WINEHOMEDIR when Wine offers it (an NT path like \??\Z:\home\name); "" = not set
    std::string proc_environ;    // the text of Z:\proc\self\environ: this process's own Linux environment, NAME=value entries separated by NUL (Wine cannot strip HOME from that)
    std::string proc_status;     // the text of Z:\proc\self\status (its "Uid:" line says which Linux user runs this)
    std::string passwd;          // the text of Z:\etc\passwd
    std::string user_name;       // the user name Wine reports (WINEUSERNAME / USERNAME); under Proton it is "steamuser", which is NOT the Linux user, so it is only the last name-based try
    std::vector<std::string> home_subfolders;  // the folder names directly under Z:\home (just the names)
};
struct LinuxHome {
    std::string path;   // the Linux home folder as a Unix path ("/home/deck"), "" = not found
    std::string how;    // where it came from, in plain words (for the log)
    std::string tried;  // what was looked at and why it did not help, in plain words (for the log when nothing was found)
};
LinuxHome find_linux_home(const LinuxHomeHints& hints);
// (12.53, 4 Dec: the RE8 install log on a Steam Deck was mostly "ERROR: ld.so: object '.../steamrt32/gameoverlayrenderer.so' from LD_PRELOAD cannot be preloaded (wrong ELF class:
// ELFCLASS32): ignored." and "pid N != M, skipping destruction (fork without exec?)") Lines that Steam's overlay prints into every program started under it: harmless, and they
// hid the installer's own progress. True for such a line; the launcher leaves them out of its log (the installer's own log file keeps everything).
bool linux_log_noise(const std::string& line);
// The value of one variable in a NUL-separated (or newline-separated) environment block: environ_value(block, "XDG_DATA_HOME"). "" = not in it.
std::string environ_value(const std::string& block, const std::string& name);
// Folders on removable and mounted drives that are Steam libraries: for each of `parents` (/run/media, /media, /mnt as this program sees them) the folders one and two levels down
// that hold a steamapps folder, or a SteamLibrary folder that does (the Steam Deck's SD card is /run/media/<card>/ or /run/media/deck/<card>/). At most `cap` folders are looked at.
std::vector<std::filesystem::path> mounted_libraries(const std::vector<std::filesystem::path>& parents, size_t cap = 300);
// What was looked at, for the log when Detect finds nothing: one line per Steam folder (not there / there, with its libraries), so a player can paste it in a bug report and the
// next fix is made against what the machine really has. `vdf_paths_are_unix` as in steam_library_roots.
std::vector<std::string> explain_re8_search(const std::vector<std::filesystem::path>& steam_roots, bool vdf_paths_are_unix);

// ---- who you are on Steam, and who your friends are, from Steam's own files (12.32, 2 Dec) ------------------------------------------------------------
// The owner's 2 Dec notes: "a way to get the steamid64 friend id for the re8 installer". The installer wants the friend's SteamID64 (17 digits, 7656119...). Steam keeps
// two files that hold it, and both can be read without Steam running and without its programming interface (which is not always reachable from Wine / Proton):
//   <steam>/config/loginusers.vdf                           every account that signed in on this computer, by its SteamID64 (the one with "MostRecent" 1 is you)
//   <steam>/userdata/<account id>/config/localconfig.vdf    the "friends" block: the friends of that account, by account id (the number in the folder name), with their last known name
// SteamID64 = 76561197960265728 + account id.
struct SteamLocalPerson {
    uint64_t id = 0;   // the SteamID64; 0 = unknown
    std::string name;  // the profile name Steam last saw; "" when it kept none
};
struct SteamLocalPeople {
    bool found_steam = false;                  // the folder looks like a Steam folder (config or userdata is in it)
    SteamLocalPerson me;                       // the account that signed in last (id 0 when loginusers.vdf says nothing)
    std::vector<SteamLocalPerson> accounts;    // every account that signed in here, you first
    std::vector<SteamLocalPerson> friends;     // your friends, by name (not you); empty when localconfig.vdf has none
    std::string note;                          // a plain-English line when something could not be read ("" = all was read)
};
// The two files as text -> people (the pieces of read_steam_local_people, separate so they can be tested with made-up text).
std::vector<SteamLocalPerson> parse_loginusers(const std::string& loginusers_vdf, size_t* most_recent = nullptr);
std::vector<SteamLocalPerson> parse_localconfig_friends(const std::string& localconfig_vdf);
SteamLocalPeople read_steam_local_people(const std::filesystem::path& steam_root);
// "Name (76561198000000001)" for a menu or the log; the id alone when there is no name.
std::string describe_person(const SteamLocalPerson& p);

// ---- plain-English lines for the log ----------------------------------------------------------------------------------------------------------

// "village-coop-v0.3.zip (71 KB)" / "... (1.4 MB)".
std::string describe_asset(const ReleaseAsset& a);

}  // namespace re7mp
