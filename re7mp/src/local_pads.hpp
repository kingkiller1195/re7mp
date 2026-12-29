#pragma once
// (13.92, the owner: "should list the actual controllers connected like Xbox or ps4 or series x controller", "one person with keyboard and mouse while one ... controller")
// LOCAL CO-OP, WHO HOLDS WHAT. The launcher sees the real controllers with their models (local_pads_win.cpp); RE7 sees "XInputGamePad" number 16, 17 ... in an order Steam makes up
// (24 Dec: a PS4 pad plugged in second was RE7's first). So a player picks a real controller, and the first button pressed on it tells which of RE7's it is: PadMatcher. No Windows here, tested.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace re7mp {

inline const std::string kKeyboardId = "keyboard";  // keyboard and mouse, else a PadSeen::id, "" = nothing chosen

struct PadSeen {
    uint16_t vid = 0, pid = 0;
    std::string path, product;  // from Windows; the path only keeps the order the same, it is never saved
    uint32_t presses = 0;       // times a button went down since the launcher looks
    bool pressed = false;
    std::string id, name;       // name_pads: "054C:09CC#1", "PS4 controller"
};
std::string pad_model_name(uint16_t vid, uint16_t pid, const std::string& product);
void name_pads(std::vector<PadSeen>& pads);           // ids and names, two of the same model numbered
std::string pad_name_of_id(const std::string& id);    // for one that is not connected now
// A PlayStation pad over Bluetooth that Steam has switched to its long report: Windows does not know the buttons in it. nullopt = not such a report.
std::optional<bool> sony_long_report_pressed(uint16_t vid, const uint8_t* report, size_t size);

// "" when every player has something to play with. (13.120) A controller belongs to one player; the keyboard and mouse may be shared (Alt+Tab, one person or two screens).
std::string local_pads_problem(const std::vector<std::string>& ids);
bool keyboard_shared(const std::vector<std::string>& ids);
// (13.120) The keyboard and mouse only reach the game in front. `front`: whose game that is now (from 1, 0 = none of ours). The answer: whose must be put there instead, 0 = leave it.
// A game whose player shares the keyboard may stay in front; a controller player's game does not stay in front of a keyboard player's.
int keyboard_game_to_front(const std::vector<std::string>& ids, int front, int last_keyboard);

// Which of RE7's devices is which real controller, from how often each was pressed. One per copy of the game (the order can differ).
class PadMatcher {
public:
    void tick(int64_t ms, const std::map<std::string, uint32_t>& real, const std::map<int, uint32_t>& game);
    int device(const std::string& id) const;  // -1 = not known (yet)
private:
    void pair(const std::string& id, int device);
    std::map<std::string, uint32_t> real_, real_base_;
    std::map<int, uint32_t> game_, game_base_;
    std::map<std::string, int> pairs_;
    int64_t changed_at_ = 0;
    bool pending_ = false;
    int blind_ = 0;
};

// re7mp_local_pads.json from the copy's script ("16:3;17:0": device, presses). nullopt = none, or older than `since`.
std::optional<std::map<int, uint32_t>> local_game_pads(const std::filesystem::path& data_dir, int player, int64_t since);

}  // namespace re7mp
