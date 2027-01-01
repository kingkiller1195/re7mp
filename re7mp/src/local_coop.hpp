#pragma once
// (13.91, the owner: "start on the local co op ... a toggle next to steam that says Local/split screen", "will start at 2 player and eventually support 4")
// LOCAL CO-OP: one copy of RE7 per player on one PC, linked to each other over 127.0.0.1. This is the part without windows and processes, so it is tested (test_local_coop).
//   * A player's copy is a folder beside the real one. The big files are hard links (no second 25 GB), the rest is copied when it changed. The real folder is only ever READ.
//   * Nothing is written or deleted in a folder that does not carry our own marker file, and no file is written THROUGH a link (that would change the real game).
//   * Up to kLocalMax players. Two are linked over TCP on this PC, three and four through local_link.hpp (13.95).
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace re7mp {

constexpr int kLocalMax = 4;
constexpr uint16_t kLocalPort = 27816;  // not the online one, so both can never meet

// (13.95) MEASURED, 24 Dec: a copy on the lowest settings has about 6.6 GB reserved at the title and 8.1 GB in a save, but uses only some 2 GB of real memory. So what runs out first is what Windows can promise
// (memory + page file), not the memory itself. A page file Windows manages grows up to three times the memory or an eighth of its drive, whichever is less.
constexpr double kLocalGameGb = 8.2;
double page_file_growth_gb(double ram, double page_file, double drive, double drive_free);

struct LocalRect {
    int x = 0, y = 0, w = 0, h = 0;
    bool operator==(const LocalRect& o) const { return x == o.x && y == o.y && w == o.w && h == o.h; }
};
enum class LocalLayout { SideBySide, TopBottom, Screens };

std::filesystem::path local_copy_dir(const std::filesystem::path& game, int player);
// The save folder of a local player, as the script sets it ("win64_save_local2"): never the single-player one or the online co-op one.
std::string local_save_name(int player);

struct LocalPrepared {
    bool ok = false;
    std::string why;  // in words, when !ok
    int linked = 0, copied = 0, removed = 0;
    bool made = false;  // the folder was new
};
// Makes the copy, or brings it up to date with the real folder (a game or mod update, a BioRand seed).
LocalPrepared prepare_local_copy(const std::filesystem::path& game, int player);

// The launcher's own choices (on death, health bars, balancing ...), copied again while the games run: a tick made during a session counts for both players.
void refresh_local_options(const std::filesystem::path& game, int player);
// (13.199, the owner's list: "Splitscreen character selection for both?") the character of one local player, into their copy only (re7mp_char.json; written when it changed). Before, one choice was copied to all of them.
bool sync_local_character(const std::filesystem::path& game, int player, const std::string& key, bool creator = false, const std::string& mine = "", bool* wrote = nullptr);
bool is_local_copy(const std::filesystem::path& dir);  // it carries our marker

// (13.120) Whose files a bug report needs: the players' copies while a splitscreen session runs (`local_players` > 0), none (= the normal game) during an online one. With nothing
// running, whichever was played last: the copies if their debug.json is newer than the normal game's, only those written in the same session.
std::vector<int> local_report_copies(const std::filesystem::path& game, int local_players, bool online);

// key=value lines of an ini text; keys that are not there are left out (RE7 writes them itself).
std::string set_ini_keys(const std::string& text, const std::map<std::string, std::string>& values);

// Where each player's picture goes: its whole share of the screen, no bars (the owner, 24 Dec: "see the full resolution of the screen and fit the copies side by side there, even if
// it will be a little bit stretched, it's just how split screen works"). `screens`: the main one first.
std::vector<LocalRect> local_rects(LocalLayout layout, const std::vector<LocalRect>& screens, int players);

// re7mp_local_ready.json, written by the copy's script: "" = not there (yet) or older than `since`, else its word on the saves ("ok", "unsafe").
std::string local_ready(const std::filesystem::path& data_dir, int player, int64_t since);

// One word of a small json file a copy's script wrote; "" when the file is another player's, older than `since` or not there.
std::string local_word(const std::filesystem::path& file, const std::string& key, int player, int64_t since);

// (13.200, the owner: "build the shared cutscene screen for splitscreen") ONE PICTURE FOR A SCENE THAT ALL PLAYERS ARE IN. Each copy's script says which scene its player is in (re7mp_local_scene.json); this decides whose picture
// everybody sees, and it is told back (re7mp_local_show.json) so that only that game is heard. No window of a game is touched: the picture is a live view (local_games_win).
struct LocalScene {
    std::string id;     // "" = in none, or needs a screen of their own (a menu, a question)
    int64_t began = 0;  // when this player's scene began, in the caller's milliseconds
};
// Reads one copy's word. `unix_now`: an old file says nothing. `for_ms`: how long its player is in it.
std::string read_local_scene(const std::filesystem::path& data_dir, int player, int64_t unix_now, int64_t& for_ms);
// The player whose picture is shown, 0 = none. All in the same scene: who was in it first (players who began within kSameStartMs: the first of them); who is shown stays shown until the scene is over for somebody.
constexpr int64_t kSameStartMs = 250;
int local_scene_to_show(const std::vector<LocalScene>& players, int showing);
bool write_local_show(const std::filesystem::path& data_dir, int player, int64_t unix_seconds);  // 0 = each their own again
// Where the picture goes on the screen that all windows lie on: as large as it gets in 16:9, in the middle.
LocalRect shared_picture(const LocalRect& area);
LocalRect around(const std::vector<LocalRect>& rects);

// re7mp_local.json for the script: who this copy is, what its player holds (keyboard, or RE7's device number, -1 = not known yet, and its name), which save folder. An old time means the launcher is gone.
bool write_local_flag(const std::filesystem::path& data_dir, int player, int players, bool keyboard, int pad, const std::string& pad_name, int64_t unix_seconds, int fps = 0, bool light = false);
// (13.994) fps: the frame limit of every copy, light: Light mode (the script does both, also while the game runs). fps 0 = neither is said.
// The limit behind each line of the launcher's list.
constexpr int kLocalFps[] = {30, 40, 60, 120};
constexpr int kLocalFpsFirst = 2;  // 60

}  // namespace re7mp
