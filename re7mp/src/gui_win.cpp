// Molded Together Launcher (re7mp.exe until 12.31): the GUI. Finds your RE7 folder, installs the embedded Lua script, runs the
// networking engine, and shows live status. Win32 only, no third-party dependencies.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>  // (13.129) the colour window
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <tuple>
#include <thread>
#include <vector>

#include "engine.hpp"
#include "character.hpp"
#include "character_card.hpp"  // (13.113)
#include <unordered_map>
#include "story_sync.hpp"
#include "enemy_sync.hpp"  // 10.19: the "Sync enemies and the Molded" box
#include "health_bars.hpp"  // 12.4: the "Health bars above enemies" box
#include "banner_art_win.hpp"  // (13.17) the picture in the heading, from Steam's own files on this PC
#include "alpha_channel.hpp"  // (10.24) the alpha channel: where it is, what its windows say, the file the script reads
#include "smooth_shapes.hpp"   // (12.31, 16:55) soft edges: shapes are drawn 4 times as big and averaged down
#include "start_options.hpp"   // (12.31, 16:33) Start runs the game through Steam; the window opens in Multiplayer mode
#include "progress_bar.hpp"  // (13.66)
#include "future_ui.hpp"      // (10.25) the two "coming later" boxes (BioRand 7, VR) and the size of the bigger window
#include "balance_options.hpp"  // (13.23) the balancing page (re7mp_balance.json for the script)
#include "death_options.hpp"  // (12.31) the "When a player dies" box (re7mp_death.json for the script)
#include "ui_theme.hpp"       // (12.31) the dark / light colours, the tabs and the credit line
#include "game_locator.hpp"
#include "http_win.hpp"
#include "installer.hpp"
#include "other_mods.hpp"  // (13.999994) another co-op mod in the RE7 folder
#include "re8_coop.hpp"   // (12.31, 29 Nov) the Resident Evil 8 tab: croissant's RE8-coop release for this system, its installer, Start through Steam
#include "packet.hpp"
#include "crash_summary.hpp"  // (13.103)
#include "update_ask.hpp"  // (13.136) looking for updates after a session, and the version in a bug report
#include "bug_report.hpp"  // (12.118) the "Report a bug..." zips
#include "player_name.hpp"   // (12.35) the name box holds the Steam name until the player types their own
#include "save_sync.hpp"
#include "local_pads.hpp"  // (13.92) who holds what
#include "local_coop.hpp"  // (13.91) the local players: their copies of the game
#include "ip_link.hpp"  // (13.9996)
#include "local_link.hpp"  // (13.95) three and four of them
#include "local_games_win.hpp"
#include "local_pads_win.hpp"
#include "title_tape.hpp"  // (13.185)
#include "coop_folder.hpp"  // (12.158) co-op saves in their own folder
#include "json_mini.hpp"
#include "steam_dyn.hpp"
#include "voice_win.hpp"  // (13.207)
#include "updater.hpp"
#include "version.hpp"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")
// Visual styles (modern-looking buttons) need the common controls v6 manifest.
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace fs = std::filesystem;
using namespace re7mp;

namespace {

constexpr int kLuaResourceId = 101;       // must match app.rc
constexpr int kDefaultsResourceId = 102;  // the built-in clips and settings (re7mp/defaults.json), see app.rc
constexpr int kFriendResourceId = 105;    // (12.157) Ethan's friend (addons/friend.lua), see app.rc
constexpr int kVrResourceId = 106;        // (13.36) the VR add-on (addons/vr.lua), see app.rc: the "VR support" box puts it in and takes it out
constexpr int kProbeResourceId = 104;     // (12.54) the developer probe (tools/probes/re7mp_probe.lua), see app.rc
constexpr int kModelsResourceId = 103;    // (10.13) the full character models (a zip, made by tools/pack_models.py), see app.rc
constexpr int kBadgesRe8ResourceId = 302;  // (13.142)
constexpr int kBadgesMoreResourceId = 303;  // (13.149) from kTeamBadges on
constexpr int kBadgesResourceId = 301;    // (13.141) the badges' pictures on one sheet, in the order of badges() (rank_card.hpp)
constexpr int kPictureResourceId = 201;   // (13.132) the characters' pictures, in the order of pictures() (rank_card.hpp)
constexpr int kIconResourceId = 1;        // (10.13) the program's icon, see app.rc
constexpr UINT_PTR kTimerId = 1;

enum : int {
    IDC_GAMEDIR = 1001,
    IDC_BROWSE = 1002,
    IDC_DETECT = 1003,
    IDC_MODE_LOOP = 1004,  // IDC_MODE_LOOP and IDC_MODE_NET must stay consecutive (radio group)
    IDC_MODE_NET = 1005,
    IDC_PORT = 1006,         // (12.31) gone: the port is always 27015
    IDC_PEER = 1007,
    IDC_START = 1008,
    IDC_INSTALL = 1009,
    IDC_LBL_PEER = 1010,
    IDC_ST_HOOK = 1011,
    IDC_ST_PEER = 1012,
    IDC_ST_LOCAL = 1013,
    IDC_ST_REMOTE = 1014,
    IDC_ST_PKTS = 1015,
    IDC_LOG = 1016,
    IDC_NAME = 1017,
    IDC_TR_HOST = 1019,  // IDC_TR_HOST, IDC_TR_JOIN must stay consecutive (radio group); 1018 was the UDP radio, removed in 9.7
    IDC_TR_JOIN = 1020,
    IDC_TR_STEAM = 1021,  // (10.10) "Steam invites": the third of the group (HOST, JOIN, STEAM are consecutive)
    IDC_TR_LOCAL = 1022,  // (13.91) "Local / split screen": the fourth of the group
    IDC_LOC_P1_LBL = 1110,  // (13.91) its row: who plays with what, and where the pictures go
    IDC_LOC_P1 = 1111,
    IDC_LOC_P2_LBL = 1112,
    IDC_LOC_P2 = 1113,
    IDC_LOC_LAYOUT = 1114,
    IDC_LOC_COUNT = 1115,  // (13.95) 2, 3 or 4 players, and the row of players 3 and 4
    IDC_LOC_P3_LBL = 1116,
    IDC_LOC_P3 = 1117,
    IDC_LOC_P4_LBL = 1118,
    IDC_LOC_P4 = 1119,
    IDC_BOT_TELE = 1023,
    IDC_OPEN_DATA = 1024,
    IDC_SAVEDIR = 1025,
    IDC_SAVE_DETECT = 1026,
    // 1027 was "Keep co-op saves separate", always on since 13.9994
    IDC_LOG_BTN = 1125,      // (13.9994) "Show log" / "Hide log" beside the credit line, and the newest line of the log while it is hidden
    IDC_LOG_LAST = 1126,
    IDC_BAL_MAIN = 1127,     // ... the balancing page's switch once more, on the main page
    IDC_SPEEDRUN = 1128,     // ... "Speedrun mode"
    IDC_SAVES_LBL = 1129,
    IDC_SAVES_NOTE = 1130,
    IDC_ST_SAVE = 1028,
    IDC_UPD_ST = 1029,
    IDC_UPD_BTN = 1030,
    IDC_UPD_AUTO = 1033,
    IDC_PLAYAS = 1034,  // 9.31: the "Play as" drop-down
    IDC_STORY = 1035,   // 9.33: the "Sync story events (experimental)" box (12.16: was "Sync story cutscenes")
    // (10.26) IDs 1022, 1036 and 1037 were the friend's follows / stays put / beside you radios: gone, the script's F5 key picks follow or stay now
    IDC_STEAM_ID = 1038,    // (10.10) Steam invites: the friend's Steam ID or invite line
    IDC_STEAM_PICK = 1039,  // ... "Pick a friend..."
    IDC_STEAM_LBL = 1041,
    IDC_CONN_NOTE = 1042,   // the note right of the Connection radios (it says something else for Steam)
    IDC_PORT_LBL = 1043,     // (12.31) gone with it
    IDC_ENEMY = 1044,       // 10.19: the "Sync enemies and the Molded" box (ticked unless the ini says otherwise)
    IDC_ALPHA_BTN = 1045,   // (10.24) "Join the alpha..." / "Leave the alpha..."
    // (13.55) 1046 was the BioRand switch that did nothing (re7mp.ini, biorand=): its page works now, see IDC_BR_ADD
    IDC_FUT_VR = 1047,       // (10.25) "VR support" in the top strip, saved in re7mp.ini (vr=); (13.36) it installs / removes the VR add-on (addons/vr.lua, resource 106)
    IDC_HEALTHBARS = 1048,   // 12.4: the "Health bars above enemies" box (ticked unless the ini says otherwise)
    // (12.31) the "When a player dies" rows, the header (tabs and buttons), the credit line and the Resident Evil 8 tab
    IDC_DEATH_MODE = 1049,   // the four ways a death can go (the same four as the script's own drop-down)
    IDC_DEATH_AUTO = 1051,   // mode 3 only: an autosave brings them back too
    IDC_DEATH_NOTE = 1052,   // one line about the mode that is picked
    IDC_TAB_RE7 = 1053,      // IDC_TAB_RE7 and IDC_TAB_RE8 are owner-drawn buttons that act as tabs (drawn by draw_owner_button)
    IDC_TAB_RE8 = 1054,
    // 1055 was the sun and moon (13.145: the window is always dark)
    // 1056 was the Full screen button (gone: the window's own maximize button does it; F11 still toggles full screen and Esc leaves it)
    IDC_CREDIT = 1057,       // "Made by ...", right-aligned, just above the log
    IDC_STRIP_NOTE = 1058,   // "Saved only: no effect yet." next to the two "Coming later" boxes
    IDC_RE8_HEAD = 1059,
    IDC_RE8_TEXT = 1060,
    IDC_TAB_BIORAND = 1062,  // (12.31, 16:33) the red BioRand 7 menu in the top right (an owner-drawn button that acts as the third tab)
    IDC_BR_HEAD = 1063,      // ... and its page: the heading, the text
    IDC_BR_TEXT = 1064,
    IDC_BR_STATUS = 1120,    // (13.55) which seed is in, and whether the other players have the same one
    IDC_BR_ADD = 1121,       // (13.55) "Add seed ZIP..."
    IDC_BR_REMOVE = 1122,    // (13.55) "Remove seed"
    // (13.66) 1200 to 1262 are the balancing pages'
    IDC_BR_SITE = 1270,      // "1. Get a seed (opens BioRand 7)"
    IDC_BR_NOTE = 1271,      // the notes beside the steps
    IDC_BR_USE = 1272,       // "Use it": the ZIP found in Downloads
    IDC_BR_FOUND = 1273,
    IDC_BR_ACT = 1274,       // what is going on (a bar or a line), and its button
    IDC_BR_ACT_BTN = 1275,
    IDC_BR_HOST = 1276,      // 1276, 1277, 1278: the host's line or bar for each joiner
    IDC_NAV_CHAR = 1300,     // (13.108) the new window (gui_look.inl): the menu's own entries
    IDC_NAV_BAL = 1301,
    IDC_NAV_RULES = 1302,
    IDC_NAV_SAVES = 1303,
    IDC_CHIP = 1305,         // ... 1305 to 1308: the four short lines under Start
    IDC_WIN_MIN = 1315,
    IDC_WIN_MAX = 1316,
    IDC_WIN_CLOSE = 1317,
    IDC_STATE = 1318,
    IDC_CHAR_LIST = 1319,
    IDC_CHAR_PIC = 1320,     // (13.111) the photo beside the list, and the button for its folder
    IDC_CHAR_DIR = 1321,
    IDC_NAV_CARD = 1304,     // (13.129) the rank card and the cassettes (gui_card.inl)
    IDC_CARD_TAB1 = 1322,
    IDC_CARD_TAB2 = 1323,
    IDC_CARD_TOP = 1324,
    IDC_TAPE_BIG = 1325,
    IDC_TAPE_LINE = 1326,
    IDC_CARD_HINT = 1327,
    IDC_CARD_NOTE = 1346,    // (13.130)
    IDC_TAPE_USE = 1328,
    IDC_TAPE_SAVE = 1329,
    IDC_BADGE = 1700,        // ... 1700 to 1779 (13.142: were 1330 to 1345, room for 16)
    IDC_SWATCH = 1350,       // ... 1350 to 1373: four rows of six colours
    IDC_SWATCH_MORE = 1374,  // ... 1374 to 1377
    IDC_TAPE_HEAD = 1378,
    IDC_OTHER_TAPES = 1379,
    IDC_TAPE = 1380,         // ... 1380 to 1391: the saved ones
    IDC_TAPE_DEL = 1392,
    IDC_THEIR = 1393,
    IDC_THEIR_BACK = 1394,
    IDC_CARD_TAB3 = 1600,    // (13.131) finishes, stickers, the figure
    IDC_TAPE_BIG2 = 1601,
    IDC_TAPE_USE2 = 1602,
    IDC_TAPE_SAVE2 = 1603,
    IDC_EXTRA_NOTE = 1604,
    IDC_CARD_TAB4 = 1640,    // (13.132) the characters' pictures
    IDC_TAPE_BIG3 = 1641,
    IDC_TAPE_USE3 = 1642,
    IDC_TAPE_SAVE3 = 1643,
    IDC_PIC_NOTE = 1644,
    IDC_CARD_TAB5 = 1645,    // (13.142) the badges of Resident Evil 8
    IDC_CARD_TAB6 = 1646,    // (13.149) playing together, the DLCs
    IDC_CARD_TAB7 = 1647,    // (13.149) versus
    IDC_THEIR_MORE = 1648,   // (13.149) the other half of their achievements
    IDC_CHAR_WHO = 1331,     // (13.199) local co-op: whose character the page shows
    IDC_STEAM_GAME = 1691,   // (13.187) RE7's or RE8's
    IDC_CARD_TAB8 = 1690,    // (13.187) RE7's achievements on Steam, to wear
    IDC_STEAM = 1900,        // ... 1900 to 1963
    IDC_PIC = 1650,          // ... 1650 (none) to 1689 (13.187; 1700 is the next one taken)
    IDC_FINISH_HEAD = 1607,
    IDC_STICKER_HEAD = 1608,
    IDC_FINISH = 1610,       // ... 1610 to 1619
    IDC_STICKER = 1800,      // ... 1800 to 1879 (13.147: were 1620 to 1639)
    IDC_SWATCH_LBL = 1395,   // ... 1395 to 1399
    IDC_ROW_LBL = 1280,      // the main page's row: "Packets:", or "BioRand:" while there is something to say about a seed
    IDC_ROW_BAR = 1281,
    IDC_ROW_BTN = 1282,
    IDC_UPD_BAR = 1283,
    IDC_RE8_FRIEND = 1065,   // (12.31, 29 Nov) the Resident Evil 8 page: the friend's SteamID64 box, its hint, the three buttons, the status line, the Linux launch option
    IDC_RE8_FRIEND_LBL = 1066,
    IDC_RE8_HINT = 1067,
    IDC_RE8_INSTALL = 1068,
    IDC_RE8_START = 1069,
    IDC_RE8_PAGE = 1070,
    IDC_RE8_COPY = 1071,
    IDC_RE8_STATUS = 1072,
    IDC_RE8_NOTE = 1073,
    IDC_RE8_DIR = 1074,      // (12.31, 30 Nov) the Resident Evil 8 page's folder box (the folder with re8.exe), its Browse and Detect buttons, the "Updates:" row's text,
    IDC_RE8_BROWSE = 1075,   // its Check now button and the "Check for updates when this opens" box
    IDC_RE8_DETECT = 1076,
    IDC_RE8_UPD = 1077,
    IDC_RE8_CHECK = 1078,
    IDC_RE8_AUTO = 1079,
    IDC_RE8_MYID = 1081,     // (12.32, 2 Dec) the friend row of the Resident Evil 8 page: "Copy my ID". (12.42, 3 Dec: "Pick a friend..." (1080) was removed again, the owner kept this one)
    IDC_FUT_VR_LINK = 1082,  // (12.41, 3 Dec) the button that opens VR Reloaded's Nexus page; shown only while the VR support box is ticked (update_vr_link). (1081 was "Copy my ID", removed)
    IDC_PROBE = 1083,        // (12.54) "Developer probe...": installs / removes tools/probes/re7mp_probe.lua (resource 104)
    IDC_GIVE_HOST = 1084,    // (12.116) the lobby row: "Give host to <name>" (only the host can)
    IDC_BUG = 1085,          // (12.118) "Report a bug...": a zip of the note and the debug files, for both players
    IDC_DISCORD = 1086,      // (12.118) opens the mod's Discord
    IDC_FRIEND_LBL = 1087,   // (12.118) the Ethan's friend row (shown only in that mode)
    IDC_FRIEND_NOTE = 1088,
    IDC_COOP_SAVES = 1090,   // (12.158) "Co-op saves...": the list of them, and copying a single-player save into them
    IDC_BOSSBAR = 1091,      // (12.176) the "Boss health bar" box (ticked unless the ini says otherwise)
    IDC_FRIEND_ADDON = 1089,  // (12.157) "Ethan's friend add-on...": installs / removes addons/friend.lua (resource 105)
    IDC_SETTINGS = 1092,     // (13.15) the gear in the banner: the settings page (folders, data folder, developer probe)
    IDC_SET_BACK = 1093,
    IDC_BALANCE = 1094,      // (13.17) "Balancing...": opens the balancing page
    IDC_BAL_BACK = 1095,
    IDC_BAL_TEXT = 1096,
    IDC_BAL_SWITCH = 1097,
    IDC_BAL_PRESET = 1098,   // (13.23; 13.55: the presets, was the two lists of steps)
    IDC_BAL_RESET = 1099,
    IDC_LEAVE = 1649,       // (13.155) out of the lobby before RE7 was started
    IDC_LOBBY4 = 1100,       // (13.24) "4-player lobby (experimental)" under Give host (alpha channel only)
    IDC_INVITE = 1101,       // (13.24) "Invite friends..." (the friend picker, sending Steam's invite, for the lobby)
    IDC_NAME_NOTE = 1106,
    // 1103 was the frame limit's label. (13.994) splitscreen: the frame limit of every copy, and Light mode
    IDC_LOC_FPS = 1104,
    IDC_LOC_LIGHT = 1105,
    IDC_NAV_VOICE = 2000,    // (13.207) the page Voice chat (gui_voice.inl)
    IDC_VO_ON = 2001, IDC_VO_NOTE, IDC_VO_MODE_L, IDC_VO_MODE, IDC_VO_KEY_L, IDC_VO_KEY, IDC_VO_REACH_L, IDC_VO_REACH, IDC_VO_VOLUME_L, IDC_VO_VOLUME, IDC_VO_TEST, IDC_VO_SAYS, IDC_VO_TEST_L,
    IDC_VO_WHO = 2020,       // ... 2020 to 2022
    IDC_VO_WHO_VOL = 2025,   // ... 2025 to 2027
    IDC_VO_MIC_L = 2030, IDC_VO_MIC, IDC_VO_WAY_L, IDC_VO_WAY,  // (13.208)
    IDC_LOC_SHARE = 1332,    // (13.200) one picture for a cutscene everybody is in
    IDC_RE8_NEWS_LBL = 1290, // (13.9991) the newest release's notes in the empty space of the Resident Evil 8 page: the line above, and the box
    IDC_RE8_NEWS = 1291,
    IDC_RE8_BUG = 1102,      // (13.49) "Report a bug..." on the Resident Evil 8 page: a zip of the note, re2_framework_log.txt, coopnet_status.txt and the crash dump
    IDC_BAL_TAB_PRESETS = 1200,  // (13.55) the two tabs of the balancing page, and what is on them
    IDC_BAL_TAB_ADV = 1201,
    IDC_BAL_NOTE = 1202,
    IDC_BAL_SUM = 1203,
    IDC_BAL_TEAM = 1204,
    IDC_BAL_TAB_BOSS = 1205,     // (13.63) each boss
    IDC_BAL_RESET2 = 1206,
    IDC_BAL_NAME = 1207,         // (13.65) presets of your own
    IDC_BAL_SAVE = 1208,
    IDC_BAL_DEL = 1209,
    IDC_BAL_TAB_SUP = 1210,      // (13.998) supplies and players
    IDC_BAL_BOTH = 1211,
    IDC_BAL_RESET3 = 1212,
    IDC_BAL_TAB_DLC = 1213,      // (13.107) the DLCs
    IDC_BAL_RESET4 = 1214,
    IDC_BAL_EDIT = 1400,     // ... the boxes, in the order of kBalanceFields (13.998: they were at 1210 and 1240, no room)
    IDC_BAL_HINT = 1450,     // ... the text beside each
    IDC_HEADER_LINE = 1061,  // the thin line under the tabs (a plain static painted in the border colour; the etched one left stripes when resized)
};

struct App {
    HINSTANCE inst = nullptr;
    HWND hwnd = nullptr;
    HWND gamedir = nullptr, peer = nullptr, start = nullptr, log = nullptr, name = nullptr;
    HWND savedir = nullptr, st_save = nullptr;
    HWND upd_st = nullptr;
    HWND lbl_peer = nullptr;
    HWND steam_lbl = nullptr, steam_id = nullptr, steam_pick = nullptr, conn_note = nullptr;  // (10.10)
    HWND playas = nullptr;  // 9.31: character drop-down
    HWND playas_label = nullptr, playas_note = nullptr;  // 10.5: its two texts change with the mode
    bool playas_friend = false;                          // 10.5: true while the drop-down is the friend's look (Ethan's friend mode)
    std::string play_as_own = "auto", friend_as = "auto";  // 10.5: what each mode last had picked (the shown one is read from the drop-down)
    HWND st_hook = nullptr, st_peer = nullptr, st_local = nullptr, st_remote = nullptr, st_pkts = nullptr;
    HWND give_host = nullptr;  // (12.116)
    HWND lobby4 = nullptr, invite = nullptr;  // (13.24)
    std::vector<uint64_t> row_ids;            // (13.24) who each lobby row's Kick removes (0 = no Kick)
    uint64_t shown_host = 0;                  // (13.24) the host's Steam ID last put in the Steam ID box
    bool kicked_told = false;                 // (13.24)
    bool give_on = false;
    std::wstring give_text;
    HFONT font = nullptr;
    HFONT font_title = nullptr;  // (12.31) the Resident Evil 8 tab's heading
    int dpi = 96;
    // (12.31) the new look: dark / light, which tab is shown, full screen, and the two rows of the "When a player dies" box
    int page = 1;  // 1 = Resident Evil 7 (everything that was in the window), 2 = Resident Evil 8 (a note: nothing is built yet)
    bool fullscreen = false;
    LONG_PTR saved_style = 0;
    WINDOWPLACEMENT saved_place{};
    bool controls_ready = false;  // false until create_controls() has run (WM_SIZE comes after it, but WM_GETMINMAXINFO before)
    HBRUSH br_window = nullptr, br_edit = nullptr, br_border = nullptr, br_accent = nullptr;  // (12.31) br_accent: the shown tab's colour (the line under the tabs)
    HWND death_mode = nullptr, death_note = nullptr, re8_head = nullptr, br_head = nullptr;
    HWND set_head = nullptr;  // (13.15) the settings page
    HWND bal_head = nullptr;  // (13.17) the balancing page
    BalanceOptions balance;   // (13.55) what it is set to
    int page_before = 1;
    Engine engine;
    Engine local_engines[kLocalMax - 1];  // (13.91) local co-op: the links of players 2 to 4 (player 1's is `engine`, the host)
    int local_n = 2;             // (13.95) ... how many play in the running session
    bool local_on = false;       // ... the running session is a local one
    fs::path local_game;         // ... made from this folder
    int64_t local_since = 0;
    struct { bool started = false, ready = false, gone = false, waits = false; int placed = 0; int64_t at = 0; DWORD pid = 0; } local_p[kLocalMax + 1];  // (13.95) waits: its game starts when the one before it is ready
    int local_last_keys = 0;     // (13.120) the keyboard player whose game was in front last
    bool local_fronted = false;  // ... a game was put in front once
    int local_away = 0;          // ... seconds without a game in front
    bool log_shown = false;       // (13.9994) the log under the credit line (re7mp.ini: show_log)
    HWND log_last = nullptr;
    std::string steam_name;       // (12.35) the player's Steam name (from loginusers.vdf); "" when it could not be read
    std::string name_steam_last;  // (12.35) the Steam name last put in the name box (re7mp.ini: name_steam)
    bool ui_running = false;
    Mode running_mode = Mode::Loopback;
    std::wstring shown[12];  // last text shown in each status label / button, to avoid flicker
};
App g;
bool g_demo = false;               // (13.108) re7mp.ini: demo=1: only to look at the window (gui_look.inl, demo_status)
bool g_sizing = false, g_bd_rough = false;  // (13.143) the window's edge is being pulled; its background is only a stretched one for now
bool winter() { return g.page == 2; }       // (13.145) Resident Evil 8's page: frost and gold in place of mold and red (gui_mold.inl)
ui_theme::Palette pal_now() { return winter() ? ui_theme::palette_winter() : ui_theme::palette_mold(); }
constexpr uint32_t kSeeThrough = 0xFF000000u;  // as the colour under a drawing: whatever is there already
void copy_backdrop(HDC to, HWND child, const RECT& rc);
void set_text_if(int id, const std::wstring& t);

// (12.31, 29 Nov) The Resident Evil 8 page's state. g_host_os is decided once, when the window is made (detect_host_os); g_re8_installed is the release tag the
// installer of this tab last finished with (re7mp.ini, re8_installed); g_re8_busy is true while the download / installer of this tab is running (the window
// cannot be closed meanwhile, and the RE7 buttons wait, as they do during an install).
HostOs g_host_os = HostOs::Windows;
std::string g_re8_installed;
std::string g_my_re8_id;  // (12.41) the id the box was last filled with (to tell a typed id from the autofilled one)
bool g_re8_picked = false;  // (12.41) the SteamID64 box holds an id the player picked or typed (kept as it is); false = it follows your own id
bool g_re8_busy = false;
// (12.31, 30 Nov) The newest Resident Evil 8 co-op release the last look at GitHub found (or why it failed). A look is one small request on a thread of its own, as the
// RE7 page's Updates row does it; the 200 ms timer shows the answer (refresh_re8_check). `news`: an answer the window has not shown yet.
struct Re8Check {
    std::mutex mu;
    enum class Phase { Idle, Checking, Done, Failed } phase = Phase::Idle;
    std::string tag, error, notes;  // (13.9991) notes: the release's own text, for the box on the page
    bool news = false;
};
Re8Check g_re8_check;

int S(int v) { return MulDiv(v, g.dpi, 96); }

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

std::wstring get_text(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring w(static_cast<size_t>(n) + 1, L'\0');
    GetWindowTextW(h, &w[0], n + 1);
    w.resize(static_cast<size_t>(n));
    return w;
}

fs::path exe_dir() {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])));
    return fs::path(std::wstring(buf, n)).parent_path();
}

// (13.103) The launcher's log also goes to a file (keep_log), so it is still there after the launcher was ended or opened again.
std::string g_log_new;
void log_line(const std::string& s) {
    if (g_log_new.size() < 1000000) g_log_new += s + "\r\n";
    if (g.log_last) SetWindowTextW(g.log_last, widen(s).c_str());  // (13.9994) so a problem is still seen while the log is hidden
    std::wstring w = widen(s) + L"\r\n";
    int len = GetWindowTextLengthW(g.log);
    if (len > 60000) {
        SetWindowTextW(g.log, L"");
        len = 0;
    }
    SendMessageW(g.log, EM_SETSEL, static_cast<WPARAM>(len), static_cast<LPARAM>(len));
    SendMessageW(g.log, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(w.c_str()));
}

void set_status(int idx, HWND h, const std::wstring& text) {
    if (g.shown[idx] == text) return;
    g.shown[idx] = text;
    SetWindowTextW(h, text.c_str());
}

// ---------------------------------------------------------------- settings (re7mp.ini next to the exe)

std::wstring ini_path() { return (exe_dir() / L"re7mp.ini").wstring(); }

bool network_mode_selected() { return IsDlgButtonChecked(g.hwnd, IDC_MODE_NET) == BST_CHECKED; }

bool steam_selected() { return IsDlgButtonChecked(g.hwnd, IDC_TR_STEAM) == BST_CHECKED; }

// (13.9994) The name the others see: over Steam your Steam name (there is no box for it then), otherwise what the box says. The box too when Steam's name could not be read.
std::string my_name() {
    const std::string steam = clean_player_name(g.steam_name);
    return IsDlgButtonChecked(g.hwnd, IDC_MODE_NET) == BST_CHECKED && steam_selected() && !steam.empty() ? steam : narrow(get_text(g.name));
}

// (13.91) "Local / split screen": on the alpha channel only, like the 4-player lobby
bool local_selected();
// (13.92) what each local player holds: kKeyboardId or a controller's id (local_pads.hpp), "" = nothing yet. The lists show it; a controller that is unplugged stays chosen.
std::string g_local_want[kLocalMax];
constexpr int kLocLists[kLocalMax] = {IDC_LOC_P1, IDC_LOC_P2, IDC_LOC_P3, IDC_LOC_P4};
// (13.95) How many play: what is picked, or the running session's number
int local_count() { return g.local_on ? g.local_n : std::clamp(static_cast<int>(SendMessageW(GetDlgItem(g.hwnd, IDC_LOC_COUNT), CB_GETCURSEL, 0, 0)) + 2, 2, kLocalMax); }
Engine& local_engine(int player) { return player <= 1 ? g.engine : g.local_engines[player - 2]; }
std::vector<std::string> g_local_items;  // the ids behind the lines of both lists
void fill_local_lists(bool again);
int local_layout_index() { return std::max(0, static_cast<int>(SendMessageW(GetDlgItem(g.hwnd, IDC_LOC_LAYOUT), CB_GETCURSEL, 0, 0))); }

// (13.994) The frame limit and Light mode, the same for every player
int local_fps_index() {
    const LRESULT i = SendMessageW(GetDlgItem(g.hwnd, IDC_LOC_FPS), CB_GETCURSEL, 0, 0);
    return i >= 0 && i < static_cast<LRESULT>(std::size(kLocalFps)) ? static_cast<int>(i) : kLocalFpsFirst;
}
bool local_share() { return IsDlgButtonChecked(g.hwnd, IDC_LOC_SHARE) == BST_CHECKED; }  // (13.200)
bool local_light() { return IsDlgButtonChecked(g.hwnd, IDC_LOC_LIGHT) == BST_CHECKED; }

// The TCP choice. (Steam is told apart by steam_selected(): which of the two Steam roles it is follows from the two Steam IDs, see do_start.)
Transport selected_transport() {
    if (IsDlgButtonChecked(g.hwnd, IDC_TR_HOST) == BST_CHECKED) return Transport::TcpHost;
    if (IsDlgButtonChecked(g.hwnd, IDC_TR_JOIN) == BST_CHECKED) return Transport::TcpJoin;
    return Transport::TcpHost;
}

// (10.26) selected_bot_mode() and check_bot_radio() are gone with the radios: the friend starts out following you and the script's F5 key (in the game)
// switches it between following and staying put (kind 11 "mode:follow" / "mode:stay").


// 9.31: the character picked in the "Play as" drop-down ("auto", "ethan", "mia", "clancy").
bool creator_here();     // (13.148, gui_card.inl) this player is one of the two creators
bool character_earned(const std::string& key);     // (13.187, gui_card.inl) a locked one this player has earned
bool character_open_here(const std::string& key);
std::string characters_open_here();
bool pass_file_here();   // ... or says so: the file is there
int exe_alpha();
// (13.199, the owner's list: "Splitscreen character selection for both?") in local co-op each player has a character of their own. The list of the Character page belongs to player g_char_who + 1; the others' are kept here.
int g_char_who = 0;
std::string g_local_char[kLocalMax] = {"auto", "auto", "auto", "auto"};
std::string listed_character();
std::string selected_character() { return g_char_who > 0 && !g.playas_friend ? g_local_char[0] : listed_character(); }  // mine: player 1's
std::string local_character(int player) { return player <= 1 ? selected_character() : g_char_who == player - 1 ? listed_character() : g_local_char[player - 1]; }
std::string listed_character() {
    const LRESULT i = SendMessageW(g.playas, CB_GETCURSEL, 0, 0);
    const auto& list = character_choices();
    return (i >= 0 && static_cast<size_t>(i) < list.size()) ? list[static_cast<size_t>(i)].key : "auto";
}

// 10.5: ONE drop-down, TWO meanings. In network mode it is what the OTHER player sees you as (re7mp_char.json, as before). In "Ethan's friend" mode it
// is what the FRIEND looks like and your own character is left alone. Each mode keeps its own pick (play_as / friend_as in the ini).
void fill_playas(bool for_friend) {
    SendMessageW(g.playas, CB_RESETCONTENT, 0, 0);
    for (const auto& c : character_choices()) {
        const std::wstring label = (for_friend && std::string(c.key) == "auto") ? std::wstring(L"Default (the script's own body)") : widen(c.label);
        SendMessageW(g.playas, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
    SetWindowTextW(g.playas_label, for_friend ? L"Appear as:" : L"Play as:");
    SetWindowTextW(g.playas_note, for_friend ? L"(what Ethan's friend looks like; you stay as the game has you)" : L"(the other player sees you as this)");
}

void show_local_pads(bool again);  // (13.91) further down, with the rest of local co-op
void show_char_who(int who);
void show_playas_for_mode(bool first_time) {
    if (g.playas == nullptr || g.playas_label == nullptr || g.playas_note == nullptr) return;
    const bool for_friend = !network_mode_selected();
    if (!first_time && for_friend == g.playas_friend) return;
    show_char_who(0);  // (13.199)
    if (!first_time) (g.playas_friend ? g.friend_as : g.play_as_own) = selected_character();  // keep the pick of the mode being left
    g.playas_friend = for_friend;
    fill_playas(for_friend);
    for (std::string* k : {&g.friend_as, &g.play_as_own}) if (character_locked(*k) && !pass_file_here() && !character_earned(*k)) *k = "auto";  // (13.116) typed into the ini
    const int idx = character_index(for_friend ? g.friend_as : g.play_as_own);
    SendMessageW(g.playas, CB_SETCURSEL, static_cast<WPARAM>(idx < 0 ? 0 : idx), 0);
}

// (13.148) A creator may choose the locked ones too. Who that is, is known only when Steam has said who is signed in; until then the file is enough for keeping the choice.
// What the friend should look like for the engine ("" = it says nothing).
std::string friend_look_key() {
    const std::string k = g.playas_friend ? selected_character() : g.friend_as;
    return k == "auto" ? std::string() : k;
}

// (10.24) The alpha channel's two settings (re7mp.ini: channel=stable|alpha, and alpha_repo=owner/name, which beats kAlphaRepo). Plain globals, read by
// load_ini() and written by save_ini(), so nothing can write the file before the choice was read. `note` is a line for the log when the ini asked for
// something this build cannot do. Only the GUI thread touches it (the network threads get copies).
struct AlphaSetting {
    bool on = false;
    std::string repo;  // "" = no alpha is linked in this build (the button only previews its warning)
    std::string note;
};
AlphaSetting g_alpha;
bool local_selected() { return g_alpha.on && IsDlgButtonChecked(g.hwnd, IDC_TR_LOCAL) == BST_CHECKED; }

// (10.13) The Steam app id the link runs as (re7mp.ini, steam_app_id): 480 (Spacewar) unless the file says otherwise. 418370 would make the exe look like a
// second copy of the game itself to Steam.
int steam_app_id() {
    const int v = static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"steam_app_id", kSteamAppIdDefault, ini_path().c_str()));
    return v > 0 ? v : kSteamAppIdDefault;
}

// (12.31) defined further down, where the rest of the new window code is
DeathOptions death_from_ui();
BalanceOptions balance_from_ui();
void show_balance();
void update_death_ui();
void show_page(int page, bool refresh = true);

// (12.31, 16:33) launch_game= in re7mp.ini (start_options.hpp): ON unless it says no.
bool launch_wanted_now() {
    wchar_t buf[32] = {};
    GetPrivateProfileStringW(L"re7mp", L"launch_game", L"1", buf, 32, ini_path().c_str());
    return launch_wanted(narrow(buf));
}

std::string steam_persona_now();  // (12.35) defined with the other Steam helpers below

extern bool g_other_tapes;
void save_ini() {
    const std::wstring p = ini_path();
    WritePrivateProfileStringW(L"re7mp", L"game_dir", get_text(g.gamedir).c_str(), p.c_str());
    // (12.31, 16:33) Multiplayer is the default: the choice is the NEW key play_mode (network | friend). Every earlier exe wrote mode=loopback for a player who never
    // touched the radios, so reading that key would have kept them on Ethan's friend; it is taken out.
    WritePrivateProfileStringW(L"re7mp", L"mode", nullptr, p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"play_mode", widen(play_mode_ini_value(network_mode_selected())).c_str(), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"launch_game", launch_wanted_now() ? L"1" : L"0", p.c_str());  // (12.31, 16:33) written so it can be found and changed
    WritePrivateProfileStringW(L"re7mp", L"listen", nullptr, p.c_str());  // (12.31) the port is always 27015 now: an old "listen=" line is taken out
    WritePrivateProfileStringW(L"re7mp", L"peer", get_text(g.peer).c_str(), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"name", get_text(g.name).c_str(), p.c_str());
    {   // (12.35) is the name still the automatic one (the Steam name)? Typing a name of your own switches that off for good; an unchanged box keeps following Steam
        const bool automatic = name_still_auto(narrow(get_text(g.name)), g.steam_name, g.name_steam_last);
        WritePrivateProfileStringW(L"re7mp", L"name_auto", automatic ? L"1" : L"0", p.c_str());
        const std::string last = g.steam_name.empty() ? g.name_steam_last : g.steam_name;
        WritePrivateProfileStringW(L"re7mp", L"name_steam", widen(last).c_str(), p.c_str());
    }
    WritePrivateProfileStringW(L"re7mp", L"save_dir", get_text(g.savedir).c_str(), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"separate_saves", nullptr, p.c_str());  // (13.9994) always on: the old key is taken out
    WritePrivateProfileStringW(L"re7mp", L"show_log", g.log_shown ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"speedrun", IsDlgButtonChecked(g.hwnd, IDC_SPEEDRUN) == BST_CHECKED ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"check_updates",
                               IsDlgButtonChecked(g.hwnd, IDC_UPD_AUTO) == BST_CHECKED ? L"1" : L"0", p.c_str());
    const Transport tr = selected_transport();
    WritePrivateProfileStringW(L"re7mp", L"transport", steam_selected() ? L"steam" : local_selected() ? L"local" : (tr == Transport::TcpJoin ? L"tcp-join" : L"tcp-host"), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"steam_peer", get_text(g.steam_id).c_str(), p.c_str());  // (10.10)
    if (GetDlgItem(g.hwnd, IDC_LOC_LAYOUT)) {  // (13.91)
        for (int i = 0; i < kLocalMax; ++i) WritePrivateProfileStringW(L"re7mp", (L"local_p" + std::to_wstring(i + 1)).c_str(), widen(g_local_want[i]).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"local_players", std::to_wstring(local_count()).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"local_layout", std::to_wstring(local_layout_index()).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"local_fps", std::to_wstring(kLocalFps[local_fps_index()]).c_str(), p.c_str());  // (13.994)
        WritePrivateProfileStringW(L"re7mp", L"local_light", local_light() ? L"1" : L"0", p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"local_share", local_share() ? L"1" : L"0", p.c_str());  // (13.200)
    }
    WritePrivateProfileStringW(L"re7mp", L"steam_app_id", std::to_wstring(steam_app_id()).c_str(), p.c_str());  // (10.13) written so it can be found and changed
    WritePrivateProfileStringW(L"re7mp", L"bot", nullptr, p.c_str());  // (10.26) the old "bot=" line (follow / stationary / beside) is not used any more: take it out
    for (int p = 2; p <= kLocalMax; ++p) WritePrivateProfileStringW(L"re7mp", (L"local_char" + std::to_wstring(p)).c_str(), widen(local_character(p)).c_str(), ini_path().c_str());  // (13.199)
    WritePrivateProfileStringW(L"re7mp", L"play_as", widen(g.playas_friend ? g.play_as_own : selected_character()).c_str(), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"friend_as", widen(g.playas_friend ? selected_character() : g.friend_as).c_str(), p.c_str());  // 10.5
    // (12.31) story sync starts ON (still marked experimental). The key is new: every earlier exe wrote "story_sync=0" when the box was left alone, which would have kept it off.
    WritePrivateProfileStringW(L"re7mp", L"story_sync", nullptr, p.c_str());  // the old key is taken out
    WritePrivateProfileStringW(L"re7mp", L"story_sync_on", IsDlgButtonChecked(g.hwnd, IDC_STORY) == BST_CHECKED ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"enemy_sync", IsDlgButtonChecked(g.hwnd, IDC_ENEMY) == BST_CHECKED ? L"1" : L"0", p.c_str());  // 10.19
    WritePrivateProfileStringW(L"re7mp", L"other_tapes", g_other_tapes ? nullptr : L"0", p.c_str());  // (13.129) only what is not the default
    WritePrivateProfileStringW(L"re7mp", L"health_bars", IsDlgButtonChecked(g.hwnd, IDC_HEALTHBARS) == BST_CHECKED ? L"1" : L"0", p.c_str());  // 12.4
    WritePrivateProfileStringW(L"re7mp", L"boss_bar", IsDlgButtonChecked(g.hwnd, IDC_BOSSBAR) == BST_CHECKED ? L"1" : L"0", p.c_str());  // 12.176
    WritePrivateProfileStringW(L"re7mp", L"lobby4", IsDlgButtonChecked(g.hwnd, IDC_LOBBY4) == BST_CHECKED ? L"1" : L"0", p.c_str());  // (13.24)
    {   // (12.31) the death options, and the colour mode
        const DeathOptions o = death_from_ui();
        WritePrivateProfileStringW(L"re7mp", L"death_mode", std::to_wstring(o.death_mode).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"death_hold", std::to_wstring(o.hold).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"death_auto", o.auto_revives ? L"1" : L"0", p.c_str());
        const BalanceOptions b = balance_from_ui();  // (13.23)
        // (13.9994) balancing starts ON. The key is new: every earlier exe wrote "balance=0" for a player who never touched it, which would have kept it off.
        WritePrivateProfileStringW(L"re7mp", L"balance", nullptr, p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"balance_on", b.on ? L"1" : L"0", p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"balance_preset", widen(kBalancePresets[b.preset].key).c_str(), p.c_str());  // (13.55)
        WritePrivateProfileStringW(L"re7mp", L"balance_values", widen(balance_values_text(b.v)).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"balance_rank", std::to_wstring(balance_rank([&] { BalanceOptions on = b; on.on = true; on.both = false; return on; }())).c_str(), p.c_str());  // (13.115)
        WritePrivateProfileStringW(L"re7mp", L"balance_rev", std::to_wstring(kBalanceRev).c_str(), p.c_str());  // (13.9996)
        WritePrivateProfileStringW(L"balance_presets", nullptr, nullptr, p.c_str());  // (13.65) presets of your own: the section is written anew
        for (size_t i = 0; i < balance_saved().size(); ++i) WritePrivateProfileStringW(L"balance_presets", (L"p" + std::to_wstring(i)).c_str(), widen(balance_saved_text(balance_saved()[i])).c_str(), p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"balance_team", b.team ? L"1" : L"0", p.c_str());
        WritePrivateProfileStringW(L"re7mp", L"balance_both", b.both ? L"1" : L"0", p.c_str());  // (13.998)
    }
    WritePrivateProfileStringW(L"re7mp", L"channel", g_alpha.on ? L"alpha" : L"stable", p.c_str());  // (10.24)
    // (10.25) the two "coming later" boxes: saved and nothing else (future_ui.hpp). Only the program reads these two lines.
    WritePrivateProfileStringW(L"re7mp", L"biorand", nullptr, p.c_str());  // (13.55) the old switch that did nothing is taken out
    WritePrivateProfileStringW(L"re7mp", L"vr", IsDlgButtonChecked(g.hwnd, IDC_FUT_VR) == BST_CHECKED ? L"1" : L"0", p.c_str());
    // (12.31, 29 Nov) the Resident Evil 8 page: the friend's SteamID64 for croissant's installer, and the release it last installed (nothing written when empty)
    const std::wstring re8_friend = get_text(GetDlgItem(g.hwnd, IDC_RE8_FRIEND));
    WritePrivateProfileStringW(L"re7mp", L"re8_friend", re8_friend.empty() ? nullptr : re8_friend.c_str(), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"re8_friend_picked", g_re8_picked ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"re8_installed", g_re8_installed.empty() ? nullptr : widen(g_re8_installed).c_str(), p.c_str());
    // (12.31, 30 Nov) the folder with re8.exe, and whether the page looks for a newer release when the window opens
    const std::wstring re8_dir = get_text(GetDlgItem(g.hwnd, IDC_RE8_DIR));
    WritePrivateProfileStringW(L"re7mp", L"re8_dir", re8_dir.empty() ? nullptr : re8_dir.c_str(), p.c_str());
    WritePrivateProfileStringW(L"re7mp", L"re8_check_updates", IsDlgButtonChecked(g.hwnd, IDC_RE8_AUTO) == BST_CHECKED ? L"1" : L"0", p.c_str());
}

void load_ini() {
    const std::wstring p = ini_path();
    wchar_t buf[1024];
    GetPrivateProfileStringW(L"re7mp", L"game_dir", L"", buf, 1024, p.c_str());
    SetWindowTextW(g.gamedir, buf);
    GetPrivateProfileStringW(L"re7mp", L"peer", L"", buf, 1024, p.c_str());
    SetWindowTextW(g.peer, buf);
    {   // (12.35) "make the name auto fill in the re7 block as your steam name": the box shows the Steam name until the player types their own (player_name.hpp)
        wchar_t saved[1024], flag[16], last[1024];
        GetPrivateProfileStringW(L"re7mp", L"name", L"", saved, 1024, p.c_str());
        GetPrivateProfileStringW(L"re7mp", L"name_auto", L"", flag, 16, p.c_str());
        GetPrivateProfileStringW(L"re7mp", L"name_steam", L"", last, 1024, p.c_str());
        g.steam_name = steam_persona_now();
        g.name_steam_last = narrow(last);
        const bool automatic = name_auto_from_ini(narrow(flag), narrow(saved), g.steam_name, g.name_steam_last);
        const std::string shown = name_for_box(automatic, narrow(saved), g.steam_name);
        SetWindowTextW(g.name, widen(shown).c_str());
        if (automatic && !g.steam_name.empty() && shown != clean_player_name(narrow(saved)))
            log_line("Your name is now your Steam name: " + shown + " (type another name in the box to keep your own).");
        if (!g.steam_name.empty()) g.name_steam_last = g.steam_name;
    }
    GetPrivateProfileStringW(L"re7mp", L"save_dir", L"", buf, 1024, p.c_str());
    SetWindowTextW(g.savedir, buf);
    CheckDlgButton(g.hwnd, IDC_SPEEDRUN, GetPrivateProfileIntW(L"re7mp", L"speedrun", 0, p.c_str()) == 1 ? BST_CHECKED : BST_UNCHECKED);  // (13.9994)
    GetPrivateProfileStringW(L"re7mp", L"check_updates", L"1", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_UPD_AUTO, lstrcmpiW(buf, L"0") == 0 ? BST_UNCHECKED : BST_CHECKED);
    GetPrivateProfileStringW(L"re7mp", L"play_mode", L"network", buf, 1024, p.c_str());  // (12.31, 16:33) Multiplayer unless the ini says friend (start_options.hpp)
    CheckDlgButton(g.hwnd, IDC_MODE_NET, play_mode_is_network(narrow(buf)) ? BST_CHECKED : BST_UNCHECKED);  // (12.118) one switch
    GetPrivateProfileStringW(L"re7mp", L"transport", L"tcp-host", buf, 1024, p.c_str());
    // an old re7mp.ini may still say "udp": that choice is gone, so it becomes "Host"
    CheckRadioButton(g.hwnd, IDC_TR_HOST, IDC_TR_LOCAL,
                     lstrcmpiW(buf, L"steam") == 0 ? IDC_TR_STEAM : lstrcmpiW(buf, L"local") == 0 ? IDC_TR_LOCAL : (lstrcmpiW(buf, L"tcp-join") == 0 ? IDC_TR_JOIN : IDC_TR_HOST));  // 10.10: "steam" is new
    {   // (13.91) player 1 on the keyboard and player 2 on the first controller that is found, unless they chose
        const auto num = [&](const wchar_t* key, int otherwise, int lo, int hi) {
            const int v = static_cast<int>(static_cast<INT>(GetPrivateProfileIntW(L"re7mp", key, otherwise, p.c_str())));
            return v < lo || v > hi ? otherwise : v;
        };
        SendMessageW(GetDlgItem(g.hwnd, IDC_LOC_COUNT), CB_SETCURSEL, static_cast<WPARAM>(num(L"local_players", 2, 2, kLocalMax) - 2), 0);
        for (int i = 0; i < kLocalMax; ++i) {
            GetPrivateProfileStringW(L"re7mp", (L"local_p" + std::to_wstring(i + 1)).c_str(), i == 0 ? L"keyboard" : L"", buf, 1024, p.c_str());
            const std::string v = narrow(buf);
            g_local_want[i] = v == kKeyboardId || v.find(':') == 4 ? v : "";
        }
        fill_local_lists(true);
        SendMessageW(GetDlgItem(g.hwnd, IDC_LOC_LAYOUT), CB_SETCURSEL, static_cast<WPARAM>(num(L"local_layout", 0, 0, 2)), 0);
        const auto fps = std::find(std::begin(kLocalFps), std::end(kLocalFps), num(L"local_fps", kLocalFps[kLocalFpsFirst], 1, 999));  // (13.994)
        SendMessageW(GetDlgItem(g.hwnd, IDC_LOC_FPS), CB_SETCURSEL, static_cast<WPARAM>(fps == std::end(kLocalFps) ? kLocalFpsFirst : fps - std::begin(kLocalFps)), 0);
        CheckDlgButton(g.hwnd, IDC_LOC_LIGHT, num(L"local_light", 0, 0, 1) == 1 ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(g.hwnd, IDC_LOC_SHARE, num(L"local_share", 1, 0, 1) == 1 ? BST_CHECKED : BST_UNCHECKED);  // (13.200)
    }
    GetPrivateProfileStringW(L"re7mp", L"steam_peer", L"", buf, 1024, p.c_str());
    SetWindowTextW(g.steam_id, buf);
    // (10.26) an old ini's "bot=" (follow / stationary / beside / orbit) is ignored: the friend always starts out following you
    GetPrivateProfileStringW(L"re7mp", L"play_as", L"auto", buf, 1024, p.c_str());
    for (int q = 2; q <= kLocalMax; ++q) {  // (13.199)
        wchar_t c[64] = {};
        GetPrivateProfileStringW(L"re7mp", (L"local_char" + std::to_wstring(q)).c_str(), L"auto", c, 64, p.c_str());
        const std::string key = narrow(c);
        g_local_char[q - 1] = character_valid(key) ? key : "auto";
    }
    g.play_as_own = narrow(buf);  // an unknown word in the ini means "auto" (character_index says -1)
    GetPrivateProfileStringW(L"re7mp", L"friend_as", L"auto", buf, 1024, p.c_str());
    g.friend_as = narrow(buf);
    show_playas_for_mode(true);  // the drop-down shows the pick of the mode that is selected
    // (12.31) story sync starts ON (experimental, but "it should be enabled by default"); only an ini that says "story_sync_on=0" turns it off. The key of the older exes
    // (story_sync, which was 0 for everyone who never ticked it) is not read.
    GetPrivateProfileStringW(L"re7mp", L"story_sync_on", L"1", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_STORY, BST_CHECKED);  // (12.118, the owner: "the ticks that sync story events and enemies should be always on") the box is hidden and always on
    // 10.19: enemy and Molded sync starts ON; only an ini that says "0" turns it off
    GetPrivateProfileStringW(L"re7mp", L"enemy_sync", L"1", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_ENEMY, BST_CHECKED);  // (12.118) always on, hidden
    // 12.4: the health bars above enemies start ON; only an ini that says "0" turns them off
    GetPrivateProfileStringW(L"re7mp", L"health_bars", L"1", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_HEALTHBARS, lstrcmpiW(buf, L"0") == 0 ? BST_UNCHECKED : BST_CHECKED);
    // 12.176: so does the boss bar at the top of the screen
    GetPrivateProfileStringW(L"re7mp", L"boss_bar", L"1", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_BOSSBAR, lstrcmpiW(buf, L"0") == 0 ? BST_UNCHECKED : BST_CHECKED);
    // (13.24) the 4-player lobby starts OFF (experimental; and it is only offered on the alpha channel)
    GetPrivateProfileStringW(L"re7mp", L"lobby4", L"0", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_LOBBY4, lstrcmpiW(buf, L"1") == 0 ? BST_CHECKED : BST_UNCHECKED);
    {   // (12.31) what happens when a player dies (the default is "Downed and revive", held at 1 health, autosave does not revive) and the colour mode
        DeathOptions o;
        o.death_mode = static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"death_mode", 4, p.c_str()));
        o.hold = 2;  // (12.53) an old death_hold=1 in re7mp.ini is ignored
        o.auto_revives = GetPrivateProfileIntW(L"re7mp", L"death_auto", 0, p.c_str()) == 1;
        o = death_options_clean(o);
        SendMessageW(g.death_mode, CB_SETCURSEL, static_cast<WPARAM>(o.death_mode - kDeathModeFirst), 0);
        CheckDlgButton(g.hwnd, IDC_DEATH_AUTO, o.auto_revives ? BST_CHECKED : BST_UNCHECKED);
        update_death_ui();
        // (13.23) balancing starts ON since 13.9994 (the owner: "with the default being that it is turned on"); only balance_on=0 switches it off. (13.55) An ini from before the presets has two steps instead: they go on meaning what they did.
        {
            const bool on = GetPrivateProfileIntW(L"re7mp", L"balance_on", 1, p.c_str()) != 0;
            balance_saved().clear();  // (13.65)
            for (size_t i = 0; i < kBalanceSavedMax; ++i) {
                GetPrivateProfileStringW(L"balance_presets", (L"p" + std::to_wstring(i)).c_str(), L"", buf, 1024, p.c_str());
                BalanceSaved s;
                if (balance_saved_from(narrow(buf), s) && balance_saved_named(s.name) < 0) balance_saved().push_back(s);
            }
            GetPrivateProfileStringW(L"re7mp", L"balance_preset", L"", buf, 1024, p.c_str());
            const int preset = balance_preset_from(narrow(buf));
            GetPrivateProfileStringW(L"re7mp", L"balance_values", L"", buf, 1024, p.c_str());
            BalanceValues v = kBalancePresets[preset >= 0 ? preset : kBalanceRecommended].v;
            if (balance_values_from(narrow(buf), v)) {
                g.balance.on = on;
                g.balance.preset = preset;
                g.balance.v = balance_refresh(preset, v, GetPrivateProfileIntW(L"re7mp", L"balance_rev", 1, p.c_str()) < kBalanceRev);
                g.balance.team = GetPrivateProfileIntW(L"re7mp", L"balance_team", 1, p.c_str()) != 0;
                g.balance = balance_clean(g.balance);
                balance_kept() = {std::clamp(static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"balance_rank", 0, p.c_str())), 0, 3), g.balance.v};  // (13.115) an update may have changed the preset
            } else if (static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"balance_enemies", -1, p.c_str())) < 0 && static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"balance_bosses", -1, p.c_str())) < 0) {
                // (13.115) a new launcher that never had any: the recommended preset. Since the switch is on by default (13.9994) it had got the numbers of the oldest version ("Custom", without the supplies)
                g.balance = balance_with_preset(BalanceOptions{}, kBalanceRecommended);
                g.balance.on = on;
            } else {
                g.balance = balance_from_old(on, static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"balance_enemies", 1, p.c_str())), static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"balance_bosses", 1, p.c_str())));
            }
        }
        CheckDlgButton(g.hwnd, IDC_BAL_SWITCH, g.balance.on ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(g.hwnd, IDC_BAL_TEAM, g.balance.team ? BST_CHECKED : BST_UNCHECKED);
        g.balance.both = GetPrivateProfileIntW(L"re7mp", L"balance_both", 0, p.c_str()) == 1;  // (13.998)
        CheckDlgButton(g.hwnd, IDC_BAL_BOTH, g.balance.both ? BST_CHECKED : BST_UNCHECKED);
        show_balance();
    }
    // (10.25) the two "coming later" boxes start OFF; only an ini that says yes (future_flag_on) ticks one. Nothing else reads them.
    // (12.31, 29 Nov) the Resident Evil 8 page: the SteamID64 box and the release this tab last installed.
    // (12.41, 3 Dec: "the steamid64 for re8 should autofill with your current id64") The box follows YOUR id (autofill_re8_id, after the window is made) unless an id was picked or typed
    // there: re8_friend_picked=1 keeps what was saved. The old fallback to the RE7 Steam box's id (the friend's) is gone.
    GetPrivateProfileStringW(L"re7mp", L"re8_friend", L"", buf, 1024, p.c_str());
    g_re8_picked = GetPrivateProfileIntW(L"re7mp", L"re8_friend_picked", 0, p.c_str()) == 1 && buf[0] != 0;
    if (!g_re8_picked) buf[0] = 0;  // an id saved by an older exe (it was the friend's, filled from the RE7 page) is replaced by your own
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_FRIEND), buf);
    GetPrivateProfileStringW(L"re7mp", L"re8_installed", L"", buf, 64, p.c_str());
    g_re8_installed = narrow(buf);
    GetPrivateProfileStringW(L"re7mp", L"re8_dir", L"", buf, 1024, p.c_str());  // (12.31, 30 Nov) the folder with re8.exe; the box looks for a newer release unless the ini says 0
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_DIR), buf);
    GetPrivateProfileStringW(L"re7mp", L"re8_check_updates", L"1", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_RE8_AUTO, lstrcmpiW(buf, L"0") == 0 ? BST_UNCHECKED : BST_CHECKED);
    GetPrivateProfileStringW(L"re7mp", L"vr", L"0", buf, 1024, p.c_str());
    CheckDlgButton(g.hwnd, IDC_FUT_VR, future_flag_on(narrow(buf)) ? BST_CHECKED : BST_UNCHECKED);
    // (10.24) the alpha channel: everyone starts on the normal releases; only an ini that says "alpha" (the Join button writes it) is on the alpha.
    // (13.148) ... and an alpha that starts without any settings: it was on the normal channel, so local co-op was not to be seen (the owner: "where is the local co op?")
    GetPrivateProfileStringW(L"re7mp", L"channel", exe_alpha() > 0 ? L"alpha" : L"stable", buf, 1024, p.c_str());
    g_alpha.on = lstrcmpiW(buf, L"alpha") == 0;
    GetPrivateProfileStringW(L"re7mp", L"alpha_repo", L"", buf, 1024, p.c_str());
    g_alpha.repo = narrow(buf);
    g_alpha.note.clear();
    if (g_alpha.repo.empty()) g_alpha.repo = alpha_default_repo();  // (10.25) the link set in alpha_channel.hpp (the same repository as the normal releases)
    if (!g_alpha.repo.empty() && !valid_repo_name(g_alpha.repo)) {
        g_alpha.note = "re7mp.ini: alpha_repo=" + g_alpha.repo + " is not a GitHub repository name (owner/name): the alpha is not used.";
        g_alpha.repo.clear();
    }
    if (g_alpha.on && g_alpha.repo.empty()) {
        g_alpha.on = false;
        if (g_alpha.note.empty()) g_alpha.note = "re7mp.ini says channel=alpha but this build has no alpha linked: staying on the normal releases.";
    }
    if (!g_alpha.on && IsDlgButtonChecked(g.hwnd, IDC_TR_LOCAL) == BST_CHECKED) CheckRadioButton(g.hwnd, IDC_TR_HOST, IDC_TR_LOCAL, IDC_TR_HOST);  // (13.91) this is read after the connection
}

// ---------------------------------------------------------------- finding the game

// (12.31, 29 Nov) The folder of a running game by its exe name (Resident Evil 7: re7.exe; the Resident Evil 8 tab asks for re8.exe).
std::optional<fs::path> find_running_game(const wchar_t* exe_name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return std::nullopt;
    std::optional<fs::path> result;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (lstrcmpiW(pe.szExeFile, exe_name) != 0) continue;
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (!h) continue;
            wchar_t buf[MAX_PATH * 2];
            DWORD n = static_cast<DWORD>(sizeof(buf) / sizeof(buf[0]));
            if (QueryFullProcessImageNameW(h, 0, buf, &n)) result = fs::path(std::wstring(buf, n)).parent_path();
            CloseHandle(h);
            if (result) break;
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return result;
}
std::optional<fs::path> find_running_re7() { return find_running_game(L"re7.exe"); }

std::optional<fs::path> find_re7_via_steam() {
    std::vector<fs::path> roots;
    wchar_t buf[MAX_PATH * 2];
    DWORD size = sizeof(buf);  // bytes
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, buf, &size) ==
        ERROR_SUCCESS) {
        roots.emplace_back(std::wstring(buf));
    }
    roots.emplace_back(L"C:\\Program Files (x86)\\Steam");
    for (const auto& r : roots) {
        if (auto p = find_re7_in_steam(r)) return p;
    }
    return std::nullopt;
}

// (9.42) The Steam account that is signed in right now: a registry value Steam keeps up to date (0 when Steam is not running or nobody is
// signed in). A plain read; nothing is sent to Steam and nothing of Steam's is changed.
// (12.53) defined further down, next to the Linux home-folder lookup
std::vector<fs::path> re8_steam_roots();
uint32_t linux_active_user();
extern std::string g_steam_account_how;  // (12.68) defined next to linux_active_user

uint32_t steam_active_user() {
    DWORD v = 0;
    DWORD size = sizeof(v);  // bytes
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", L"ActiveUser", RRF_RT_REG_DWORD, nullptr, &v,
                     &size) == ERROR_SUCCESS && v != 0) {
        return static_cast<uint32_t>(v);
    }
    // (12.53, 4 Dec: "the exe says steam is running but not signed in on linux") under Proton / Wine that key is empty: Linux Steam keeps it in ~/.steam/registry.vdf
    if (g_host_os == HostOs::Linux) return linux_active_user();
    return 0;
}

// The RE7 save folder of the account Steam is signed in as (else the last one that signed in, else the one with the newest save).
SaveDirChoice choose_save_dir_via_steam() {
    // (12.53, 4 Dec: on a Steam Deck "no RE7 save folder was found under C:\Program Files (x86)\Steam\userdata") the same Steam folders the RE8 page looks in: on Linux
    // Linux Steam's own (~/.local/share/Steam: Proton keeps a game's saves in its userdata), then the registry's SteamPath, then the default Windows folder
    const std::vector<fs::path> roots = re8_steam_roots();
    const uint32_t active = steam_active_user();
    SaveDirChoice first_miss;
    for (const auto& r : roots) {
        SaveDirChoice c = choose_save_dir(r, active);
        if (c.how != DirHow::None) return c;
        if (first_miss.why.empty()) first_miss = c;
    }
    return first_miss;
}

std::string g_save_dir_why;  // why the last detection found nothing (shown when save sharing starts off)

bool detect_save_dir(bool quiet) {
    const SaveDirChoice c = choose_save_dir_via_steam();
    if (c.how != DirHow::None) {
        g_save_dir_why.clear();
        SetWindowTextW(g.savedir, c.dir.wstring().c_str());
        log_line("Found your save folder: " + c.dir.u8string());
        log_line("  Steam account " + std::to_string(c.account) + ": " + c.why + ".");
        return true;
    }
    g_save_dir_why = c.why;
    if (!quiet) log_line("Could not find the save folder (...\\userdata\\<id>\\418370\\remote\\win64_save): " + c.why + ". You can type it in.");
    return false;
}

// RE7 loads saves from the Steam account that is signed in. If the folder in the box (kept from an earlier run in re7mp.ini, or found before
// Steam switched accounts) is another account's userdata folder, replace it. A path that is not a userdata folder is never touched.
void fix_save_dir_for_active_account() {
    const SaveDirChoice c = choose_save_dir_via_steam();
    const DirCorrection fix = correct_save_dir(fs::path(get_text(g.savedir)), c);
    if (!fix.change) return;
    SetWindowTextW(g.savedir, c.dir.wstring().c_str());
    log_line("Save folder: " + fix.why + ": " + c.dir.u8string());
}

bool detect_game(bool quiet) {
    if (auto p = find_running_re7(); p && !is_local_copy(*p)) {  // (13.91: a local player's copy is not the game's folder)
        SetWindowTextW(g.gamedir, p->wstring().c_str());
        log_line("Found RE7 (it is running): " + p->u8string());
        return true;
    }
    if (auto p = find_re7_via_steam()) {
        SetWindowTextW(g.gamedir, p->wstring().c_str());
        log_line("Found RE7 in your Steam library: " + p->u8string());
        return true;
    }
    if (!quiet) log_line("Could not find RE7 automatically. Use Browse to pick the folder that contains re7.exe.");
    return false;
}

void browse_game() {
    BROWSEINFOW bi{};
    bi.hwndOwner = g.hwnd;
    bi.lpszTitle = L"Select your Resident Evil 7 folder (the one containing re7.exe)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    wchar_t path[MAX_PATH];
    if (SHGetPathFromIDListW(pidl, path)) SetWindowTextW(g.gamedir, path);
    CoTaskMemFree(pidl);
}

// ---------------------------------------------------------------- Lua script install

std::string load_resource(int id) {
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return {};
    HGLOBAL mem = LoadResource(nullptr, res);
    if (!mem) return {};
    const DWORD size = SizeofResource(nullptr, res);
    const char* data = static_cast<const char*>(LockResource(mem));
    if (!data) return {};
    return std::string(data, size);
}
std::string load_lua_resource() { return load_resource(kLuaResourceId); }
std::vector<uint8_t> load_resource_bytes(int id) {
    const std::string s = load_resource(id);
    return std::vector<uint8_t>(s.begin(), s.end());
}

bool game_dir_ok(fs::path& out) {
    const std::wstring t = get_text(g.gamedir);
    std::error_code ec;
    if (t.empty() || !fs::is_directory(fs::path(t), ec)) return false;
    out = fs::path(t);
    return true;
}

// ---------------------------------------------------------------- (10.10) Steam invites

constexpr UINT kMsgFriends = WM_APP + 2;
constexpr UINT kFriendMenuBase = 5000;

// Where steam_api64.dll may be: the RE7 folder first (the game's own, the one the other mod uses), then Steam's own folder.
std::vector<fs::path> steam_dll_dirs() {
    std::vector<fs::path> dirs;
    fs::path game;
    if (game_dir_ok(game)) dirs.push_back(game);
    wchar_t buf[MAX_PATH * 2];
    DWORD size = sizeof(buf);  // bytes
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS) dirs.emplace_back(std::wstring(buf));
    dirs.emplace_back(L"C:\\Program Files (x86)\\Steam");
    return dirs;
}

// The Steam ID of the account signed in to Steam right now (0 when Steam is not running).
uint64_t my_steam_id() { return steam64_from_account(steam_active_user()); }

// (13.88) The minutes this player has on RE7, from Steam's own file for the account signed in now (the newest number Steam wrote; -1 = not known). Only that number leaves the file.
int my_re7_minutes() {
    const uint32_t account = steam_active_user();
    if (account == 0) return -1;
    for (const fs::path& steam : re8_steam_roots()) {
        std::ifstream f(steam / L"userdata" / std::to_wstring(account) / L"config" / L"localconfig.vdf", std::ios::binary);
        if (!f) continue;
        const std::string vdf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (const int m = parse_app_playtime(vdf, kSteamAppIdRe7); m >= 0) return m;
    }
    return -1;
}

// (13.185) RE7's achievements of this player, from Steam's own file for its library page; `names`: what they are called, in the language of this Steam.
std::map<int, std::string> g_trophy_names, g_trophy_icons;  // g_trophy_icons: the file of each picture
// re8: (13.187, the owner: "we should do the steam achievements for 8 too") the same of Resident Evil 8; its numbers stand 100 higher in the two lists.
Trophies my_trophies(bool re8 = false) {
    const uint32_t account = steam_active_user(), app = re8 ? 1196590u : kSteamAppIdRe7;
    const std::string head = re8 ? "" : kTrophyHead7;
    const int add = re8 ? 100 : 0;
    if (g_trophy_icons.lower_bound(add + 1) == g_trophy_icons.lower_bound(add + 65)) for (const fs::path& steam : re8_steam_roots()) {  // (13.187) names and pictures first: the others wear them too, whoever is signed in here
        std::ifstream s(steam / L"appcache" / L"stats" / (L"UserGameStatsSchema_" + std::to_wstring(app) + L".bin"), std::ios::binary);
        if (!s) continue;
        read_trophy_names(std::string((std::istreambuf_iterator<char>(s)), std::istreambuf_iterator<char>()), g_trophy_names, &g_trophy_icons, head, add);
        break;
    }
    if (account == 0) return {};
    for (const fs::path& steam : re8_steam_roots()) {
        std::ifstream f(steam / L"userdata" / std::to_wstring(account) / L"config" / L"librarycache" / (std::to_wstring(app) + L".json"), std::ios::binary);
        if (!f) continue;
        const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        Trophies t = read_trophies(text, &g_trophy_names, head, add);
        if (t.got < 0) continue;
        const auto whole = [&](const std::wstring& name) {
            std::ifstream s(steam / L"appcache" / L"stats" / (name + std::to_wstring(app) + L".bin"), std::ios::binary);
            return s ? std::string((std::istreambuf_iterator<char>(s)), std::istreambuf_iterator<char>()) : std::string();
        };
        t.mask |= read_trophy_times(whole(L"UserGameStatsSchema_"), whole(L"UserGameStats_" + std::to_wstring(account) + L"_"), head);  // (13.187)
        return t;
    }
    return {};
}

// (12.35) The Steam name for the "Your name" box: the PersonaName (what friends see) of the account signed in now, or failing that the one signed in last, from Steam's
// own config\loginusers.vdf. Never the login name. "" when Steam is not installed or the file has no such account.
std::string steam_persona_now() {
    // (12.53) the first Steam folder that has the file (on Linux: Linux Steam's own folder; see re8_steam_roots)
    std::ifstream f;
    for (const fs::path& steam : re8_steam_roots()) {
        f.open(steam / L"config" / L"loginusers.vdf", std::ios::binary);
        if (f) break;
        f.clear();
    }
    if (!f) return std::string();
    const std::string vdf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    uint64_t who = my_steam_id();
    if (who == 0) who = parse_loginusers_most_recent(vdf);
    if (who == 0) return std::string();
    return clean_player_name(parse_loginusers_persona(vdf, who, false));
}

void put_on_clipboard(const std::wstring& text) {
    if (!OpenClipboard(g.hwnd)) return;
    EmptyClipboard();
    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    if (HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* p = GlobalLock(h)) {
            std::memcpy(p, text.c_str(), bytes);
            GlobalUnlock(h);
            if (SetClipboardData(CF_UNICODETEXT, h) == nullptr) GlobalFree(h);
        } else {
            GlobalFree(h);
        }
    }
    CloseClipboard();
}


// The friends list is read on a short-lived thread (starting Steam's interface can take a moment) and shown as a menu when it is ready.
struct FriendsFetch {
    std::mutex mu;
    bool busy = false;
    std::vector<SteamFriendInfo> list;
    std::string err;
    int target = IDC_STEAM_ID;  // (12.32) the box the pick goes into: the Resident Evil 7 page's Steam ID box, or the Resident Evil 8 page's friend box (IDC_RE8_FRIEND)
};
FriendsFetch g_friends;

void start_friends_fetch(int target = IDC_STEAM_ID) {
    if (g.ui_running) return;  // a running link has the Steam interface open; asking again would shut that one down
    {
        std::lock_guard<std::mutex> lk(g_friends.mu);
        if (g_friends.busy) return;
        g_friends.busy = true;
        g_friends.target = target;
    }
    log_line("Steam: reading your friends list...");
    const auto dirs = steam_dll_dirs();
    const HWND hw = g.hwnd;
    const int app = steam_app_id();
    std::thread([dirs, hw, app] {
        std::string err;
        auto list = steam_friends_once(dirs, err, app);
        {
            std::lock_guard<std::mutex> lk(g_friends.mu);
            g_friends.list = std::move(list);
            g_friends.err = err;
            g_friends.busy = false;
        }
        PostMessageW(hw, kMsgFriends, 0, 0);
    }).detach();
}

void show_friend_picker(const std::vector<SteamFriendInfo>& list);
void show_friends_menu() {
    std::vector<SteamFriendInfo> list;
    std::string err;
    int target = IDC_STEAM_ID;
    {
        std::lock_guard<std::mutex> lk(g_friends.mu);
        list = g_friends.list;
        err = g_friends.err;
        target = g_friends.target;
    }
    const bool for_re8 = false;  // (12.42) "Pick a friend..." on the Resident Evil 8 page is gone: this menu only serves the Resident Evil 7 page again
    (void)target;
    if (list.empty()) {
        log_line("Steam: " + (err.empty() ? std::string("no friends were listed") : err));
        const std::wstring msg = L"Could not list your Steam friends: " + widen(err.empty() ? "none were listed" : err) +
                                 (for_re8 ? L"\n\nYou can still paste your friend's SteamID64: 17 digits starting 7656119. It is in the address of their Steam profile "
                                            L"(steamcommunity.com/profiles/<the number>); a friend with a custom address can be looked up at steamid.io."
                                          : L"\n\nYou can still type your friend's Steam ID (17 digits) or paste their invite line.");
        MessageBoxW(g.hwnd, msg.c_str(), L"Molded Together Launcher", MB_ICONINFORMATION);
        return;
    }
    log_line("Steam: " + std::to_string(list.size()) + " friend(s) listed" + (err.empty() ? std::string() : " (" + err + ")") + ".");
    show_friend_picker(list);
}

// ---------------------------------------------------------------- (12.35) Steam's own invites: "Join Game" in the friends list, "Invite to Game" in the overlay
// The owner (2 Dec): "streamline the steam invites to see if people can invite others through steam overlay". While a link runs, the host's friends list shows "waiting for a
// friend" with a connect line (steam_transport.cpp). The friend who uses "Join Game" or accepts the invite reaches THIS exe only if Steam is started in it and its callbacks
// are pumped, so while the window is open with "Steam invites" chosen and no link running, the exe keeps Steam started (a handle onto the exe's one Steam connection) and
// pumps it about once a second. A request fills the Friend's ID box and, after a Yes, presses Start. UNVERIFIED in the real game: whether Steam hands "Join Game" to a
// program that runs as Spacewar (480) is what the log lines are for. Side effect: while this is on, Steam shows you as playing Spacewar.
constexpr UINT kMsgListen = WM_APP + 3;
void do_start(bool meet = false);
// (13.155, the owner: "when you invite/use a friend id that should begin the exe connection so you can see each others badge and characters before starting up the game, otherwise the game will be visible over the lobby")
// The connection runs and RE7 has not been started by this launcher yet: Start is "Start the game" then, and "Leave lobby" is beside "Give host".
bool g_lobby_first = false;
bool g_re7_seen = false;       // (13.156) RE7 was open during this session
ULONGLONG g_re7_asked_at = 0;  // (13.156) when Steam was asked to start it
bool g_re7_hooked = false;     // (13.156, the owner: "once the game is started and hooked then it should change to stop") heard from the script since RE7 was opened
bool re7_coming();             // started, not hooked yet: "Starting RE7...", with "Leave lobby" as the way out
bool own_re7_open();
ULONGLONG g_id_typed_at = 0;  // a friend's ID was typed or pasted: connected a moment after the last key
void set_bar(int id, const BarView& v);  // (13.66)
void show_if(int id, bool on);
void look_for_seed(bool again);  // (13.55) with the BioRand page below
bool seed_job_running();
bool seed_job_writes();  // (13.66) ... and it is changing the game folder
void show_seed_status(const Status& st);  // (13.66)
bool seed_ready(const fs::path& game);  // (13.60)
void update_enabled();


// ---------------------------------------------------------------- (12.120) THE FRIEND PICKER
// The owner (12 Dec): "the pick a friend needs to be more friendly and easier to find and choose a friend to invite ... showing the profile picture of the steam
// accounts? ... what about being able to invite someone from the steam chat?" -> "Build the new steam invite system". A window of its own instead of the old menu:
// a search box, the friends with their Steam picture, name and status (playing RE7 / online / away / offline, in that order), and two buttons:
//   Invite through Steam  sends Steam's game invite (it appears in their Steam chat), puts their ID in the Friend's ID box and offers to press Start;
//                         when they accept, their launcher fills in your ID and asks them to join (on_steam_join, 12.35)
//   Use this friend       only puts their ID in the box (as the old menu did); a double-click does the same.
COLORREF rgb_of(uint32_t c);
void set_dark_title_bar(HWND h, bool dark);
// (13.144) The windows that open over ours: dark buttons and scroll bars, and the head of a list (Windows has a dark one, but writes on it in black: the colour of its words is ours).
void set_theme_of(HWND h, const wchar_t* name, const wchar_t* ids);
BOOL CALLBACK theme_child_proc(HWND child, LPARAM);
WNDPROC g_list_proc = nullptr;
LRESULT CALLBACK list_head_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NOTIFY) {
        const auto* n = reinterpret_cast<const NMHDR*>(lp);
        if (n->code == static_cast<UINT>(NM_CUSTOMDRAW) && n->hwndFrom == reinterpret_cast<HWND>(SendMessageW(hw, LVM_GETHEADER, 0, 0))) {
            const auto* c = reinterpret_cast<const NMCUSTOMDRAW*>(lp);
            if (c->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (c->dwDrawStage == CDDS_ITEMPREPAINT) { SetTextColor(c->hdc, RGB(0xED, 0xE8, 0xDE)); return CDRF_DODEFAULT; }
        }
    }
    return CallWindowProcW(g_list_proc, hw, msg, wp, lp);
}
void dark_popup(HWND wnd, HWND list) {
    EnumChildWindows(wnd, theme_child_proc, 0);
    if (!list) return;
    set_theme_of(list, L"DarkMode_Explorer", nullptr);
    set_theme_of(reinterpret_cast<HWND>(SendMessageW(list, LVM_GETHEADER, 0, 0)), L"DarkMode_ItemsView", nullptr);
    g_list_proc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(list, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(list_head_proc)));
}

struct FriendPicker {
    HWND wnd = nullptr, search = nullptr, list = nullptr, invite = nullptr, use = nullptr;
    std::vector<SteamFriendInfo> all;
    std::vector<size_t> shown;  // indices into `all`, filtered by the search
    int done = 0;               // 1 use, 2 invite, -1 closed
    size_t pick = 0;
};
FriendPicker g_fp;
bool g_lobby_invite = false;  // (13.24) the picker was opened by "Invite friends...": invite, and leave the Steam ID box alone
bool lobby4_on();             // (13.24)

std::wstring friend_status(const SteamFriendInfo& f) {
    if (f.in_re7) return L"Playing Resident Evil 7";
    switch (f.state) {
        case 0: return L"Offline";
        case 2: return L"Busy";
        case 3: return L"Away";
        case 4: return L"Snooze";
        default: return L"Online";
    }
}

void fp_fill() {
    const std::wstring q = get_text(g_fp.search);
    std::wstring ql = q;
    for (auto& c : ql) c = static_cast<wchar_t>(towlower(c));
    g_fp.shown.clear();
    for (size_t i = 0; i < g_fp.all.size(); ++i) {
        std::wstring n = widen(g_fp.all[i].name);
        for (auto& c : n) c = static_cast<wchar_t>(towlower(c));
        if (ql.empty() || n.find(ql) != std::wstring::npos || widen(std::to_string(g_fp.all[i].id)).find(q) != std::wstring::npos) g_fp.shown.push_back(i);
    }
    SendMessageW(g_fp.list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(g_fp.list, LB_RESETCONTENT, 0, 0);
    for (size_t k = 0; k < g_fp.shown.size(); ++k) SendMessageW(g_fp.list, LB_ADDSTRING, 0, static_cast<LPARAM>(k));
    if (!g_fp.shown.empty()) SendMessageW(g_fp.list, LB_SETCURSEL, 0, 0);
    SendMessageW(g_fp.list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_fp.list, nullptr, TRUE);
    EnableWindow(g_fp.invite, !g_fp.shown.empty());
    EnableWindow(g_fp.use, !g_fp.shown.empty());
}

// ---- (13.24) the lobby rows: name, state, and a Kick box the host can click (two players too) --------------------------------------------------------
RECT lobby_mic_rect(const RECT& item) {  // (13.208) the microphone sign: in the middle at the top, between the hours and the sticker
    const int x = (item.left + item.right - S(10)) / 2;
    return RECT{x - S(9), item.top + S(5), x + S(9), item.top + S(23)};  // (13.211, the owner: "make the microphone icons for the launcher smaller": 18, was 30)
}
RECT lobby_kick_rect(const RECT& item) {
    return RECT{item.right - S(68), item.bottom - S(38), item.right - S(20), item.bottom - S(16)};  // (13.108) in the slot's corner
}

// (13.88, the owner: "make the launcher show the steam pfp of the person that has joined in the lobby section of the exe to the left of their name") Each player's Steam picture, by Steam ID.
// Steam loads it when it is first asked for, so the timer asks once a second until it is here (every 30 s after a minute without one). Until then, and over TCP: their first letter.
struct LobbyPic { SteamFriendInfo f; int tries = 0; ULONGLONG at = 0; };
std::map<uint64_t, LobbyPic> g_lobby_pics;
std::vector<uint64_t> g_slot_voice;  // (13.208) who each row is, for the voice chat
std::vector<uint64_t> g_lobby_who;  // whose picture each row shows (0 = none)

void lobby_pics_tick() {
    for (const uint64_t id : g_lobby_who) {
        if (account_from_steam64(id) == 0) continue;
        LobbyPic& p = g_lobby_pics[id];
        const ULONGLONG now = GetTickCount64();
        if (!p.f.avatar_rgba.empty() || (p.at != 0 && now - p.at < (p.tries < 60 ? 1000u : 30000u))) continue;
        p.at = now;
        ++p.tries;
        if (steam_avatar_now(id, p.f)) InvalidateRect(g.st_remote, nullptr, FALSE);
    }
}

void draw_avatar(HDC dc, const RECT& ar, const SteamFriendInfo* f, const std::wstring& name) {
    const int w = ar.right - ar.left, h = ar.bottom - ar.top;
    if (f && !f->avatar_rgba.empty() && f->avatar_w > 0 && f->avatar_h > 0) {
        std::vector<uint8_t> bgra(f->avatar_rgba.size());
        for (size_t i = 0; i + 3 < bgra.size(); i += 4) {
            bgra[i] = f->avatar_rgba[i + 2];
            bgra[i + 1] = f->avatar_rgba[i + 1];
            bgra[i + 2] = f->avatar_rgba[i];
            bgra[i + 3] = 255;
        }
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = f->avatar_w;
        bi.bmiHeader.biHeight = -f->avatar_h;  // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, nullptr);
        StretchDIBits(dc, ar.left, ar.top, w, h, 0, 0, f->avatar_w, f->avatar_h, bgra.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
        return;
    }
    HBRUSH gb = CreateSolidBrush(RGB(90, 96, 92));  // no picture (yet): the first letter on a grey square
    FillRect(dc, &ar, gb);
    DeleteObject(gb);
    const wchar_t first[2] = {name.empty() ? L'?' : static_cast<wchar_t>(towupper(name[0])), 0};
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(240, 240, 240));
    RECT tr = ar;
    DrawTextW(dc, first, 1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

// (13.108) the rows are drawn by draw_slot (gui_look.inl). A row is "<name>\t<state>[\t<hours>]" (13.88)
// A click on a row: only a click inside its Kick box does something, and only after a yes
void their_card(size_t row, const std::wstring& name);
bool voice_row_clicked(size_t row);  // (13.208) gui_voice.inl
void lobby_row_clicked() {
    const LRESULT i = SendMessageW(g.st_remote, LB_GETCURSEL, 0, 0);
    const bool empty_slot = i >= 0 && SendMessageW(g.st_remote, LB_GETITEMDATA, static_cast<WPARAM>(i), 0) == 1;
    SendMessageW(g.st_remote, LB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    if (empty_slot) {  // (13.108) an empty place: the friends list
        if (network_mode_selected() && steam_selected()) PostMessageW(g.hwnd, WM_COMMAND, g.ui_running ? IDC_INVITE : IDC_STEAM_PICK, 0);
        return;
    }
    if (i < 0) return;
    const bool can_kick = static_cast<size_t>(i) < g.row_ids.size() && g.row_ids[static_cast<size_t>(i)] != 0 && g.ui_running;
    const DWORD mp = GetMessagePos();
    POINT pt{static_cast<short>(LOWORD(mp)), static_cast<short>(HIWORD(mp))};
    ScreenToClient(g.st_remote, &pt);
    RECT ir{};
    SendMessageW(g.st_remote, LB_GETITEMRECT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&ir));
    const RECT mr = lobby_mic_rect(ir);
    if (PtInRect(&mr, pt) && voice_row_clicked(static_cast<size_t>(i))) return;  // (13.208)
    const RECT kr = lobby_kick_rect(ir);
    wchar_t text[256] = {0};
    if (SendMessageW(g.st_remote, LB_GETTEXTLEN, static_cast<WPARAM>(i), 0) < 255) SendMessageW(g.st_remote, LB_GETTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(text));
    std::wstring name(text);
    name = name.substr(0, name.find(L'\t'));
    if (!can_kick || !PtInRect(&kr, pt)) return their_card(static_cast<size_t>(i), name);  // (13.129) anywhere else on the tape: that player's card
    const uint64_t id = g.row_ids[static_cast<size_t>(i)];
    if (MessageBoxW(g.hwnd, (L"Remove " + name + L" from the game?\n\nTheir link stops, and they cannot come back until you press Stop.").c_str(),
                    widen(ui_theme::app_title()).c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES) {
        if (!g_demo) g.engine.kick(id);
        log_line("Lobby: asked to remove " + narrow(name) + ".");
    }
}

bool lobby4_on() { return g_alpha.on && g.lobby4 && IsDlgButtonChecked(g.hwnd, IDC_LOBBY4) == BST_CHECKED; }

void fp_draw(const DRAWITEMSTRUCT* d) {
    if (d->itemID == static_cast<UINT>(-1) || d->itemID >= g_fp.shown.size()) return;
    const SteamFriendInfo& f = g_fp.all[g_fp.shown[d->itemID]];
    const auto pal = pal_now();
    const bool sel = (d->itemState & ODS_SELECTED) != 0;
    const COLORREF bg = sel ? rgb_of(ui_theme::accent_of(pal, ui_theme::Game::Re7)) : rgb_of(pal.edit_bg);
    const COLORREF fg = sel ? rgb_of(pal.on_accent) : rgb_of(pal.edit_text);
    HBRUSH b = CreateSolidBrush(bg);
    FillRect(d->hDC, &d->rcItem, b);
    DeleteObject(b);
    const int pad = S(4), av = (d->rcItem.bottom - d->rcItem.top) - 2 * pad;
    RECT ar{d->rcItem.left + pad, d->rcItem.top + pad, d->rcItem.left + pad + av, d->rcItem.top + pad + av};
    if (!f.avatar_rgba.empty() && f.avatar_w > 0 && f.avatar_h > 0) {
        std::vector<uint8_t> bgra(f.avatar_rgba.size());
        for (size_t i = 0; i + 3 < bgra.size(); i += 4) {
            bgra[i] = f.avatar_rgba[i + 2];
            bgra[i + 1] = f.avatar_rgba[i + 1];
            bgra[i + 2] = f.avatar_rgba[i];
            bgra[i + 3] = 255;
        }
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = f.avatar_w;
        bi.bmiHeader.biHeight = -f.avatar_h;  // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(d->hDC, HALFTONE);
        StretchDIBits(d->hDC, ar.left, ar.top, av, av, 0, 0, f.avatar_w, f.avatar_h, bgra.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
    } else {  // no picture (yet): the first letter on a grey square
        HBRUSH gb = CreateSolidBrush(RGB(90, 96, 92));
        FillRect(d->hDC, &ar, gb);
        DeleteObject(gb);
        const std::wstring n = widen(f.name);
        const wchar_t first[2] = {n.empty() ? L'?' : static_cast<wchar_t>(towupper(n[0])), 0};
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, RGB(240, 240, 240));
        DrawTextW(d->hDC, first, 1, &ar, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    // a dot in the status colour on the picture's corner
    const COLORREF dot = f.in_re7 ? RGB(144, 186, 60) : f.state == 0 ? RGB(110, 110, 110) : (f.state == 3 || f.state == 4) ? RGB(220, 170, 60) : RGB(87, 203, 222);
    {
        HBRUSH db = CreateSolidBrush(dot);
        HGDIOBJ ob = SelectObject(d->hDC, db);
        HGDIOBJ op = SelectObject(d->hDC, GetStockObject(NULL_PEN));
        Ellipse(d->hDC, ar.right - S(10), ar.bottom - S(10), ar.right + S(2), ar.bottom + S(2));
        SelectObject(d->hDC, op);
        SelectObject(d->hDC, ob);
        DeleteObject(db);
    }
    SetBkMode(d->hDC, TRANSPARENT);
    RECT nr{ar.right + S(10), d->rcItem.top + pad, d->rcItem.right - pad, (d->rcItem.top + d->rcItem.bottom) / 2 + S(2)};
    HGDIOBJ of = SelectObject(d->hDC, g.font_title ? g.font_title : g.font);
    SetTextColor(d->hDC, fg);
    const std::wstring name = widen(f.name.empty() ? std::to_string(f.id) : f.name);
    DrawTextW(d->hDC, name.c_str(), -1, &nr, DT_LEFT | DT_BOTTOM | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(d->hDC, g.font);
    RECT sr{nr.left, nr.bottom, nr.right, d->rcItem.bottom - pad};
    SetTextColor(d->hDC, sel ? fg : dot);
    const std::wstring st = friend_status(f);
    DrawTextW(d->hDC, st.c_str(), -1, &sr, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(d->hDC, of);
    if (d->itemState & ODS_FOCUS) DrawFocusRect(d->hDC, &d->rcItem);
}

LRESULT CALLBACK fp_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_MEASUREITEM: {
            auto* m = reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
            m->itemHeight = static_cast<UINT>(S(48));
            return TRUE;
        }
        case WM_DRAWITEM:
            fp_draw(reinterpret_cast<const DRAWITEMSTRUCT*>(lp));
            return TRUE;
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC:
            if (g.br_window && g.br_edit) {
                const auto pal = pal_now();
                HDC dc = reinterpret_cast<HDC>(wp);
                SetTextColor(dc, rgb_of(msg == WM_CTLCOLORSTATIC ? pal.text : pal.edit_text));
                SetBkColor(dc, rgb_of(msg == WM_CTLCOLORSTATIC ? pal.window : pal.edit_bg));
                return reinterpret_cast<LRESULT>(msg == WM_CTLCOLORSTATIC ? g.br_window : g.br_edit);
            }
            break;
        case WM_ERASEBKGND:
            if (g.br_window) {
                RECT rc{};
                GetClientRect(h, &rc);
                FillRect(reinterpret_cast<HDC>(wp), &rc, g.br_window);
                return 1;
            }
            break;
        case WM_COMMAND: {
            const int id = LOWORD(wp), code = HIWORD(wp);
            if (id == 201 && code == EN_CHANGE) { fp_fill(); return 0; }
            const LRESULT cur = SendMessageW(g_fp.list, LB_GETCURSEL, 0, 0);
            const bool have = cur != LB_ERR && static_cast<size_t>(cur) < g_fp.shown.size();
            if ((id == 202 && code == LBN_DBLCLK) || id == 204 || id == IDOK) {
                if (have) { g_fp.pick = g_fp.shown[static_cast<size_t>(cur)]; g_fp.done = 1; }
                return 0;
            }
            if (id == 203) {
                if (have) { g_fp.pick = g_fp.shown[static_cast<size_t>(cur)]; g_fp.done = 2; }
                return 0;
            }
            if (id == IDCANCEL || id == 205) { g_fp.done = -1; return 0; }
            break;
        }
        case WM_CLOSE:
            g_fp.done = -1;
            return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void invite_friend_through_steam(const SteamFriendInfo& f);
void save_ini();

void show_friend_picker(const std::vector<SteamFriendInfo>& list) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = fp_proc;
        wc.hInstance = g.inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"Re7mpFriendPicker";
        RegisterClassExW(&wc);
        registered = true;
    }
    g_fp = FriendPicker{};
    g_fp.all = list;
    RECT pr{};
    GetWindowRect(g.hwnd, &pr);
    const int W = S(440), H = S(560);
    g_fp.wnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"Re7mpFriendPicker", L"Invite a Steam friend", WS_POPUP | WS_CAPTION | WS_SYSMENU,
                               pr.left + (pr.right - pr.left - W) / 2, pr.top + S(60), W, H, g.hwnd, nullptr, g.inst, nullptr);
    if (!g_fp.wnd) return;
    set_dark_title_bar(g_fp.wnd, true);
    auto child = [&](const wchar_t* cls, const wchar_t* text, DWORD style, DWORD ex, int x, int y, int w, int hh, int id) {
        HWND c = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(hh), g_fp.wnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g.inst, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g.font), TRUE);
        return c;
    };
    child(L"STATIC", L"Pick the friend to play with. \"Invite through Steam\" sends them a game invite in their Steam chat; when they accept, their launcher "
                     L"fills in your ID and asks them to join.", 0, 0, 12, 10, 410, 54, -1);  // (13.9997: three lines; at 36 the third was cut off)
    g_fp.search = child(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 12, 68, 410, 24, 201);
    SendMessageW(g_fp.search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Search your friends"));
    g_fp.list = child(L"LISTBOX", L"", LBS_OWNERDRAWFIXED | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 12, 100, 410, 374, 202);
    g_fp.invite = child(L"BUTTON", L"Invite through Steam", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, 12, 484, 160, 30, 203);
    g_fp.use = child(L"BUTTON", L"Use this friend", BS_PUSHBUTTON | WS_TABSTOP, 0, 180, 484, 140, 30, 204);
    child(L"BUTTON", L"Close", BS_PUSHBUTTON | WS_TABSTOP, 0, 328, 484, 94, 30, 205);
    dark_popup(g_fp.wnd, nullptr);  // (13.144)
    fp_fill();
    EnableWindow(g.hwnd, FALSE);
    ShowWindow(g_fp.wnd, SW_SHOW);
    SetFocus(g_fp.search);
    MSG m;
    while (g_fp.done == 0 && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) { g_fp.done = -1; break; }
        if (m.message == WM_KEYDOWN && (m.wParam == VK_DOWN || m.wParam == VK_UP) && m.hwnd == g_fp.search) {  // arrows in the search box move the list
            SendMessageW(g_fp.list, WM_KEYDOWN, m.wParam, m.lParam);
            continue;
        }
        if (!IsDialogMessageW(g_fp.wnd, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    EnableWindow(g.hwnd, TRUE);
    DestroyWindow(g_fp.wnd);
    g_fp.wnd = nullptr;
    SetForegroundWindow(g.hwnd);
    const bool lobby_invite = g_lobby_invite;  // (13.24)
    g_lobby_invite = false;
    if (g_fp.done <= 0 || g_fp.pick >= g_fp.all.size()) return;
    const SteamFriendInfo f = g_fp.all[g_fp.pick];
    if (!lobby_invite) SetWindowTextW(g.steam_id, widen(std::to_string(f.id)).c_str());
    log_line("Steam: friend " + f.name + " (" + std::to_string(f.id) + ") picked.");
    if (g_fp.done == 2 || lobby_invite) invite_friend_through_steam(f);
    else if (!g.ui_running && steam_selected()) do_start(true);  // (13.155) "Use this friend"
}

// Sends Steam's game invite with this PC's invite line, then offers to press Start (so this launcher is waiting when they accept)
void invite_friend_through_steam(const SteamFriendInfo& f) {
    const uint64_t me = my_steam_id();
    if (me == 0) {
        log_line("Steam: could not send the invite: Steam does not seem to be running here.");
        return;
    }
    Invite inv;
    inv.steam_id = me;
    inv.protocol = static_cast<int>(kProtocolVersion);
    inv.name = my_name();
    const std::string line = make_invite(inv);
    std::string err;
    if (!steam_invite_once(steam_dll_dirs(), steam_app_id(), f.id, line, err)) {
        log_line("Steam: the invite to " + f.name + " was not sent: " + err + ". Try again, or press Start and let them use Join Game on you in their Steam friends list.");
        MessageBoxW(g.hwnd, (L"The Steam invite could not be sent:\n" + widen(err) + L"\n\nTry again, or press Start here and let " + widen(f.name) + L" use Join Game on you in their Steam friends list.").c_str(),
                    widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
        return;
    }
    log_line("Steam: invite sent to " + f.name + ". It is in their Steam chat; when they accept, their launcher fills in your ID (it must be open on the Resident Evil 7 page).");
    CheckDlgButton(g.hwnd, IDC_MODE_NET, BST_CHECKED);
    CheckRadioButton(g.hwnd, IDC_TR_HOST, IDC_TR_LOCAL, IDC_TR_STEAM);
    update_enabled();
    save_ini();
    if (!g.ui_running) {  // (13.155) the lobby opens at once, without RE7
        if (lobby4_on()) SetWindowTextW(g.steam_id, L"");  // (13.24) an empty box opens your lobby (a friend's ID would join theirs)
        do_start(true);
    }
}

struct SteamListen {
    std::mutex mu;
    std::unique_ptr<ISteamApi> api;
    bool busy = false, tried = false;
    std::string result;  // what the start-up thread found, for the log (read on the window's thread)
};
SteamListen g_listen;
bool g_join_prompt_open = false;

void start_steam_listening() {
    if (g.ui_running) return;  // a running link has Steam open and pumps it itself
    {
        std::lock_guard<std::mutex> lk(g_listen.mu);
        if (g_listen.api || g_listen.busy) return;
        g_listen.busy = true;
        g_listen.tried = true;
    }
    const auto dirs = steam_dll_dirs();
    const int app = steam_app_id();
    const HWND hw = g.hwnd;
    std::thread([dirs, app, hw] {
        auto api = make_steam_api_dynamic(dirs, app);
        std::string err;
        const bool ok = api->init(err);
        {
            std::lock_guard<std::mutex> lk(g_listen.mu);
            g_listen.busy = false;
            g_listen.result = ok ? ("Steam: started as " + api->self_name() + " (" + api->app_text() + "). A friend's \"Join Game\" can now reach this window.") : ("Steam: could not start it for Join Game: " + err);
            if (ok) g_listen.api = std::move(api);
        }
        PostMessageW(hw, kMsgListen, 0, 0);
    }).detach();
}

void show_listen_result() {
    std::string line;
    {
        std::lock_guard<std::mutex> lk(g_listen.mu);
        line = g_listen.result;
    }
    if (!line.empty()) log_line(line);
}

// A friend asked to join (Steam's "Join Game", or an accepted invite). `connect` is the invite line the host's exe set in its rich presence.
void on_steam_join(uint64_t friend_id, const std::string& connect) {
    Invite inv;
    std::string why;
    if (!parse_invite(connect, inv, &why) || !inv.has_steam()) {
        log_line("Steam: " + std::to_string(friend_id) + " asked you to join them, but their connect line is not an invite this exe understands (" + why + "): \"" + connect + "\"");
        return;
    }
    const std::string who = inv.name.empty() ? std::string("your friend") : inv.name;
    log_line("Steam: " + who + " (" + std::to_string(inv.steam_id) + ") asked you to join them through Steam.");
    CheckDlgButton(g.hwnd, IDC_MODE_NET, BST_CHECKED);  // (12.118) one switch
    CheckRadioButton(g.hwnd, IDC_TR_HOST, IDC_TR_LOCAL, IDC_TR_STEAM);
    SetWindowTextW(g.steam_id, widen(std::to_string(inv.steam_id)).c_str());
    update_enabled();
    save_ini();
    SetForegroundWindow(g.hwnd);
    g_join_prompt_open = true;  // the timer keeps running while a box is open: no second box for the same click
    const std::wstring msg = widen(who) + L" invited you to play Resident Evil 7 co-op through Steam.\n\nJoin their lobby now? RE7 starts when you press \"Start RE7\".";
    const int answer = MessageBoxW(g.hwnd, msg.c_str(), L"Molded Together Launcher", MB_YESNO | MB_ICONQUESTION);
    g_join_prompt_open = false;
    if (answer == IDYES) {
        log_line("Steam: joining " + who + ".");
        do_start(true);
    } else {
        log_line("Steam: not joining " + who + " for now (their Steam ID is in the Friend's ID box: press Start when you want to).");
    }
}

void poll_steam_join() {
    if (g.ui_running || g_join_prompt_open) return;
    uint64_t friend_id = 0;
    std::string connect;
    {
        std::lock_guard<std::mutex> lk(g_listen.mu);
        if (!g_listen.api) return;
        g_listen.api->run_callbacks();
        if (!g_listen.api->take_join_request(friend_id, connect)) return;
    }
    on_steam_join(friend_id, connect);
}

// Writes the choice for the script (re7mp_char.json) when a game folder is picked; tells the log what happened. quiet: no line when nothing changed.
void apply_character(bool quiet) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; the character is written when you press Start.");
        return;
    }
    const std::string key = selected_character();
    bool wrote = false;
    if (!character_open_here(key)) {
        log_line("Play as: " + key + " is locked, and your creator's pass is not read yet. It is tried again when you press Start.");
    } else if (!sync_character_choice(data_dir_for(game), key, &wrote, creator_here(), characters_open_here())) {
        log_line("Play as: could not write " + std::string("re7mp_char.json") + " into the game's data folder.");
    } else if (wrote || !quiet) {
        const int i = character_index(key);
        log_line(std::string("Play as: ") + (i >= 0 ? character_choices()[static_cast<size_t>(i)].label : key.c_str()) +
                 (wrote ? " (the script in the game picks it up within a couple of seconds)." : " (already set)."));
    }
}

// (13.199) Each local player's character into their own copy of the game, and the small list on the Character page that says whose it is.
void apply_local_characters(bool quiet) {
    if (g.local_game.empty() || !g.local_on) return;
    for (int p = 1; p <= g.local_n; ++p) {
        std::string key = local_character(p);
        if (!character_open_here(key)) key = "auto";
        bool wrote = false;
        if (!sync_local_character(g.local_game, p, key, creator_here(), characters_open_here(), &wrote)) continue;  // (its script reads it right now: again in 5 s)
        const int i = character_index(key);
        if (wrote && !quiet) log_line("Local co-op: player " + std::to_string(p) + " plays as: " + (i >= 0 ? character_choices()[static_cast<size_t>(i)].label : key.c_str()) + ".");
    }
}
void fill_char_list();
bool on_character_page();  // (gui_look.inl has the pages' numbers)
void show_char_who(int who) {
    if (!g.playas || who < 0 || who >= kLocalMax) return;
    if (who != g_char_who) {
        g_local_char[g_char_who] = listed_character();
        g_char_who = who;
        const int i = character_index(g_local_char[who]);
        SendMessageW(g.playas, CB_SETCURSEL, static_cast<WPARAM>(i < 0 ? 0 : i), 0);
        fill_char_list();
    }
    SendDlgItemMessageW(g.hwnd, IDC_CHAR_WHO, CB_SETCURSEL, static_cast<WPARAM>(who), 0);
}
void update_char_who() {  // as many lines as there are players; only in local co-op
    const bool local = local_selected() && network_mode_selected();
    const int n = local ? local_count() : 1;
    if (g_char_who >= n) show_char_who(0);
    HWND box = GetDlgItem(g.hwnd, IDC_CHAR_WHO);
    if (!box) return;
    if (local && static_cast<int>(SendMessageW(box, CB_GETCOUNT, 0, 0)) != n) {
        SendMessageW(box, CB_RESETCONTENT, 0, 0);
        for (int p = 1; p <= n; ++p) SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>((L"Player " + std::to_wstring(p)).c_str()));
        SendMessageW(box, CB_SETCURSEL, static_cast<WPARAM>(g_char_who), 0);
    }
    ShowWindow(box, local && on_character_page() ? SW_SHOW : SW_HIDE);
    static bool was = false;
    if (local != was && !g.playas_friend) SetWindowTextW(g.playas_note, local ? L"Each player has a character of their own. Choose the player on the right." : L"(the other player sees you as this)");
    was = local;
}

// 9.33: writes the "Sync story events" box for the script (re7mp_story.json) when a game folder is picked; tells the log what happened.
// quiet: no line when nothing changed. (The window code can't be built where this was written; the file it writes (story_sync.hpp) is tested.)
void apply_story_sync(bool quiet) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; the story sync box is written when you press Start.");
        return;
    }
    const bool on = IsDlgButtonChecked(g.hwnd, IDC_STORY) == BST_CHECKED;
    bool wrote = false;
    if (!sync_story_sync(data_dir_for(game), on, &wrote)) {
        log_line("Sync story events: could not write re7mp_story.json into the game's data folder.");
    } else if (wrote || !quiet) {
        log_line(std::string("Sync story events (experimental): ") + (on ? "ON" : "off") +
                 (wrote ? " (the script in the game picks it up within a couple of seconds)." : " (already set).") +
                 (on ? " Both players need it ticked: whoever starts a cutscene brings the other one there and plays it for them too." : ""));
    }
}

// 10.19: writes the "Sync enemies and the Molded" box for the script (re7mp_enemysync.json) when a game folder is picked; tells the log what happened.
// quiet: no line when nothing changed. (The window code can't be built where this was written; the file it writes (enemy_sync.hpp) is tested.)
void apply_enemy_sync(bool quiet) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; the enemy sync box is written when you press Start.");
        return;
    }
    const bool on = IsDlgButtonChecked(g.hwnd, IDC_ENEMY) == BST_CHECKED;
    bool wrote = false;
    if (!sync_enemy_sync(data_dir_for(game), on, &wrote)) {
        log_line("Sync enemies and the Molded: could not write re7mp_enemysync.json into the game's data folder.");
    } else if (wrote || !quiet) {
        log_line(std::string("Sync enemies and the Molded: ") + (on ? "ON" : "off") +
                 (wrote ? " (the script in the game picks it up within a couple of seconds)." : " (already set).") +
                 (on ? " Both players need it ticked: the host's enemies and Molded are shown in the joiner's game as copies the host runs." : ""));
    }
}

// 12.4: writes the "Health bars above enemies" box for the script (re7mp_healthbars.json) when a game folder is picked; tells the log what happened.
// quiet: no line when nothing changed. (12.176) The "Boss health bar" box next to it is the same thing with its own file (re7mp_bossbar.json).
void apply_bar_switch(bool quiet, int box, const char* label, const BarSwitch& which) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; this box is written when you press Start.");
        return;
    }
    const bool on = IsDlgButtonChecked(g.hwnd, box) == BST_CHECKED;
    bool wrote = false;
    if (!sync_health_bars(data_dir_for(game), on, &wrote, which)) {
        log_line(std::string(label) + ": could not write " + which.stem + ".json into the game's data folder.");
    } else if (wrote || !quiet) {
        log_line(std::string(label) + ": " + (on ? "ON" : "off") +
                 (wrote ? " (the script in the game picks it up within a couple of seconds)." : " (already set)."));
    }
}
void apply_health_bars(bool quiet) { apply_bar_switch(quiet, IDC_HEALTHBARS, "Health bars above enemies", kHealthBars); }
void apply_boss_bar(bool quiet) { apply_bar_switch(quiet, IDC_BOSSBAR, "Boss health bar", kBossBar); }
void apply_speedrun(bool quiet) { apply_bar_switch(quiet, IDC_SPEEDRUN, "Speedrun mode (the host's tick counts)", kSpeedrun); }  // (13.9994)

// ---------------------------------------------------------------- (12.31) the window: layout registry, pages, theme, death rows
// The window can be resized and made full screen. Every control is made at a place in the laid-out size (ui_layout::kClientW wide) and remembered in
// g_items; relayout() then moves or stretches the ones that were given an anchor by the size the window has now (ui_layout::extra_for): A_X moves a
// control right by the extra width, A_W makes it that much wider, A_H makes it that much taller (only the log). Nothing else moves.
enum : unsigned { A_NONE = 0, A_X = 1, A_W = 2, A_H = 4, A_Y = 8 };  // (13.108) A_Y: moves down with the bottom edge
struct Item {
    HWND hw;
    int x, y, w, hh;  // logical pixels, as made (g_yoff included)
    unsigned anchor;
    int page;         // 0 always shown, 1 Resident Evil 7 tab, 2 Resident Evil 8 tab
};
std::vector<Item> g_items;
constexpr int kFolderRow = 36;     // (13.15) the row that went to the settings page: the log starts this much higher and is this much taller
constexpr int kLogUp = kFolderRow + 34;  // (13.9994) and the Ethan's friend row, which took the place of the IP address row in its mode
int g_page_new = 1;  // the page the controls made next belong to
constexpr int kPageBalPresets = 5, kPageBalAdvanced = 6, kPageBalBosses = 7, kPageBalSupplies = 8, kPageBalDlcs = 9, kPageBalBoth = 56;  // (13.55) the balancing page's two tabs, and what is shown on both

void anchor_item(HWND h, unsigned a) {
    for (auto& it : g_items) {
        if (it.hw == h) {
            it.anchor = a;
            return;
        }
    }
}
void anchor_id(int id, unsigned a) { anchor_item(GetDlgItem(g.hwnd, id), a); }

void size_slots();
using ui_layout::kShellH;
using ui_layout::kShellW;
void relayout() {
    if (!g.controls_ready || g.hwnd == nullptr || IsIconic(g.hwnd)) return;
    RECT rc{};
    GetClientRect(g.hwnd, &rc);
    const int dx = std::max(0, MulDiv(rc.right, 96, g.dpi) - kShellW), dy = std::max(0, MulDiv(rc.bottom, 96, g.dpi) - kShellH);
    const int grow = ui_layout::taller_slots(dy, g.dpi);  // the players' tapes take a part of a tall window's room; what is under them moves down
    // (13.143) only what really goes somewhere else, and all of it painted once at the end: a step of pulling the window's edge took 0.22 s (every control moved and painted by itself)
    const auto place = [](HWND hw, int x, int y, int w, int h) {
        RECT r{};
        GetWindowRect(hw, &r);
        MapWindowPoints(nullptr, g.hwnd, reinterpret_cast<POINT*>(&r), 2);
        if (r.left == x && r.top == y && r.right - r.left == w && r.bottom - r.top == h) return;
        SetWindowPos(hw, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOREDRAW);
    };
    for (const auto& at : g_items) {
        Item it = at;
        const int id = GetDlgCtrlID(it.hw);
        if (it.page == 1 && id == IDC_ST_REMOTE) it.hh = std::min(it.hh + grow, 255 * 96 / g.dpi);  // (13.129: no taller than its row can be)
        else if (it.page == 1 && it.y > 340) it.y += grow;
        if (id >= IDC_CHIP && id < IDC_CHIP + 4) {  // the four short lines share the width
            const int n = id - IDC_CHIP, step = (kShellW - 208 + 8 + dx) / 4;
            place(it.hw, S(196 + n * step), S(it.y), S(step - 8), S(it.hh));
            continue;
        }
        if (id >= IDC_BADGE + kRe7Badges && id < IDC_BADGE + kTeamBadges) {  // (13.142) three in a row
            const int n = (id - IDC_BADGE - kRe7Badges) % 3, step = (kShellW - 208 + 8 + dx) / 3;
            place(it.hw, S(196 + n * step), S(it.y), S(step - 8), S(it.hh));
            continue;
        }
        if (id >= IDC_BADGE && id < IDC_BADGE + static_cast<int>(badges().size())) {  // (13.129) and so do the badges (13.149: the new ones too)
            const int i = id - IDC_BADGE, n = (i - (i >= kVersusBadges ? kVersusBadges : i >= kTeamBadges ? kTeamBadges : 0)) % 4, step = (kShellW - 208 + 8 + dx) / 4;
            place(it.hw, S(196 + n * step), S(it.y), S(step - 8), S(it.hh));
            continue;
        }
        place(it.hw, S(it.x + ((it.anchor & A_X) ? dx : 0)), S(it.y + ((it.anchor & A_Y) ? dy : 0)), S(it.w + ((it.anchor & A_W) ? dx : 0)), S(it.hh + ((it.anchor & A_H) ? dy : 0)));
    }
    size_slots();
    RedrawWindow(g.hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

// (13.9994; 13.108: a page of its own) THE LOG. The newest line stands beside the button on every page.
void show_page(int page, bool refresh);
void set_log_shown(bool on) { show_page(on ? 13 : g.page_before, true); }

COLORREF rgb_of(uint32_t c) { return RGB((c >> 16) & 255u, (c >> 8) & 255u, c & 255u); }

// uxtheme's SetWindowTheme and dwmapi's DwmSetWindowAttribute are looked up when needed (the program does not link to them); a missing one means "no
// native dark controls / title bar" and the colours below still apply.
using SetWindowThemeFn = HRESULT(WINAPI*)(HWND, LPCWSTR, LPCWSTR);
using DwmSetAttrFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
void set_theme_of(HWND h, const wchar_t* name, const wchar_t* ids) {
    static SetWindowThemeFn fn = [] {
        HMODULE m = LoadLibraryW(L"uxtheme.dll");
        return m ? reinterpret_cast<SetWindowThemeFn>(GetProcAddress(m, "SetWindowTheme")) : nullptr;
    }();
    if (fn) fn(h, name, ids);
}
void set_dark_title_bar(HWND h, bool dark) {
    static DwmSetAttrFn fn = [] {
        HMODULE m = LoadLibraryW(L"dwmapi.dll");
        return m ? reinterpret_cast<DwmSetAttrFn>(GetProcAddress(m, "DwmSetWindowAttribute")) : nullptr;
    }();
    if (!fn) return;
    const BOOL on = dark ? TRUE : FALSE;
    if (FAILED(fn(h, 20, &on, sizeof(on)))) fn(h, 19, &on, sizeof(on));  // 20 on Windows 10 2004 and later and 11, 19 before that
}

BOOL CALLBACK theme_child_proc(HWND child, LPARAM) {
    wchar_t cls[32] = {};
    GetClassNameW(child, cls, 31);
    const LONG_PTR style = GetWindowLongPtrW(child, GWL_STYLE);
    if (lstrcmpiW(cls, L"Button") == 0) {
        const LONG_PTR type = style & 0xF;  // BS_TYPEMASK
        if (type == BS_OWNERDRAW) return TRUE;  // drawn by draw_owner_button
        // Check boxes and radio buttons: the native dark look does not colour their text, so in dark mode they are drawn the classic way, which takes the
        // text colour from the parent (WM_CTLCOLORSTATIC / WM_CTLCOLORBTN below). Push buttons get the native dark look.
        const bool box = type == BS_AUTOCHECKBOX || type == BS_CHECKBOX || type == BS_AUTORADIOBUTTON || type == BS_RADIOBUTTON;
        if (box) set_theme_of(child, L"", L"");
        else set_theme_of(child, L"DarkMode_Explorer", nullptr);
    } else if (lstrcmpiW(cls, L"Edit") == 0) {
        set_theme_of(child, L"DarkMode_Explorer", nullptr);  // the log's scroll bar
    } else if (lstrcmpiW(cls, L"ListBox") == 0) {
        set_theme_of(child, L"DarkMode_Explorer", nullptr);  // (13.108)
    } else if (lstrcmpiW(cls, L"ComboBox") == 0) {
        set_theme_of(child, L"DarkMode_CFD", L"Combobox");
    }
    return TRUE;
}

// ---- (12.31) the shown tab's colour, and the look of the switches
ui_theme::Game page_game() { return ui_theme::game_of_page(g.page); }  // orange on the RE7 page, gold on RE8, red on BioRand

void update_accent_brush() {
    const ui_theme::Palette pal = pal_now();
    if (g.br_accent) DeleteObject(g.br_accent);
    g.br_accent = CreateSolidBrush(rgb_of(ui_theme::accent_of(pal, page_game())));
}

uint32_t mix_colour(uint32_t a, uint32_t b, int part_of_b_in_256) {  // 0xRRGGBB, for the dimmed look of a disabled box
    auto ch = [&](int shift) { return static_cast<uint32_t>((((a >> shift) & 255u) * static_cast<uint32_t>(256 - part_of_b_in_256) + ((b >> shift) & 255u) * static_cast<uint32_t>(part_of_b_in_256)) / 256u); };
    return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

// ---- (12.31, 16:55) SMOOTH SHAPES ("some things need sharpening, like the corners"): plain GDI draws curves with hard stair-steps. draw_smooth() lets `draw` paint the
// picture kK (4) times as big into a memory bitmap, every coordinate multiplied by the k it is given, starting at (0, 0) with `under` (the colour the picture sits on) all round, then
// averages every k x k block of pixels (smooth_shapes.hpp, tested) and copies the w x h result onto `target` at (x, y). Nothing but GDI: no library is loaded for it.
struct Pixels {  // (13.143) a part of a drawing as numbers (0x00RRGGBB), put back at the end
    HDC to, dc = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ old = nullptr;
    int x, y, w, h;
    uint32_t* px = nullptr;
    Pixels(HDC target, int left, int top, int wide, int high) : to(target), x(left), y(top), w(wide), h(high) {
        if (w <= 0 || h <= 0) return;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER), bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        dc = CreateCompatibleDC(to);
        bmp = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
        if (!bmp) return;
        old = SelectObject(dc, bmp);
        BitBlt(dc, 0, 0, w, h, to, x, y, SRCCOPY);
        GdiFlush();
        px = static_cast<uint32_t*>(bits);
    }
    ~Pixels() {
        if (px) BitBlt(to, x, y, w, h, dc, 0, 0, SRCCOPY);
        if (old) SelectObject(dc, old);
        if (bmp) DeleteObject(bmp);
        if (dc) DeleteDC(dc);
    }
    Pixels(const Pixels&) = delete;
    Pixels& operator=(const Pixels&) = delete;
};
template <class Draw>
void draw_smooth(HDC target, int x, int y, int w, int h, uint32_t under, Draw draw) {
    if (w <= 0 || h <= 0) return;
    if (under == kSeeThrough) {  // (13.143) drawn on black and on white: what differs is how much of the ground is seen
        Pixels at(target, x, y, w, h);
        if (!at.px) return;
        std::vector<uint32_t> was(at.px, at.px + static_cast<size_t>(w) * h), low;
        draw_smooth(at.dc, 0, 0, w, h, 0u, draw);
        GdiFlush();
        low.assign(at.px, at.px + was.size());
        draw_smooth(at.dc, 0, 0, w, h, 0xFFFFFFu, draw);
        GdiFlush();
        for (size_t i = 0; i < was.size(); ++i) {
            uint32_t out = 0;
            for (int s = 0; s < 24; s += 8) {
                const uint32_t a = (low[i] >> s) & 255u, b = (at.px[i] >> s) & 255u, seen = b > a ? b - a : 0;
                out |= std::min(255u, a + ((was[i] >> s) & 255u) * seen / 255u) << s;
            }
            at.px[i] = out;
        }
        return;
    }
    const int k = smooth::kK;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    bi.bmiHeader.biWidth = w * k;
    bi.bmiHeader.biHeight = -(h * k);  // top-down: the first row in memory is the top row
    void* bits = nullptr;
    HDC big = CreateCompatibleDC(target);
    HBITMAP bmp = big ? CreateDIBSection(big, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (big == nullptr || bmp == nullptr || bits == nullptr) {  // no memory bitmap to be had: draw it plainly (hard edges) rather than not at all
        if (bmp) DeleteObject(bmp);
        if (big) DeleteDC(big);
        POINT old{};
        SetViewportOrgEx(target, x, y, &old);
        draw(target, 1);
        SetViewportOrgEx(target, old.x, old.y, nullptr);
        return;
    }
    uint32_t* px = static_cast<uint32_t*>(bits);  // 0x00RRGGBB, the same numbers as our colours
    std::fill(px, px + static_cast<size_t>(w) * static_cast<size_t>(k) * static_cast<size_t>(h) * static_cast<size_t>(k), under);
    HGDIOBJ old_bmp = SelectObject(big, bmp);
    draw(big, k);
    GdiFlush();  // the drawing must be in the memory before it is read
    std::vector<uint32_t> shrunk(static_cast<size_t>(w) * static_cast<size_t>(h));  // (not "small": the Windows headers make that a macro for char)
    smooth::box_shrink(px, w, h, k, shrunk.data());
    BITMAPINFO bs = bi;
    bs.bmiHeader.biWidth = w;
    bs.bmiHeader.biHeight = -h;
    SetDIBitsToDevice(target, x, y, static_cast<DWORD>(w), static_cast<DWORD>(h), 0, 0, 0, static_cast<UINT>(h), shrunk.data(), &bs, DIB_RGB_COLORS);
    SelectObject(big, old_bmp);
    DeleteObject(bmp);
    DeleteDC(big);
}

// Filled shapes for the drawings above (no outline: a ring is two discs, a border is a bigger shape under a smaller one). Coordinates are the bounding box, in the picture's own units.
void fill_ellipse(HDC dc, int l, int t, int r, int b, uint32_t col) {
    HBRUSH br = CreateSolidBrush(rgb_of(col));
    HGDIOBJ old_brush = SelectObject(dc, br);
    HGDIOBJ old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, l, t, r, b);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
    DeleteObject(br);
}
void fill_round(HDC dc, int l, int t, int r, int b, int corner_diameter, uint32_t col) {  // corner_diameter = the height for a pill
    HBRUSH br = CreateSolidBrush(rgb_of(col));
    HGDIOBJ old_brush = SelectObject(dc, br);
    HGDIOBJ old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
    RoundRect(dc, l, t, r, b, corner_diameter, corner_diameter);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
    DeleteObject(br);
}
void stroke_line(HDC dc, int x0, int y0, int x1, int y1, int width, uint32_t col) {
    HPEN pen = CreatePen(PS_SOLID, std::max(1, width), rgb_of(col));
    HGDIOBJ old_pen = SelectObject(dc, pen);
    MoveToEx(dc, x0, y0, nullptr);
    LineTo(dc, x1, y1);
    SelectObject(dc, old_pen);
    DeleteObject(pen);
}

// A control the window paints as an ON / OFF SWITCH (16:33: "toggles ... should look more like this"): every tick box, and the Multiplayer / Ethan's friend pair, which are
// still radio buttons underneath (so only one of them can be on). Host, Join and Steam invites are NOT switches: they stay radio buttons.
bool is_switch_control(HWND hw) {
    const LONG_PTR type = GetWindowLongPtrW(hw, GWL_STYLE) & 0xF;
    if (type == BS_AUTOCHECKBOX || type == BS_CHECKBOX) return true;
    const int id = GetDlgCtrlID(hw);
    return id == IDC_MODE_LOOP || id == IDC_MODE_NET;
}

// A radio button or check box, drawn by hand (the real button still does the clicks, the radio groups and the keyboard; only WM_PAINT is ours). The native look has no
// accent colour and draws a disabled label embossed, which looked strange. The shapes are smooth (draw_smooth).
//   switch (both modes): a pill, green with the knob on the right when ON, red with the knob on the left when OFF, a white knob (ui_theme::Palette::switch_on / switch_off / knob).
//   radio (dark mode only; light keeps the native blue ring): a 2 px ring in the shown tab's colour with a dot when picked.
//   off (disabled): the same colours mixed 60 % into the window colour, the text muted, nothing embossed.
void draw_switch_mold(HDC dc, int x, int y, int w, int h, bool on, bool usable);
void draw_radio_mold(HDC dc, int x, int y, int size, bool on, bool usable);
void draw_box_control(HWND hw, HDC dc, const RECT& rc) {
    const ui_theme::Palette pal = pal_now();
    const bool sw = is_switch_control(hw);
    const bool on = IsWindowEnabled(hw) != FALSE;
    const bool checked = SendMessageW(hw, BM_GETCHECK, 0, 0) == BST_CHECKED;

    copy_backdrop(dc, hw, rc);

    const int left = rc.left + S(1);
    int shape_w = 0;  // how far the drawing reaches to the right (the label starts after it)
    if (sw) {
        const int sw_h = std::min(S(16), static_cast<int>(rc.bottom - rc.top));
        const int sw_w = S(30);
        const int top = rc.top + ((rc.bottom - rc.top) - sw_h) / 2;
        draw_switch_mold(dc, left, top, sw_w, sw_h, checked, on);  // (13.143)
        shape_w = sw_w;
    } else {  // a radio button, dark mode
        const int size = S(14);
        const int top = rc.top + ((rc.bottom - rc.top) - size) / 2;
        draw_radio_mold(dc, left, top, size, checked, on);  // (13.143)
        shape_w = size;
    }

    wchar_t text[512] = {};
    GetWindowTextW(hw, text, 511);
    RECT tr = rc;
    tr.left = left + shape_w + S(sw ? 8 : 7);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, rgb_of(on ? pal.text : pal.muted));
    HGDIOBJ old_font = SelectObject(dc, g.font);
    DrawTextW(dc, text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);  // never cut off silently: a long label ends in "..."
    if (GetFocus() == hw && (SendMessageW(hw, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) == 0) {  // the keyboard focus, as the real button shows it
        RECT cr = tr;
        DrawTextW(dc, text, -1, &cr, DT_LEFT | DT_SINGLELINE | DT_CALCRECT);
        const int mid = (rc.top + rc.bottom) / 2, hh = (cr.bottom - cr.top) / 2 + S(2);
        RECT fr{tr.left - S(2), mid - hh, std::min(static_cast<int>(rc.right), static_cast<int>(tr.left + (cr.right - cr.left) + S(2))), mid + hh};
        DrawFocusRect(dc, &fr);
    }
    SelectObject(dc, old_font);
}

// Paints the box into the window now (double-buffered).
void paint_box_now(HWND hw, HDC target, const RECT& rc) {
    HDC mem = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, rc.right - rc.left, rc.bottom - rc.top);
    HGDIOBJ old = SelectObject(mem, bmp);
    draw_box_control(hw, mem, rc);
    BitBlt(target, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
}

std::unordered_map<HWND, WNDPROC> g_box_procs;  // the real button procedure of every radio button and check box we subclassed

LRESULT CALLBACK box_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    const auto it = g_box_procs.find(hw);
    if (it == g_box_procs.end()) return DefWindowProcW(hw, msg, wp, lp);
    const WNDPROC orig = it->second;
    if (msg == WM_NCDESTROY) {
        SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(orig));
        g_box_procs.erase(hw);
        return CallWindowProcW(orig, hw, msg, wp, lp);
    }
    if (msg == WM_ERASEBKGND) return 1;                                                    // everything is painted in WM_PAINT
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hw, &ps);
        RECT rc{};
        GetClientRect(hw, &rc);
        paint_box_now(hw, dc, rc);
        EndPaint(hw, &ps);
        return 0;
    }
    const LRESULT r = CallWindowProcW(orig, hw, msg, wp, lp);
    // the real button also paints straight away for these (focus, a click, a tick set by the program, a new label): paint over it the same moment
    switch (msg) {
        case WM_SETFOCUS: case WM_KILLFOCUS: case WM_ENABLE: case WM_SETTEXT: case BM_SETCHECK: case BM_SETSTATE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
        case WM_KEYDOWN: case WM_KEYUP: case WM_CAPTURECHANGED: case BM_CLICK: {
            if (IsWindowVisible(hw)) {
                HDC dc = GetDC(hw);
                if (dc) {
                    RECT rc{};
                    GetClientRect(hw, &rc);
                    paint_box_now(hw, dc, rc);
                    ReleaseDC(hw, dc);
                }
            }
            break;
        }
        default: break;
    }
    return r;
}

void install_box_subclass(HWND hw) {
    if (hw == nullptr || g_box_procs.count(hw) != 0) return;
    const LONG_PTR prev = SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(box_proc));
    if (prev != 0) g_box_procs[hw] = reinterpret_cast<WNDPROC>(prev);
}

void make_look_fonts();
void make_mold_fonts();
void make_brushes() {
    const ui_theme::Palette pal = pal_now();
    for (HBRUSH b : {g.br_window, g.br_edit, g.br_border}) if (b) DeleteObject(b);
    g.br_window = CreateSolidBrush(rgb_of(pal.window));
    g.br_edit = CreateSolidBrush(rgb_of(pal.edit_bg));
    g.br_border = CreateSolidBrush(rgb_of(pal.border));
    update_accent_brush();
}
void apply_theme() {
    make_brushes();
    set_dark_title_bar(g.hwnd, true);
    make_look_fonts();
    make_mold_fonts();
    EnumChildWindows(g.hwnd, theme_child_proc, 0);
    RedrawWindow(g.hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

// The three owner-drawn buttons: the two tabs (the shown one in its game's colour: orange for RE7, gold for RE8) and Dark mode / Light mode.
std::vector<fs::path> re8_steam_roots();

std::wstring re8_dir_text();  // (13.142) for card_tick
void voice_place_page();  // (13.207) gui_voice.inl
void voice_tick();
void voice_end();
bool voice_row_clicked(size_t row);
enum class MicSign : char { None, Quiet, Talks, Muted, Absent };  // (13.208) on a place in the lobby
std::vector<MicSign> g_slot_mic;
#include "gui_look.inl"

// The tabs and the BioRand menu: a rounded box (the same corner as the system's own buttons, 4 px, drawn smooth) with a 1 px edge, then the label.
void draw_owner_button(const DRAWITEMSTRUCT* d) {
    const int own = static_cast<int>(d->CtlID);  // (13.108)
    if (is_nav(own)) return draw_nav(d);
    if (own == IDC_START) return draw_start(d);
    if (own == IDC_WIN_MIN || own == IDC_WIN_MAX || own == IDC_WIN_CLOSE) return draw_bar_button(d);
    if (draw_card_item(d)) return;  // (13.129)
    const bool card_tab = own == IDC_CARD_TAB1 || own == IDC_CARD_TAB2 || own == IDC_CARD_TAB3 || own == IDC_CARD_TAB4 || own == IDC_CARD_TAB5 || own == IDC_CARD_TAB6 || own == IDC_CARD_TAB7 || own == IDC_CARD_TAB8;
    const bool bal_tab = card_tab || d->CtlID == IDC_BAL_TAB_PRESETS || d->CtlID == IDC_BAL_TAB_ADV || d->CtlID == IDC_BAL_TAB_BOSS || d->CtlID == IDC_BAL_TAB_SUP || d->CtlID == IDC_BAL_TAB_DLC;  // (13.55)
    if (!bal_tab) return draw_plain_button(d);
    const int tab_page = card_tab ? (own == IDC_CARD_TAB2 ? kPageTape : own == IDC_CARD_TAB4 ? kPagePics : own == IDC_CARD_TAB5 ? kPageCard8 : own == IDC_CARD_TAB6 ? kPageTeam : own == IDC_CARD_TAB7 ? kPageVersus : own == IDC_CARD_TAB8 ? kPageSteam : own == IDC_CARD_TAB3 ? kPageExtras : kPageCard) : (d->CtlID == IDC_BAL_TAB_ADV ? kPageBalAdvanced : d->CtlID == IDC_BAL_TAB_BOSS ? kPageBalBosses : d->CtlID == IDC_BAL_TAB_SUP ? kPageBalSupplies : d->CtlID == IDC_BAL_TAB_DLC ? kPageBalDlcs : kPageBalPresets);
    wchar_t words[64] = {};
    GetWindowTextW(d->hwndItem, words, 63);
    draw_buffered(d, [&](HDC dc, int w, int h) { draw_button_mold(dc, d, w, h, words, g.page == tab_page); });  // (13.143, 13.144)
}

// ---- (13.66) the progress bar (progress_bar.hpp): an owner-drawn label. Its text is inside the bar; a view without a bar is a plain line, so one control can be either.
std::unordered_map<int, BarView> g_bars;
void set_bar(int id, const BarView& v) {
    BarView& old = g_bars[id];
    const bool same = old == v;
    old = v;
    if (same && !(v.bar && v.percent < 0)) return;  // (one that moves is drawn again at every tick of the window's timer)
    if (HWND h = GetDlgItem(g.hwnd, id)) {
        if (!same) SetWindowTextW(h, widen(v.text).c_str());  // for screen readers
        InvalidateRect(h, nullptr, FALSE);
    }
}
void draw_bar(const DRAWITEMSTRUCT* d) {
    const ui_theme::Palette pal = pal_now();
    const BarView& v = g_bars[static_cast<int>(d->CtlID)];
    const int w = d->rcItem.right - d->rcItem.left, h = d->rcItem.bottom - d->rcItem.top;
    if (w <= 0 || h <= 0) return;
    HDC mem = CreateCompatibleDC(d->hDC);  // drawn beside the screen first: no flicker
    HBITMAP bmp = CreateCompatibleBitmap(d->hDC, w, h);
    HGDIOBJ old_bmp = SelectObject(mem, bmp);
    RECT all{0, 0, w, h};
    const auto fill = [&](const RECT& r, uint32_t c) {
        HBRUSH b = CreateSolidBrush(rgb_of(c));
        FillRect(mem, &r, b);
        DeleteObject(b);
    };
    copy_backdrop(mem, d->hwndItem, all);
    HGDIOBJ old_font = SelectObject(mem, g.font);
    SetBkMode(mem, TRANSPARENT);
    const std::wstring text = widen(v.text);
    if (!v.bar) {
        SetTextColor(mem, rgb_of(pal.text));
        DrawTextW(mem, text.c_str(), -1, &all, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    } else {
        const ui_theme::Game game = ui_theme::game_of_page(g.page);
        fill(all, pal.border);
        RECT in{1, 1, w - 1, h - 1};
        fill(in, pal.panel);
        const BarFill f = bar_fill(v.percent, w - 2, GetTickCount64());
        const RECT full{1 + f.from, 1, 1 + f.to, h - 1};
        fill(full, ui_theme::accent_of(pal, game));
        RECT tr{S(6), 0, w - S(6), h};
        for (int side = 0; side < 3; ++side) {  // the text over the filled part in the ink for that colour, left and right of it in the normal one
            const int l = side == 0 ? 0 : side == 1 ? full.left : full.right, r = side == 0 ? full.left : side == 1 ? full.right : w;
            if (r <= l) continue;
            HRGN clip = CreateRectRgn(l, 0, r, h);
            SelectClipRgn(mem, clip);
            SetTextColor(mem, rgb_of(side == 1 ? (game == ui_theme::Game::BioRand ? pal.on_biorand : pal.on_accent) : pal.text));
            DrawTextW(mem, text.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            DeleteObject(clip);
        }
        SelectClipRgn(mem, nullptr);
    }
    SelectObject(mem, old_font);
    BitBlt(d->hDC, d->rcItem.left, d->rcItem.top, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old_bmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// The colours of every label, text box and the log (WM_CTLCOLOR... of the main window). 0 = not ours.
LRESULT backdrop_brush(HDC dc, HWND ctl);
LRESULT control_colors(UINT msg, HDC dc, HWND ctl) {
    const ui_theme::Palette pal = pal_now();
    wchar_t cls[16] = {};
    GetClassNameW(ctl, cls, 15);
    const bool edit_like = msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX || lstrcmpiW(cls, L"Edit") == 0;  // the log and a greyed-out box come as "static"
    if (edit_like) {
        const bool off = msg != WM_CTLCOLOREDIT && msg != WM_CTLCOLORLISTBOX && ctl != g.log && !IsWindowEnabled(ctl);
        SetTextColor(dc, rgb_of(off ? pal.muted : pal.edit_text));
        SetBkColor(dc, rgb_of(pal.edit_bg));
        if (ctl == g.st_remote) return backdrop_brush(dc, ctl);  // (13.143) the lobby's places lie on the picture
        return reinterpret_cast<LRESULT>(g.br_edit);
    }
    const int id = GetDlgCtrlID(ctl);
    if (id == IDC_HEADER_LINE) {  // an empty static: its whole rectangle is the brush, so the line is exactly this colour: the shown tab's (orange for RE7, gold for RE8, red for BioRand)
        SetBkColor(dc, rgb_of(ui_theme::accent_of(pal, page_game())));
        return reinterpret_cast<LRESULT>(g.br_accent != nullptr ? g.br_accent : g.br_border);
    }
    uint32_t fg = pal.text;
    if (id == IDC_CREDIT || id == IDC_LOG_LAST || id == IDC_CONN_NOTE || id == IDC_FRIEND_NOTE || id == IDC_SAVES_NOTE || id == IDC_STRIP_NOTE || id == IDC_DEATH_NOTE || id == IDC_BAL_TEXT || id == IDC_BAL_SUM || (id >= IDC_BAL_HINT && id < IDC_BAL_HINT + kBalanceCount)) fg = pal.muted;
    if (id == IDC_LBL_PEER && g.peer != nullptr && !IsWindowEnabled(g.peer)) fg = pal.muted;  // "Allow only:" / "Host's IP:" while the box is off
    SetTextColor(dc, rgb_of(fg));
    SetBkColor(dc, rgb_of(pal.window));
    if (const LRESULT b = backdrop_brush(dc, ctl)) { SetBkMode(dc, TRANSPARENT); return b; }  // (13.143) a label shows the picture behind it
    SetBkMode(dc, OPAQUE);
    return reinterpret_cast<LRESULT>(g.br_window);
}

// ---- (12.54) the developer probe: a read-only research script (tools/probes/re7mp_probe.lua, carried as resource 104) kept apart from re7mp.lua.
// (12.65, 6 Dec, the owner: "the developer probe button should auto update if you press it and there is one in there already since it needs to update with the versions, normal
// people don't need it, just add a check in the ini that remembers") Not installed: explain and install after a yes, and remember it (dev_probe=1 in the ini). Installed but older:
// updated at once, no question. Installed and up to date: offer to remove it (dev_probe=0). With dev_probe=1 the probe is also brought up to date each time this window opens.
bool probe_wanted() { return GetPrivateProfileIntW(L"re7mp", L"dev_probe", 0, ini_path().c_str()) == 1; }
void set_probe_wanted(bool on) { WritePrivateProfileStringW(L"re7mp", L"dev_probe", on ? L"1" : L"0", ini_path().c_str()); }

void probe_auto_update(const fs::path& game) {
    if (!probe_wanted() && !probe_installed(game)) return;  // (a probe installed before 12.65 counts as wanted)
    if (!probe_wanted()) set_probe_wanted(true);
    const std::string mine = load_resource(kProbeResourceId);
    if (mine.empty() || probe_up_to_date(game, mine)) return;
    std::vector<std::string> lines;
    if (install_probe(game, mine, lines)) log_line("The developer probe was brought up to date with this program's copy.");
    else for (const auto& l : lines) log_line(l);
}


// ---------------------------------------------------------------- (12.118) banner, bug reports, Discord

constexpr const wchar_t* kDiscordUrl = L"https://discord.gg/wFBxvrNeew";  // (12.118) the owner's Discord

// (13.49, 23 Dec, the owner: "careful with the info from bug reports because they will be posted on the discord") Who is taken out of a report (report_clean.hpp does it): this player (the name box, the
// Steam name, the Windows user name), everybody met since the launcher was opened, the accounts, the typed address. `friends`: also the names of the Steam friends list (Resident Evil 8's log can have them).
std::vector<std::string> g_met;  // names seen in the lobby, also of people who left (note_met_names)
// (13.103) They are kept on this PC (never in a report): the logs of an earlier run go into reports too now, and after a restart nobody knew whose names to take out of them.
fs::path met_file() { return exe_dir() / L"re7mp_names.txt"; }
void load_met_names() {
    std::ifstream f(met_file(), std::ios::binary);
    for (std::string l; std::getline(f, l) && g_met.size() < 100;) if (!l.empty()) g_met.push_back(l);
}
void save_met_names() {
    std::ofstream f(met_file(), std::ios::binary | std::ios::trunc);
    for (size_t i = g_met.size() > 100 ? g_met.size() - 100 : 0; i < g_met.size(); ++i) f << g_met[i] << "\n";
}
void note_met_names(const Status& st) {
    const size_t before = g_met.size();
    const auto add = [](const std::string& n) { if (!n.empty() && std::find(g_met.begin(), g_met.end(), n) == g_met.end()) g_met.push_back(n); };
    add(st.remote_name);
    for (const auto& r : st.lobby_rows) {
        const std::string n = r.substr(0, r.find('\t'));
        if (n.size() < 6 || n.compare(n.size() - 6, 6, " (you)") != 0) add(n);
    }
    if (g_met.size() != before) save_met_names();
}
std::vector<fs::path> re8_steam_roots();
ReportCleaner report_cleaner(bool friends) {
    ReportCleaner c;
    const Status st = g.engine.status();
    c.account(st.my_account);
    c.account(st.peer_account);
    c.me(narrow(get_text(g.name)));
    c.me(g.steam_name);
    c.me(g.name_steam_last);
    c.other(st.remote_name);
    for (const auto& n : g_met) c.someone(n);
    for (const auto& root : re8_steam_roots()) {
        const SteamLocalPeople p = read_steam_local_people(root);
        c.me(p.me.name);
        for (const auto& a : p.accounts) c.me(a.name);
        if (friends) for (const auto& f : p.friends) c.someone(f.name);
    }
    wchar_t user[256] = {};
    DWORD n = 256;
    if (GetUserNameW(user, &n)) c.me(narrow(user));
    std::string peer = narrow(get_text(g.peer));
    c.secret(peer);
    if (const size_t colon = peer.rfind(':'); colon != std::string::npos) c.secret(peer.substr(0, colon));
    return c;
}

// (13.9998) THE BLACK BOX ON DISK. The engine keeps the last 10 minutes in memory (recorder.hpp). A copy, cleaned like a report, goes to recordings\last.jsonl when the game has been silent for 10 s
// (a crash, but also a long load), when the engine stops, and when the launcher is closed: so the minutes before a crash are there after the launcher was opened again.
struct RecKeep {
    std::thread writer;
    ULONGLONG started = 0, quiet = 0;
    bool running = false, news = false, written = false;  // news: the game has said something since the last copy; written: this session has a copy
} g_rec;
fs::path recordings_dir() { return exe_dir() / L"recordings"; }
bool has_records(const std::string& t) { const size_t nl = t.find('\n'); return nl != std::string::npos && nl + 1 < t.size(); }  // more than its first line
void recording_wait() { if (g_rec.writer.joinable()) g_rec.writer.join(); }
void keep_recording_now() {
    g_rec.news = false;
    std::string text = g.engine.recording_text();
    if (!has_records(text)) return;
    recording_wait();
    const bool again = g_rec.written;
    g_rec.written = true;
    // the names are read from the window here; the cleaning and the writing are done beside it
    g_rec.writer = std::thread([c = report_cleaner(false), text = std::move(text), dir = recordings_dir(), again]() mutable {
        try {
            std::vector<std::pair<std::string, std::string>> f = {{"recording.jsonl", std::move(text)}};
            c.clean_files(f);
            keep_recording(dir, f[0].second, again);
        } catch (...) {  // (no memory, an odd path: no copy, and the launcher goes on)
        }
    });
}
void recording_tick(const Status& st) {
    const ULONGLONG now = GetTickCount64();
    if (st.running && !g_rec.running) {  // a new session
        g_rec.started = now;
        g_rec.quiet = 0;
        g_rec.news = g_rec.written = false;
    }
    if (!st.running && g_rec.running && (g_rec.news || !g_rec.written)) keep_recording_now();
    g_rec.running = st.running;
    if (!st.running) return;
    if (st.game_hooked) { g_rec.news = true; g_rec.quiet = 0; }
    else if (g_rec.news && !g_rec.quiet) g_rec.quiet = now;
    else if (g_rec.news && now - g_rec.quiet >= 8500) keep_recording_now();  // (game_hooked itself waits 1.5 s)
}
// (13.103, 28 Dec) THE LAUNCHER'S OWN WATCHDOG AND LOG ON DISK (watchdog.hpp), in the recordings folder. The log is cleaned like a report before it is written, about every 3 s.
Watchdog g_watch;
std::string memory_words() {
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof(m);
    if (!GlobalMemoryStatusEx(&m)) return "memory not known";
    const auto gb = [](DWORDLONG b) { char t[24]; std::snprintf(t, sizeof(t), "%.1f", static_cast<double>(b) / (1024.0 * 1024 * 1024)); return std::string(t); };
    const bool low = m.ullAvailPageFile < m.ullTotalPageFile / 20 || m.ullAvailPhys < m.ullTotalPhys / 50;
    return std::string(low ? "memory LOW: " : "memory: ") + gb(m.ullAvailPhys) + " of " + gb(m.ullTotalPhys) + " GB free, with the page file " + gb(m.ullAvailPageFile) + " of " + gb(m.ullTotalPageFile);
}
void keep_log() {
    if (g_log_new.empty()) return;
    static bool begun = false;
    std::error_code ec;
    const fs::path dir = recordings_dir(), now = dir / "launcher_log.txt";
    if (!begun) {  // the log of the run before this one stays as launcher_log.prev.txt
        begun = true;
        fs::create_directories(dir, ec);
        if (fs::exists(now, ec)) fs::rename(now, dir / "launcher_log.prev.txt", ec);
    }
    std::vector<std::pair<std::string, std::string>> f = {{"launcher_log.txt", std::move(g_log_new)}};
    g_log_new.clear();
    report_cleaner(false).clean_files(f);
    std::ofstream(now, std::ios::binary | std::ios::app) << f[0].second;
}
// RE7 keeps two logs of REFramework, this start's and the last one's, and each start throws the older one away: that one is kept here, so a report still has it after the third start.
void keep_framework_log(const fs::path& game) {
    std::vector<std::pair<std::string, std::string>> f = {{"re2_framework_log.older.txt", read_file_text(game / "re2_framework_log.prev.txt")}};
    if (f[0].second.empty()) return;
    std::error_code ec;
    fs::create_directories(recordings_dir(), ec);
    report_cleaner(false).clean_files(f);
    std::ofstream(recordings_dir() / f[0].first, std::ios::binary | std::ios::trunc) << framework_log_for_report(f[0].second, 64u << 20);  // (13.197) whole: shortened once, in the report (it was cut twice, and the second cut took the note about the first)
}
bool written_lately(const fs::path& p, int hours) {
    std::error_code ec;
    const auto when = fs::last_write_time(p, ec);
    return !ec && fs::file_time_type::clock::now() - when < std::chrono::hours(hours);
}
void add_kept_logs(std::vector<std::pair<std::string, std::string>>& out) {
    for (const char* n : {"watchdog.txt", "launcher_log.prev.txt"}) {
        std::string t = written_lately(recordings_dir() / n, 12) ? read_file_text(recordings_dir() / n) : std::string();
        if (t.size() > 300000) t.erase(0, t.size() - 300000);
        if (!t.empty()) out.push_back({n, std::move(t)});
    }
}
void add_crash(const fs::path& game, std::vector<std::pair<std::string, std::string>>& out) {
    const fs::path p = game / kCrashDumpName;
    std::error_code ec;
    const auto when = fs::last_write_time(p, ec);
    if (ec) return;
    const auto min = std::chrono::duration_cast<std::chrono::minutes>(fs::file_time_type::clock::now() - when).count();
    out.push_back({"crash.txt", "RE7's last crash on this PC, written " + std::to_string(min / 60) + " h " + std::to_string(min % 60) + " min before this report.\r\n" +
                                "(The dump itself stays on this PC: it is a piece of the game's memory and can hold names.)\r\n\r\n" + crash_summary(read_file_text(p))});
}
// What a report gets: this session's recording, or the copy on disk when the launcher was opened again. And the one before it, if it is less than an hour old (RE7 crashed or
// the link went, and both were started again before anybody pressed the button; 13.103: also when this session is longer than 10 minutes).
void add_recordings(std::vector<std::pair<std::string, std::string>>& out) {
    recording_wait();
    std::string now_text = g.engine.recording_text();
    const bool have = has_records(now_text);
    if (have) out.push_back({"recording.jsonl", std::move(now_text)});
    std::string before = kept_recording(recordings_dir(), have && g_rec.written);
    if (!before.empty()) out.push_back({have ? "recording.prev.jsonl" : "recording.jsonl", std::move(before)});
}

// (13.120) one game folder's files, cleaned
std::vector<std::pair<std::string, std::string>> game_report_files(const fs::path& game) {
    std::vector<std::pair<std::string, std::string>> out;
    const fs::path d = data_dir_for(game);
    for (const char* f : {"re7mp/debug.json", "re7mp/debug.prev.json", "re7mp/debug.older.json", "re7mp/probe.json", "re7mp/probe_tail.json", "re7mp/lastcall.json", "re7mp/trail.json", "re7mpbot.log", "re7mp_link.txt"}) {  // (13.138: the connection log)
        std::error_code ec;
        const fs::path fp = d / f;
        if (!fs::exists(fp, ec)) continue;
        std::string body = read_file_text(fp);
        if (!body.empty()) out.push_back({fs::path(f).filename().string(), std::move(body)});
    }
    // (13.15) REFramework's log of this session and of the one before it (after a crash the game was often started again already), next to re7.exe
    for (const char* f : {"re2_framework_log.txt", "re2_framework_log.prev.txt"}) {
        std::error_code ec;
        if (!fs::exists(game / f, ec)) continue;
        std::string body = read_file_text(game / f);
        if (!body.empty()) out.push_back({f, std::move(body)});
    }
    // (13.198) how REFramework is set to clean up the scripts' memory (one millisecond of every frame, or nearly nothing); only these lines of its settings
    std::istringstream cfg(read_file_text(game / "re2_fw_config.txt"));
    std::string gc;
    for (std::string line; std::getline(cfg, line);) if (line.find("GarbageCollection") != std::string::npos) gc += line + "\n";
    if (!out.empty()) out.push_back({"reframework_memory_settings.txt", gc.empty() ? "REFramework's own defaults\n" : gc});
    add_crash(game, out);  // (13.103)
    return out;
}
void clean_report_files(std::vector<std::pair<std::string, std::string>>& out) {
    report_cleaner(false).clean_files(out);
    for (auto& f : out) if (f.first.rfind("re2_framework_log", 0) == 0) f.second = framework_log_for_report(f.second);  // (shortened last: a cut through a Steam ID would leave half of it)
}

// (13.120) SPLITSCREEN: each player's copy has files of its own, and the normal game's are about another session. Player 1's go in like this PC's, player 2's like the other player's in an online
// report, 3 and 4 in folders of their own. Empty = this report is about the normal game.
std::vector<int> report_copies() {
    fs::path game;
    if (!game_dir_ok(game) || is_local_copy(game)) return {};
    return local_report_copies(game, g.local_on ? g.local_n : 0, !g.local_on && g.engine.status().running);
}

// The files a report carries, from this PC's game folder (each only if it is there), without personal data. The note and the launcher's log go in too.
std::vector<std::pair<std::string, std::string>> bug_report_files(const std::string& note_text) {
    std::vector<std::pair<std::string, std::string>> out;
    out.push_back({"note.txt", note_text});
    std::string logtext = narrow(get_text(g.log));
    out.push_back({"launcher_log.txt", logtext});
    add_kept_logs(out);  // (13.103)
    fs::path game;
    const std::vector<int> copies = report_copies();
    if (game_dir_ok(game)) {
        for (auto& f : game_report_files(copies.empty() ? game : local_copy_dir(game, copies[0]))) out.push_back(std::move(f));
        if (const fs::path older = recordings_dir() / "re2_framework_log.older.txt"; copies.empty() && written_lately(older, 12)) out.push_back({"re2_framework_log.older.txt", read_file_text(older)});
    }
    add_recordings(out);  // (13.9998)
    clean_report_files(out);
    {   // (13.103) RE7 was not started since that copy was made: the same log twice
        const auto find = [&](const char* n) { return std::find_if(out.begin(), out.end(), [&](const auto& f) { return f.first == n; }); };
        const auto older = find("re2_framework_log.older.txt"), prev = find("re2_framework_log.prev.txt");
        if (older != out.end() && prev != out.end() && older->second.substr(0, 2000) == prev->second.substr(0, 2000)) out.erase(older);
    }
    for (size_t i = 1; i < copies.size(); ++i) {  // (13.120) the other players on this PC
        const int p = copies[i];
        auto theirs = game_report_files(local_copy_dir(game, p));
        if (g.local_on) if (std::string t = local_engine(p).recording_text(); has_records(t)) theirs.push_back({"recording.jsonl", std::move(t)});
        clean_report_files(theirs);
        const std::string folder = p == 2 ? "other player/" : "player " + std::to_string(p) + "/";
        for (auto& f : theirs) out.push_back({folder + f.first, std::move(f.second)});
    }
    return out;
}

// (12.119) the report this launcher filed last: its own files are kept, and the other player's are added to its zip as they arrive
struct PendingBug { std::string id; fs::path zip; std::vector<std::pair<std::string, std::string>> files; std::string other; int got = 0;
    std::string word; uint32_t account = 0; int asked = 0; ULONGLONG when = 0;  // (13.103) to ask again when the same player is back
    bool waiting = false, opened = false, said_done = false, said_failed = false; };  // (13.66) the others' files are awaited; the folder was opened; each end is said once
PendingBug g_bug;
uint32_t g_last_peer = 0;  // (13.103) the Steam account of the player this launcher was connected to last
// (13.103) Report 20261228-024108 had nothing from the PC that fell silent: their launcher could not answer, and nobody asked again when they were back. Now the same player (by Steam account, nobody
// else) is asked again, up to three times within an hour: their launcher has kept its logs of that time (add_kept_logs).
void ask_bug_again(const Status& st) {
    if (st.running && st.peer_account) g_last_peer = st.peer_account;
    if (g_bug.id.empty() || g_bug.zip.empty() || g_bug.waiting || g_bug.said_done || !g_bug.account || g_bug.asked >= 3 || GetTickCount64() - g_bug.when > 60 * 60 * 1000) return;
    if (!st.running || !st.peer_active || st.peer_account != g_bug.account) return;
    ++g_bug.asked;
    auto& f = g_bug.files;  // (half of their files may be in: they all come again)
    f.erase(std::remove_if(f.begin(), f.end(), [](const auto& e) { return e.first.rfind("other player/", 0) == 0; }), f.end());
    g_bug.got = 0;
    g_bug.waiting = true;
    g.engine.send_bug_note(g_bug.word);
    log_line("Report a bug: the other player is back; asking their launcher again for the files of " + g_bug.zip.filename().u8string() + ".");
}

// Writes "bug reports\bug report <id> host.zip" (or joiner; no name, 13.49) next to the launcher and shows it in Explorer. Returns the zip's path ("" if it failed).
fs::path write_bug_zip(const std::string& id, const std::string& note_text, bool show = true, std::vector<std::pair<std::string, std::string>>* files_out = nullptr) {
    std::error_code ec;
    const fs::path dir = exe_dir() / L"bug reports";
    fs::create_directories(dir, ec);
    const Status st = g.engine.status();
    const fs::path zip = dir / widen("bug report " + id + (!st.running ? "" : st.i_am_host ? " host" : " joiner") + ".zip");
    auto files = bug_report_files(note_text);
    if (!write_zip(zip, files)) return {};
    if (files_out) *files_out = std::move(files);
    if (show) {
        const std::wstring arg = L"/select,\"" + zip.wstring() + L"\"";
        ShellExecuteW(g.hwnd, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL);
    }
    return zip;
}

// The note window: a box to type what went wrong, OK and Cancel. A small modal window of its own (no dialog resource).
VersionWord my_version_word();   // (13.136) below, with the updates
void look_for_update_for_report();
struct BugDlg { HWND edit = nullptr; HWND ver = nullptr; VersionWord said; bool ok = false; bool done = false; std::wstring text; };
LRESULT CALLBACK bug_dlg_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    auto* d = reinterpret_cast<BugDlg*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (msg) {
        case WM_COMMAND:
            if (d && (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL)) {
                d->ok = LOWORD(wp) == IDOK;
                d->text = get_text(d->edit);
                d->done = true;
                return 0;
            }
            break;
        case WM_TIMER:  // (13.136) the look for a newer version ends while the note is being typed
            if (d && d->ver) {
                const VersionWord w = my_version_word();
                if (w.text != d->said.text) {
                    d->said = w;
                    SetWindowTextW(d->ver, widen(w.text).c_str());
                    InvalidateRect(d->ver, nullptr, TRUE);
                }
            }
            return 0;
        case WM_CTLCOLORSTATIC:
            if (d && d->ver && reinterpret_cast<HWND>(lp) == d->ver && d->said.old) {
                SetTextColor(reinterpret_cast<HDC>(wp), RGB(192, 0, 0));
                SetBkColor(reinterpret_cast<HDC>(wp), GetSysColor(COLOR_BTNFACE));
                return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
            }
            break;
        case WM_CLOSE:
            if (d) d->done = true;
            return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

constexpr const wchar_t* kBugText = L"What went wrong? Where were you and what did you do? Your debug files and this note go into a zip; the other player's launcher sends "
                                    L"theirs, and they are added to the same zip. Names, Steam IDs and addresses are taken out. Send that one zip on the Discord.";
bool ask_bug_note(std::wstring& note, const wchar_t* title = L"Report a bug",
                  const wchar_t* text = kBugText,
                  int text_h = 54, bool version = false) {  // version: (13.136) a line about a newer launcher  // (13.98) a longer text: a higher window
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = bug_dlg_proc;
        wc.hInstance = g.inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"Re7mpBugNote";
        RegisterClassExW(&wc);
        registered = true;
    }
    BugDlg d;
    RECT pr{};
    GetWindowRect(g.hwnd, &pr);
    const int more = text_h - 54;
    const int low = version ? 44 : 0;
    const int W = S(480), H = S(300 + more + low);
    HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME, L"Re7mpBugNote", title, WS_POPUP | WS_CAPTION | WS_SYSMENU, pr.left + (pr.right - pr.left - W) / 2,
                             pr.top + S(120), W, H, g.hwnd, nullptr, g.inst, nullptr);
    if (!h) return false;
    SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&d));
    auto child = [&](const wchar_t* cls, const wchar_t* text, DWORD style, DWORD ex, int x, int y, int w, int hh, int id) {
        HWND c = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(hh), h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g.inst, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g.font), TRUE);
        return c;
    };
    child(L"STATIC", text, SS_NOPREFIX, 0, 12, 10, 450, text_h, -1);
    d.edit = child(L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 12, 68 + more, 450, 140, 100);
    if (version) {
        look_for_update_for_report();
        d.said = my_version_word();
        d.ver = child(L"STATIC", widen(d.said.text).c_str(), SS_NOPREFIX, 0, 12, 214 + more, 450, 40, 101);
        SetTimer(h, 1, 300, nullptr);
    }
    child(L"BUTTON", L"Make the report", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, 236, 220 + more + low, 130, 30, IDOK);
    child(L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP, 0, 372, 220 + more + low, 90, 30, IDCANCEL);
    EnableWindow(g.hwnd, FALSE);
    ShowWindow(h, SW_SHOW);
    SetFocus(d.edit);
    MSG m;
    while (!d.done && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) { d.done = true; break; }
        if (!IsDialogMessageW(h, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    EnableWindow(g.hwnd, TRUE);
    DestroyWindow(h);
    SetForegroundWindow(g.hwnd);
    if (!d.ok) return false;
    note = d.text;
    return true;
}

std::string bug_header(const std::string& id, const std::string& filed_by) {
    const Status st = g.engine.status();
    std::string h = "Bug report " + id + "\r\nLauncher v" + std::string(kReleaseVersion) + "\r\nNewest version? " + my_version_word().text + "\r\nFiled by: " + filed_by + "\r\nThis PC: " +
                    (st.running ? (st.i_am_host ? "host" : "joiner") : "not connected") + "\r\n";
    if (const auto copies = report_copies(); !copies.empty()) {  // (13.120)
        h += "SPLITSCREEN on one PC: the files at the top are player " + std::to_string(copies[0]) + "'s";
        for (size_t i = 1; i < copies.size(); ++i) h += copies[i] == 2 ? ", \"other player\" is player 2" : ", \"player " + std::to_string(copies[i]) + "\" is player " + std::to_string(copies[i]);
        h += "\r\n";
    }
    if (!st.lobby_rows.empty()) h += "Players in the lobby: " + std::to_string(st.lobby_rows.size()) + "\r\n";
    return h + "\r\n";
}

void on_bug_button() {
    std::wstring note;
    if (!ask_bug_note(note, L"Report a bug", kBugText, 54, true)) return;
    const std::string id = bug_report_id();
    const std::string n8 = narrow(note);
    std::vector<std::pair<std::string, std::string>> mine;
    const size_t copies = report_copies().size();  // (13.120) splitscreen: every player's files are on this PC, there is no other launcher to ask
    const bool with_theirs = copies == 0 && g.engine.status().running && g.running_mode != Mode::Loopback;  // (Ethan's friend is nobody to ask)
    // (13.66) then the folder is opened when their files are in, not while the report is still half
    const fs::path zip = write_bug_zip(id, bug_header(id, "this player") + n8 + "\r\n", !with_theirs, &mine);
    g_bug = PendingBug{};
    g_bug.id = id;
    g_bug.zip = zip;
    g_bug.files = std::move(mine);
    g_bug.waiting = with_theirs;
    g_bug.word = bug_message(id, kBugZipWord + report_cleaner(false).clean(n8, false), kMaxPayloadBytes);
    g_bug.account = copies ? 0 : g_last_peer;
    g_bug.when = GetTickCount64();
    if (zip.empty()) {
        log_line("Report a bug: could not write the zip next to the launcher.");
        return;
    }
    log_line("Report a bug: made " + zip.filename().u8string() + " (in the \"bug reports\" folder next to the launcher)." + (with_theirs ? " WAIT before you send it on: the other player's files are still missing." : " Send it on the Discord."));
    // (13.8, 19 Dec, the owner: "bug report doesnt get made and takes both peoples reports even though they are both connected") this asked only while peer_active, which means the
    // other player's GAME is sending positions: with a game closed, loading or in the menu nobody was asked, and nothing was said. The launchers are linked without the games, and the
    // engine keeps the note until the other launcher answers.
    if (with_theirs) {
        g.engine.send_bug_note(g_bug.word);
        log_line("Report a bug: asking the other player's launcher for their debug files; they are added to this zip as they arrive. The bar shows how far it is; keep both launchers open.");
    } else if (copies) {
        log_line("Report a bug: splitscreen, so the files of " + (copies == 1 ? std::string("the one game that was played") : "all " + std::to_string(copies) + " games") + " are in it already.");
    } else {
        log_line("Report a bug: you are not connected to another player, so this zip has only your own files. If you play with them again within the hour, their launcher is asked for theirs; keep this launcher open. They can press Report a bug too.");
    }
}

// The other player filed a report: this launcher makes its own zip with the same number (called from refresh_status)
void take_bug_notes() {
    for (const auto& m : g.engine.drain_bug_notes()) {
        std::string id, note;
        if (!parse_bug_message(m, id, note)) continue;
        const bool zipped = take_zip_word(note);  // (13.197)
        const std::string who = g.engine.status().remote_name.empty() ? std::string("the other player") : g.engine.status().remote_name;
        // (12.119) our files go to their launcher (into their zip); a copy stays here too, in case the sending fails
        std::vector<std::pair<std::string, std::string>> files;
        const fs::path zip = write_bug_zip(id, bug_header(id, "the other player") + "Their note (shortened): " + note + "\r\n", false, &files);
        std::string packed = zipped ? make_zip(files) : std::string();
        if (packed.empty()) g.engine.send_bug_files(id, files);  // (a launcher from before 13.197)
        else {
            uint64_t whole = 0;
            for (const auto& f : files) whole += f.second.size();
            log_line("Report a bug: zipped for sending, " + std::to_string(whole / 1024) + " KB to " + std::to_string(packed.size() / 1024) + " KB.");
            g.engine.send_bug_files(id, {{kBugZipName, std::move(packed)}});
        }
        log_line("Report a bug: " + who + " filed a report; your debug files are being sent to them (" + std::to_string(files.size()) + " files)." +
                 (zip.empty() ? std::string() : " A copy is in the \"bug reports\" folder: " + zip.filename().u8string()));
    }
    // (12.119) the other player's files for the report filed here: added to its zip under "other player/". Cleaned here too: their launcher may be one from before 13.49, which sends everything as it is
    for (auto& f : g.engine.drain_bug_files()) {
        if (g_bug.id.empty() || f.id != g_bug.id || g_bug.zip.empty()) continue;
        std::vector<std::pair<std::string, std::string>> theirs;
        if (f.name == kBugZipName) {  // (13.197) all of them in one
            std::string err;
            if (!unpack_bug_zip(f.data, theirs, err)) { log_line("Report a bug: the other player's files could not be unpacked: " + err + "."); continue; }
        } else theirs.push_back({f.name, std::move(f.data)});
        for (auto& t : theirs) for (auto& c : t.first) if (c == '/' || c == '\\' || c == ':') c = '_';
        report_cleaner(false).clean_files(theirs);
        std::string names;
        for (auto& t : theirs) {
            names += (names.empty() ? "" : ", ") + t.first;
            g_bug.files.push_back({"other player/" + t.first, std::move(t.second)});
            ++g_bug.got;
        }
        if (write_zip(g_bug.zip, g_bug.files)) log_line("Report a bug: added the other player's " + names + " to " + g_bug.zip.filename().u8string() + ".");
        else log_line("Report a bug: could not add the other player's " + names + " to the zip.");
    }
}

// (13.66) How a report ended, once: the folder is opened when it is ready to be sent on. And what the row on the main page shows about it.
void show_in_folder(const fs::path& file) {
    const std::wstring arg = L"/select,\"" + file.wstring() + L"\"";
    ShellExecuteW(g.hwnd, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL);
}
struct { BugView::State in = BugView::None, out = BugView::None; ULONGLONG until = 0; BarView view; bool open = false; } g_bug_row;
void take_bug_progress(const Status& st) {
    const std::string who = st.remote_name.empty() ? std::string("the other player") : st.remote_name;
    // (the safety review) Stop or a kick in the middle left "WAIT before you send it on" standing for ever
    const BugView theirs = bug_view_now(st.bug_in, st.running, g_bug.waiting), ours = bug_view_now(st.bug_out, st.running, false);
    if (theirs.state != g_bug_row.in) {
        g_bug_row.in = theirs.state;
        g_bug_row.until = GetTickCount64() + 90000;  // (a finished one stays a while)
        const bool done = theirs.state == BugView::Done, over = done || theirs.state == BugView::Failed;
        bool& said = done ? g_bug.said_done : g_bug.said_failed;
        if (over) g_bug.waiting = false;
        if (over && !g_bug.zip.empty() && !said) {  // (each once a report, and one folder: the other launcher decides how often this changes)
            said = true;
            if (done) log_line("Report a bug: done, " + std::to_string(g_bug.got) + " files of " + who + " are in " + g_bug.zip.filename().u8string() + (theirs.missing ? " (" + std::to_string(theirs.missing) + " did not arrive)" : "") + ". Send it on the Discord now.");
            else log_line("Report a bug: the other player's files did not come: " + theirs.why + ". The report has only your own files" + (g_bug.got ? " and " + std::to_string(g_bug.got) + " of theirs" : "") + ". When they are back their launcher is asked again (keep this launcher open); they can press Report a bug too.");
            if (!g_bug.opened) show_in_folder(g_bug.zip);
            g_bug.opened = true;
        }
    }
    if (ours.state != g_bug_row.out) {
        g_bug_row.out = ours.state;
        g_bug_row.until = GetTickCount64() + 30000;
        if (ours.state == BugView::Done) log_line("Report a bug: your files were sent to " + who + ".");
        if (ours.state == BugView::Failed) log_line("Report a bug: your files did not reach " + who + ": " + ours.why + ".");
    }
    const auto moves = [](const BugView& v) { return v.state == BugView::Waiting || v.state == BugView::Moving; };
    const bool in = moves(theirs) || (theirs.state != BugView::None && !moves(ours));
    const BugView& v = in ? theirs : ours;
    g_bug_row.open = in && !moves(v) && !g_bug.zip.empty();
    g_bug_row.view = st.running && (moves(v) || GetTickCount64() < g_bug_row.until) ? bug_bar(v, !in, who) : BarView{};
}

void on_probe_button() {
    fs::path game;
    if (!game_dir_ok(game)) {
        log_line("Pick your RE7 folder first; the developer probe goes into its reframework\\autorun folder.");
        return;
    }
    std::vector<std::string> lines;
    const std::string mine = load_resource(kProbeResourceId);
    if (probe_installed(game) && !probe_up_to_date(game, mine)) {
        if (install_probe(game, mine, lines)) { set_probe_wanted(true); lines.push_back("The developer probe was updated to this program's copy."); }
    } else if (probe_installed(game)) {
        const int r = MessageBoxW(g.hwnd, L"The developer probe is installed and up to date.\n\nRemove it? (Its probe.json stays in the data folder.)",
                                  L"Developer probe", MB_YESNO | MB_ICONQUESTION);
        if (r == IDYES && remove_probe(game, lines)) set_probe_wanted(false);
    } else {
        const int r = MessageBoxW(g.hwnd,
            L"DEVELOPER TOOL. The probe is a separate, read-only script that watches what the game does (enemies, animations, the item box, story flags, events, models) and writes "
            L"reframework\\data\\re7mp\\probe.json for the developer.\n\n"
            L"It changes nothing in the game and is not needed to play. In the game it is in the REFramework menu (\"re7mp probe (read-only)\"). Once installed it is kept up to date "
            L"by this program.\n\nInstall it now?",
            L"Developer probe", MB_YESNO | MB_ICONINFORMATION);
        if (r == IDYES && install_probe(game, mine, lines)) set_probe_wanted(true);
    }
    for (const auto& l : lines) log_line(l);
}

// ---------------------------------------------------------------- (12.158) co-op saves in their own folder
//
// RE7 itself saves into win64_save_coop while Start is on (the script tells it as RE7 starts). This part asks which saves to begin with, shows the list, and says so plainly
// when a session would use the single-player saves. The folder work is in coop_folder.cpp.

const wchar_t* const kCoopTitle = L"Co-op saves";

struct SaveWindow {
    HWND wnd = nullptr, list = nullptr;
    int done = 0;  // 1 = the first button, 2 = the second, 3 = the third (13.182), -1 = closed
    int row = -1;  // (13.182) the line that was selected when it closed
} g_sw;

LRESULT CALLBACK sw_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CTLCOLORSTATIC:
            if (g.br_window) {
                const auto pal = pal_now();
                SetTextColor(reinterpret_cast<HDC>(wp), rgb_of(pal.text));
                SetBkColor(reinterpret_cast<HDC>(wp), rgb_of(pal.window));
                return reinterpret_cast<LRESULT>(g.br_window);
            }
            break;
        case WM_ERASEBKGND:
            if (g.br_window) {
                RECT rc{};
                GetClientRect(h, &rc);
                FillRect(reinterpret_cast<HDC>(wp), &rc, g.br_window);
                return 1;
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wp) == 301 || LOWORD(wp) == IDOK) { g_sw.done = 1; return 0; }
            if (LOWORD(wp) == 302) { g_sw.done = 2; return 0; }
            if (LOWORD(wp) == 303) { g_sw.done = 3; return 0; }
            if (LOWORD(wp) == IDCANCEL) { g_sw.done = -1; return 0; }
            break;
        case WM_CLOSE:
            g_sw.done = -1;
            return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

struct SaveLine { std::wstring name, with, when; bool ticked = false; std::wstring on; };  // (13.114) on: "Two players, Normal"

// A window with a list of saves. `ticks`: every line has a box, and the boxes come back in `lines`. Returns 1 (first button), 2 (second) or -1 (closed).
int save_window(const wchar_t* text, std::vector<SaveLine>& lines, bool ticks, const wchar_t* first, const wchar_t* second, const wchar_t* third = nullptr) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = sw_proc;
        wc.hInstance = g.inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"Re7mpSaveWindow";
        RegisterClassExW(&wc);
        registered = true;
    }
    g_sw = SaveWindow{};
    // (13.184) Looked at with a full list: of 15 saves and the autosave the last one was hidden, and the first-time text (6 lines) had room for 4. The text gets the height it needs, the list all 16 rows.
    int th = 74;
    if (HDC dc = GetDC(g.hwnd)) {
        RECT tr{0, 0, S(476), 0};
        const HGDIOBJ old = SelectObject(dc, g.font);
        DrawTextW(dc, text, -1, &tr, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old);
        ReleaseDC(g.hwnd, dc);
        while (S(th) < tr.bottom && th < 300) ++th;
    }
    const int list_y = 10 + th + 6, list_h = 346, button_y = list_y + list_h + 12;
    RECT pr{}, size{0, 0, S(500), S(button_y + 44)};
    GetWindowRect(g.hwnd, &pr);
    AdjustWindowRectEx(&size, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_DLGMODALFRAME);
    const int W = size.right - size.left, H = size.bottom - size.top;
    g_sw.wnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"Re7mpSaveWindow", kCoopTitle, WS_POPUP | WS_CAPTION | WS_SYSMENU, pr.left + (pr.right - pr.left - W) / 2, pr.top + S(60), W, H,
                               g.hwnd, nullptr, g.inst, nullptr);
    if (!g_sw.wnd) return -1;
    set_dark_title_bar(g_sw.wnd, true);
    auto child = [&](const wchar_t* cls, const wchar_t* t, DWORD style, DWORD ex, int x, int y, int w, int hh, int id) {
        HWND c = CreateWindowExW(ex, cls, t, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(hh), g_sw.wnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g.inst, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g.font), TRUE);
        return c;
    };
    child(L"STATIC", text, SS_NOPREFIX, 0, 12, 10, 476, th, -1);
    g_sw.list = child(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER | WS_TABSTOP, WS_EX_CLIENTEDGE, 12, list_y, 476, list_h, 300);
    ListView_SetExtendedListViewStyle(g_sw.list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | (ticks ? LVS_EX_CHECKBOXES : 0));
    if (g.br_window) {
        const auto pal = pal_now();
        ListView_SetBkColor(g_sw.list, rgb_of(pal.edit_bg));
        ListView_SetTextBkColor(g_sw.list, rgb_of(pal.edit_bg));
        ListView_SetTextColor(g_sw.list, rgb_of(pal.edit_text));
    }
    const wchar_t* const heads[] = {L"Save", L"Played with", L"Saved", L"Played on"};
    const int widths[] = {80, 110, 116, 146};  // (13.114; 13.184: room for the scroll bar)
    const int columns = std::any_of(lines.begin(), lines.end(), [](const SaveLine& l) { return l.on != L"not tracked"; }) ? 4 : 3;  // (a list of single-player saves has nothing to say there)
    for (int i = 0; i < columns; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.pszText = const_cast<wchar_t*>(heads[i]);
        col.cx = S(columns == 4 ? widths[i] : i == 0 ? 130 : i == 1 ? 166 : 150);
        col.iSubItem = i;
        SendMessageW(g_sw.list, LVM_INSERTCOLUMNW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&col));
    }
    for (size_t i = 0; i < lines.size(); ++i) {
        LVITEMW it{};
        it.mask = LVIF_TEXT;
        it.iItem = static_cast<int>(i);
        it.pszText = const_cast<wchar_t*>(lines[i].name.c_str());
        SendMessageW(g_sw.list, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&it));
        it.iSubItem = 1;
        it.pszText = const_cast<wchar_t*>(lines[i].with.c_str());
        SendMessageW(g_sw.list, LVM_SETITEMTEXTW, i, reinterpret_cast<LPARAM>(&it));
        it.iSubItem = 2;
        it.pszText = const_cast<wchar_t*>(lines[i].when.c_str());
        SendMessageW(g_sw.list, LVM_SETITEMTEXTW, i, reinterpret_cast<LPARAM>(&it));
        if (columns == 4) {
            it.iSubItem = 3;
            it.pszText = const_cast<wchar_t*>(lines[i].on.c_str());
            SendMessageW(g_sw.list, LVM_SETITEMTEXTW, i, reinterpret_cast<LPARAM>(&it));
        }
        if (ticks && lines[i].ticked) ListView_SetCheckState(g_sw.list, static_cast<int>(i), TRUE);
    }
    child(L"BUTTON", first, BS_PUSHBUTTON | WS_TABSTOP, 0, 12, button_y, 250, 30, 301);
    if (third) child(L"BUTTON", third, BS_PUSHBUTTON | WS_TABSTOP, 0, 268, button_y, 98, 30, 303);  // (13.182)
    child(L"BUTTON", second, BS_PUSHBUTTON | WS_TABSTOP, 0, 372, button_y, 116, 30, 302);
    dark_popup(g_sw.wnd, g_sw.list);  // (13.144)
    EnableWindow(g.hwnd, FALSE);
    ShowWindow(g_sw.wnd, SW_SHOW);
    SetFocus(g_sw.list);
    MSG m;
    while (g_sw.done == 0 && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) { g_sw.done = -1; break; }
        if (!IsDialogMessageW(g_sw.wnd, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (ticks) {
        for (size_t i = 0; i < lines.size(); ++i) lines[i].ticked = ListView_GetCheckState(g_sw.list, static_cast<int>(i)) != 0;
    }
    g_sw.row = static_cast<int>(SendMessageW(g_sw.list, LVM_GETNEXTITEM, static_cast<WPARAM>(-1), LVNI_SELECTED));
    EnableWindow(g.hwnd, TRUE);
    DestroyWindow(g_sw.wnd);
    g_sw.wnd = nullptr;
    SetForegroundWindow(g.hwnd);
    return g_sw.done == 0 ? -1 : g_sw.done;
}

std::wstring saved_at(const fs::path& file) {  // in the player's own date format
    WIN32_FILE_ATTRIBUTE_DATA a{};
    SYSTEMTIME utc{}, here{};
    if (!GetFileAttributesExW(file.wstring().c_str(), GetFileExInfoStandard, &a) || !FileTimeToSystemTime(&a.ftLastWriteTime, &utc) ||
        !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &here))
        return L"";
    wchar_t d[64] = L"", t[64] = L"";
    GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &here, nullptr, d, 64);
    GetTimeFormatW(LOCALE_USER_DEFAULT, TIME_NOSECONDS, &here, nullptr, t, 64);
    return std::wstring(d) + L"  " + t;
}

std::vector<SaveLine> save_lines(const fs::path& dir, const std::vector<SaveRow>& rows, const CoopManifest& notes) {
    std::vector<SaveLine> out;
    int number = 0;  // (12.160) as RE7 counts them: the place in the list, whatever the number in the file's name
    for (const auto& r : rows) {
        SaveLine l;
        l.name = r.slot == 0 ? std::wstring(L"Autosave") : L"Save " + std::to_wstring(++number);
        for (const auto& e : notes.entries()) if (e.slot == r.slot) l.with = widen(e.partner);
        l.when = saved_at(dir / fs::u8path(r.file));
        const CoopEntry* const kept = tracked(notes, r);
        l.on = widen(played_on(kept));
        if (l.on.empty()) l.on = L"not tracked";
        if (const std::string s = seed_of_save(kept); !s.empty()) l.on += L", " + widen(s);  // (13.138)
        out.push_back(std::move(l));
    }
    return out;
}

bool re7_running_for_steam() {  // what Steam itself thinks (it needs a moment after a program that ran as RE7 has closed)
    DWORD v = 0, n = sizeof(v);
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\Apps\\418370", L"Running", RRF_RT_REG_DWORD, nullptr, &v, &n) == ERROR_SUCCESS && v != 0;
}

// (12.159) Copied saves are handed to Steam, or RE7 does not see them (steam_dyn.hpp, steam_list_saves). Done by a second copy of this program, for at most 60 s. RE7 must be closed.
DWORD run_as_re7_for_steam(const fs::path& co, const std::string& remove = {}) {  // (13.182) remove: that save is deleted instead (steam_list_saves)
    wchar_t exe[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring cmd = L"\"" + std::wstring(exe) + (remove.empty() ? L"\" --list-saves \"" : L"\" --delete-save=" + widen(remove) + L" \"") + co.wstring() + L"\" " + std::to_wstring(account_of_save_dir(co.parent_path() / "win64_save"));
    for (const auto& d : steam_dll_dirs()) {
        std::wstring p = d.wstring();
        while (!p.empty() && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();  // a backslash before the quote would eat it
        if (!p.empty()) cmd += L" \"" + p + L"\"";
    }
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    DWORD code = kSavesNoSteam;
    const HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        if (WaitForSingleObject(pi.hProcess, 60000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
        else TerminateProcess(pi.hProcess, kSavesNoSteam);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        for (int i = 0; i < 100 && re7_running_for_steam(); ++i) Sleep(100);  // or Steam says RE7 is running already
    }
    SetCursor(old);
    return code;
}
bool list_saves_in_steam(const fs::path& co) {
    const auto missing = saves_steam_misses(co);
    if (missing.empty()) return true;
    const DWORD code = run_as_re7_for_steam(co);
    if (code == kSavesListed) {
        log_line("Steam now lists the " + std::to_string(missing.size()) + " file(s) copied into your co-op saves.");
        return true;
    }
    const wchar_t* why = code == kSavesOtherAccount ? L"Steam is signed in with a different account than the one this save folder belongs to. Press Detect."
                       : code == kSavesOtherFolder  ? L"The save folder in the launcher is not the one Steam uses. Press Detect."
                       : code == kSavesNoSteam      ? L"Steam did not answer. Is it running and signed in?"
                                                    : L"Steam did not accept the files.";
    log_line("Co-op saves: " + narrow(why) + " (code " + std::to_string(code) + ")");
    MessageBoxW(g.hwnd, (std::wstring(L"The copied saves will not show in RE7 yet.\n\n") + why + L"\n\nNothing is lost: it is tried again the next time you press Start.").c_str(), kCoopTitle, MB_ICONWARNING);
    return false;
}

// (13.181, 1 Jan, the owner: "only 15 saves can be put in the co op saves folder") save_window with ticks, and it comes back until no more are ticked than fit. The autosave (first line of `rows`, slot 0) does not count.
int save_window_limited(const std::wstring& text, std::vector<SaveLine>& lines, const std::vector<SaveRow>& rows, int room, const wchar_t* first, const wchar_t* second) {
    for (;;) {
        const int a = save_window(text.c_str(), lines, true, first, second);
        int n = 0;
        for (size_t i = 0; i < lines.size() && i < rows.size(); ++i) n += lines[i].ticked && rows[i].slot != 0;
        if (a != 1 || n <= room) return a;
        MessageBoxW(g.hwnd, (L"You ticked " + std::to_wstring(n) + L" saves, but only " + std::to_wstring(room) + L" more fit.\n\nRE7 shows at most " + std::to_wstring(kMaxSlot) +
                             L" saves in its Load screen (and the autosave). Untick " + std::to_wstring(n - room) + L" and try again.\n\nNothing was copied yet.").c_str(), kCoopTitle, MB_ICONINFORMATION);
    }
}
// Files somebody put into the folder by hand above the 15: said once while the launcher is open. They are not touched.
void tell_saves_past_limit(const fs::path& co) {
    static std::set<std::string> told;
    const auto over = saves_past_limit(co);
    std::wstring names;
    for (const auto& f : over) if (told.insert(co.u8string() + "/" + f).second) names += L"\n" + widen(f);
    if (names.empty()) return;
    log_line("Co-op saves: " + std::to_string(over.size()) + " file(s) in the folder are past the " + std::to_string(kMaxSlot) + " saves RE7 can show. They were left alone.");
    MessageBoxW(g.hwnd, (L"There are more saves in your co-op folder than RE7 can show (" + std::to_wstring(kMaxSlot) + L"). It will not see these:\n" + names +
                         L"\n\nThey were not changed or deleted. To use one, press \"Co-op saves...\", delete one you do not need and copy this one in.").c_str(), kCoopTitle, MB_ICONINFORMATION);
}

const wchar_t* const kFirstText = L"Co-op now has its own saves, so it can never write over your single-player ones.\n\nTick the saves you want to use in co-op (15 at most). They are copied: the originals stay " L"in single-player. Tick nothing to begin with an empty list. You can copy more later with \"Co-op saves...\".";
// The first time: which saves should co-op begin with? False: the player closed the window, or the copy failed (said in a box).
bool first_coop_saves(const fs::path& data_dir, const fs::path& save_dir) {
    const auto rows = save_rows(save_dir);
    std::vector<std::string> ticked;
    if (!rows.empty()) {
        CoopManifest old(data_dir / "re7mp_coop_saves.json");  // what earlier versions noted as played together
        old.load();
        auto lines = save_lines(save_dir, rows, old);
        for (size_t i = 0; i < rows.size(); ++i) lines[i].ticked = rows[i].slot != 0 && old.is_coop_slot(rows[i].slot);
        if (save_window_limited(kFirstText, lines, rows, room_for_saves(coop_dir_for(save_dir)), L"Continue", L"Cancel") != 1)
            return false;
        for (size_t i = 0; i < rows.size(); ++i) if (lines[i].ticked) ticked.push_back(rows[i].file);
    }
    const CopyOutcome r = prepare_coop_dir(save_dir, ticked);
    if (!r.ok) {
        log_line("Co-op saves: " + r.why + ". Your single-player saves were not changed.");
        MessageBoxW(g.hwnd, (L"The co-op saves could not be set up: " + widen(r.why) + L".\n\nYour single-player saves were not changed.").c_str(), kCoopTitle, MB_ICONWARNING);
        return false;
    }
    log_line("Co-op saves are ready: " + std::to_string(ticked.size()) + " save(s) copied. Your single-player saves were not changed.");
    return true;
}

// Is the RE7 that is open now using the co-op folder? The script writes that down as RE7 starts.
bool open_re7_uses_coop(const fs::path& data_dir) {
    std::ifstream f(data_dir / "re7mp_savefolder.json", std::ios::binary);
    const std::string t((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    mini::Value v;
    if (!mini::parse(t, v) || v.type != mini::Value::Type::Obj) return false;
    const mini::Value* c = v.get("coop");
    return c && c->type == mini::Value::Type::Bool && c->b;
}

bool script_knows_coop_folder(const fs::path& game) {
    std::ifstream f(game / "reframework" / "autorun" / "re7mp.lua", std::ios::binary);
    const std::string t((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return t.find("re7mp_savefolder.json") != std::string::npos;
}

// (13.155) Asked once for each such save (re7mp_strayed.txt in the data folder holds what was asked): see strayed_saves.
void bring_strayed_saves(const fs::path& data, const fs::path& sp, const fs::path& co) {
    CoopManifest older(data / "re7mp_coop_saves.json");
    older.load();
    const auto slots = strayed_saves(older, sp, co);
    if (slots.empty()) return;
    const fs::path asked = data / "re7mp_strayed.txt";
    std::set<std::string> known;
    {
        std::ifstream f(asked);
        for (std::string l; std::getline(f, l);) known.insert(l);
    }
    std::vector<SaveRow> rows;
    std::vector<std::string> keys;
    for (const auto& r : save_rows(sp)) {
        if (std::find(slots.begin(), slots.end(), r.slot) == slots.end()) continue;
        for (const auto& e : older.entries()) if (e.slot == r.slot) {
            const std::string k = std::to_string(e.size) + " " + std::to_string(e.crc);
            if (!known.count(k)) rows.push_back(r), keys.push_back(k);
            break;
        }
    }
    if (rows.empty()) return;
    auto pick = save_lines(sp, rows, older);
    for (auto& l : pick) l.ticked = true;
    const int a = save_window(L"These saves were made in co-op, but an older version put them into your single-player folder. RE7 does not show them in co-op.\n\nCopy them over? The originals stay where they are, and no co-op save is replaced.",
                              pick, true, L"Copy them", L"Leave them");
    if (a < 1) return;  // (closed: asked again the next time)
    std::wstring problems;
    if (a == 1) for (size_t i = 0; i < rows.size(); ++i) {
        if (!pick[i].ticked) continue;
        const CopyOutcome r = copy_to_coop(sp, rows[i].slot);
        if (r.ok) log_line("Copied single-player save " + std::to_string(rows[i].slot) + " into your co-op saves (slot " + std::to_string(r.placed) + "): it was made in co-op.");
        else problems += pick[i].name + L": " + widen(r.why) + L"\n", keys[i].clear();  // (13.181: no room now: asked again another time)
    }
    std::ofstream f(asked, std::ios::app);
    for (const auto& k : keys) if (!k.empty()) f << k << "\n";
    if (!problems.empty()) MessageBoxW(g.hwnd, (L"Not copied:\n\n" + problems).c_str(), kCoopTitle, MB_ICONWARNING);
}

// Start, with the box ticked: fills cfg.coop_dir. False = do not start. The player may always go on with the normal saves, but is told that that is what happens.
bool choose_coop_folder(const fs::path& game, Config& cfg) {
    auto normal_saves = [&](const std::wstring& why) {
        const std::wstring msg = why + L"\n\nStart anyway? This session then uses your single-player saves, and can write over them.";
        if (MessageBoxW(g.hwnd, msg.c_str(), kCoopTitle, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return false;
        log_line("This session uses your single-player saves.");
        return true;
    };
    const fs::path co = coop_dir_for(cfg.save_dir);
    if (co.empty()) return normal_saves(L"Co-op saves cannot be kept separate: the Steam save folder of RE7 is not set. If you have never started RE7 on this PC, start it once, close it, then press Detect.");
    if (!script_knows_coop_folder(game)) return normal_saves(L"Co-op saves cannot be kept separate: the mod in your RE7 folder is missing or older than this launcher. Press \"Install / update mod\" first.");
    while (find_running_re7() && !(coop_dir_ready(co) && open_re7_uses_coop(cfg.data_dir))) {
        const int a = MessageBoxW(g.hwnd, L"Resident Evil 7 is already open with your single-player saves.\n\nYes: I have closed RE7 now, use my co-op saves (recommended).\n"
                                          L"No: go on with RE7 as it is. This session then uses your single-player saves, and can write over them.",
                                  kCoopTitle, MB_YESNOCANCEL | MB_ICONWARNING);
        if (a == IDNO) {
            log_line("This session uses your single-player saves.");
            return true;
        }
        if (a != IDYES) return false;
    }
    if (!coop_dir_ready(co) && !first_coop_saves(cfg.data_dir, cfg.save_dir)) return false;
    if (!find_running_re7()) bring_strayed_saves(cfg.data_dir, cfg.save_dir, co);  // (13.155)
    tell_saves_past_limit(co);  // (13.181)
    if (!find_running_re7() && !list_saves_in_steam(co)) return false;  // (12.159)
    cfg.coop_dir = co;
    return true;
}

// (13.182, 1 Jan, the owner: "add a save delete option in the saves menu") One co-op save, after a question. A copy goes into re7mp_deleted_saves first; Steam deletes its own, or it would bring the save back.
bool ask_delete_save(const SaveLine& line) {
    std::wstring what = line.name + (line.with.empty() ? L"" : L", played with " + line.with) + (line.when.empty() ? L"" : L", " + line.when);
    return MessageBoxW(g.hwnd, (L"Delete this co-op save?\n\n" + what + L"\n\nRE7 will not show it any more. The launcher keeps a copy in the folder re7mp_deleted_saves. Your single-player saves are not touched, and the other player keeps theirs.").c_str(),
                    kCoopTitle, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}
void delete_coop_save(const fs::path& data, const fs::path& co, const SaveRow& row, const SaveLine& line) {
    if (!ask_delete_save(line)) return;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    wchar_t stamp[32];
    swprintf_s(stamp, L"%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    std::string why;
    const fs::path kept = keep_before_delete(co, row.slot, data / "re7mp_deleted_saves" / stamp, why);
    if (kept.empty()) {
        MessageBoxW(g.hwnd, (L"Not deleted: " + widen(why) + L".").c_str(), kCoopTitle, MB_ICONWARNING);
        return;
    }
    std::error_code ec;
    const auto missing = saves_steam_misses(co);
    const bool steam_has = std::find(missing.begin(), missing.end(), row.file) == missing.end();
    if (steam_has && run_as_re7_for_steam(co, row.file) != kSavesListed) {
        fs::remove(kept, ec), fs::remove(kept.parent_path(), ec);
        MessageBoxW(g.hwnd, L"Not deleted: Steam did not answer, or it is signed in with another account. Is it running?\n\nNothing was changed.", kCoopTitle, MB_ICONWARNING);
        return;
    }
    fs::remove(co / row.file, ec);
    if (fs::exists(co / row.file, ec)) {
        MessageBoxW(g.hwnd, L"The save could not be deleted: another program has it open.", kCoopTitle, MB_ICONWARNING);
        return;
    }
    log_line("Deleted the co-op save \"" + narrow(line.name) + "\". A copy is in re7mp_deleted_saves.");
}

std::wstring coop_list_text(int used) {
    return L"These are the saves RE7 shows in its Load screen when it is started with the Start button (" + std::to_wstring(used) + L" of " + std::to_wstring(kMaxSlot) +
           L" used). Started from Steam it shows your single-player saves. To delete one, click on it first.";
}
std::wstring pick_saves_text(int room) {
    return L"Tick the single-player saves to copy into co-op: " + std::to_wstring(room) + L" more fit. The originals stay where they are, and no co-op save is replaced.";
}
void say_click_first() { MessageBoxW(g.hwnd, L"Click on a save in the list first, then on Delete.", kCoopTitle, MB_ICONINFORMATION); }
void say_coop_full() {
    MessageBoxW(g.hwnd, (L"Your co-op saves are full: RE7 shows at most " + std::to_wstring(kMaxSlot) + L".\n\nDelete one of them first: click on it, then on Delete. Nothing was changed.").c_str(), kCoopTitle, MB_ICONINFORMATION);
}
// (13.184) The design preview: the same windows with made-up saves that live only in here. No file is read or written, and Steam is not asked.
void demo_coop_saves() {
    auto made_up = [](std::vector<SaveRow>& rows) {
        std::vector<SaveLine> v;
        for (int i = 1; i <= 18; ++i) {
            v.push_back({L"Save " + std::to_wstring(i), L"", L"2026-11-" + std::to_wstring(10 + i) + L" 19:12", false, L"not tracked"});
            rows.emplace_back();
            rows.back().slot = i;
        }
        return v;
    };
    {
        std::vector<SaveRow> rows;
        auto pick = made_up(rows);
        if (save_window_limited(kFirstText, pick, rows, kMaxSlot, L"Continue", L"Cancel") != 1) return;
    }
    std::vector<SaveLine> co = {{L"Autosave", L"Friend one", L"2026-12-28 14:05", false, L"Two players, Normal"}};
    for (int i = 1; i <= kMaxSlot; ++i)
        co.push_back({L"Save " + std::to_wstring(i), i % 3 ? L"Friend one" : L"Friend two", L"2026-12-" + std::to_wstring(10 + i) + L" 21:40", false, i % 4 ? L"Two players, Normal" : i % 8 ? L"Nightmare, Madhouse" : L"not tracked"});
    for (;;) {
        const int used = static_cast<int>(co.size()) - 1, a = save_window((L"PREVIEW, made-up saves. " + coop_list_text(used)).c_str(), co, false, L"Copy a single-player save here...", L"Close", L"Delete...");
        if (a != 1 && a != 3) return;
        if (a == 3) {
            const int i = g_sw.row;
            if (i < 0 || i >= static_cast<int>(co.size())) say_click_first();
            else if (ask_delete_save(co[static_cast<size_t>(i)]) && co.size() > 1) co.erase(co.begin() + i);
            for (size_t k = 1; k < co.size(); ++k) co[k].name = L"Save " + std::to_wstring(k);  // (the real list counts by place too)
            continue;
        }
        const int room = kMaxSlot - used;
        if (room <= 0) { say_coop_full(); continue; }
        std::vector<SaveRow> rows;
        auto pick = made_up(rows);
        save_window_limited(pick_saves_text(room), pick, rows, room, L"Copy", L"Cancel");
    }
}

void on_coop_saves() {
    fs::path game;
    if (!game_dir_ok(game)) {
        { log_line("Pick your RE7 folder first: it is on this page."); show_page(4); }
        return;
    }
    const fs::path sp(get_text(g.savedir)), co = coop_dir_for(sp), data = data_dir_for(game);
    if (co.empty()) {
        MessageBoxW(g.hwnd, L"The Steam save folder of RE7 is not set. Press Detect first.", kCoopTitle, MB_ICONINFORMATION);
        return;
    }
    if (!coop_dir_ready(co) && !first_coop_saves(data, sp)) return;
    for (;;) {
        CoopManifest notes(coop_notes_file(data, co));
        notes.load();
        {   // (12.160) saves copied from the single-player list keep the name they had there
            CoopManifest older(data / "re7mp_coop_saves.json");
            older.load();
            if (!g.ui_running && carry_partners(older, co, notes) > 0) notes.save("", true, {}, co.u8string());
        }
        const auto here = save_rows(co);
        auto lines = save_lines(co, here, notes);
        const int answer = save_window(lines.empty() ? L"There are no co-op saves yet.\n\nRE7 shows them in its Load screen when it is started with the Start button. Started from Steam it shows your single-player saves."
                                      : coop_list_text(manual_saves(co)).c_str(),
                        lines, false, L"Copy a single-player save here...", L"Close", lines.empty() ? nullptr : L"Delete...");
        if (answer != 1 && answer != 3) return;
        if (g.ui_running || find_running_re7()) {
            MessageBoxW(g.hwnd, L"Close RE7 and press Stop first: RE7 reads its list of saves only as it starts.", kCoopTitle, MB_ICONINFORMATION);
            continue;
        }
        if (answer == 3) {  // (13.182)
            const int i = g_sw.row;
            if (i < 0 || i >= static_cast<int>(here.size()) || i >= static_cast<int>(lines.size())) say_click_first();
            else delete_coop_save(data, co, here[static_cast<size_t>(i)], lines[static_cast<size_t>(i)]);
            continue;
        }
        const int room = room_for_saves(co);
        if (room == 0) {  // (13.181)
            say_coop_full();
            continue;
        }
        auto rows = save_rows(sp);
        rows.erase(std::remove_if(rows.begin(), rows.end(), [](const SaveRow& r) { return r.slot == 0; }), rows.end());  // the autosave has no free slot to go to
        auto pick = save_lines(sp, rows, CoopManifest(fs::path()));
        if (save_window_limited(pick_saves_text(room), pick, rows, room, L"Copy",
                                L"Cancel") != 1)
            continue;
        std::wstring problems;
        for (size_t i = 0; i < rows.size(); ++i) {
            if (!pick[i].ticked) continue;
            const CopyOutcome r = copy_to_coop(sp, rows[i].slot);
            if (r.ok) log_line("Copied single-player save " + narrow(pick[i].name.substr(5)) + " into your co-op saves.");
            else problems += pick[i].name + L": " + widen(r.why) + L"\n";
        }
        list_saves_in_steam(co);  // (12.159)
        if (!problems.empty()) MessageBoxW(g.hwnd, (L"Not copied:\n\n" + problems).c_str(), kCoopTitle, MB_ICONWARNING);
    }
}

// (12.157) Ethan's friend is a file of its own, installed only for those who want it. Returns true when it is there (and current) afterwards.
bool offer_friend(const fs::path& game) {
    const std::string mine = load_resource(kFriendResourceId);
    if (friend_up_to_date(game, mine)) return true;
    if (!friend_installed(game) &&
        MessageBoxW(g.hwnd, L"Ethan's friend (an AI helper for playing alone) is a separate add-on and is not installed.\n\nIt is inside this program: nothing is downloaded. Install it now?",
                    L"Ethan's friend", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return false;
    std::vector<std::string> lines;
    const bool ok = install_friend(game, mine, lines);
    for (const auto& l : lines) log_line(l);
    return ok;
}

void on_friend_addon() {
    fs::path game;
    if (!game_dir_ok(game)) {
        log_line("Pick your RE7 folder first; Ethan's friend goes into its reframework\\autorun\\re7mp folder.");
        return;
    }
    if (!friend_up_to_date(game, load_resource(kFriendResourceId))) {
        offer_friend(game);
        return;
    }
    if (MessageBoxW(g.hwnd, L"Ethan's friend is installed and up to date.\n\nRemove it? (What you gave it stays in the data folder.)", L"Ethan's friend", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    std::vector<std::string> lines;
    remove_friend(game, lines);
    for (const auto& l : lines) log_line(l);
}

// ---- the "When a player dies" rows
DeathOptions death_from_ui() {
    DeathOptions o;
    const LRESULT m = SendMessageW(g.death_mode, CB_GETCURSEL, 0, 0);
    o.death_mode = m >= 0 ? static_cast<int>(m) + kDeathModeFirst : 4;
    o.hold = 2;  // (12.53) always: full health, unharmable
    o.auto_revives = IsDlgButtonChecked(g.hwnd, IDC_DEATH_AUTO) == BST_CHECKED;
    return death_options_clean(o);
}

// The autosave box only means something in the modes where a dead player spectates; the grey line under the drop-down says what the picked mode does.
void update_death_ui() {
    if (g.death_mode == nullptr || g.death_note == nullptr) return;
    const int m = death_from_ui().death_mode;
    EnableWindow(GetDlgItem(g.hwnd, IDC_DEATH_AUTO), death_auto_matters(m) ? TRUE : FALSE);
    SetWindowTextW(g.death_note, widen(death_mode_note(m)).c_str());
}

// Writes the three choices for the script (re7mp_death.json) when a game folder is picked; tells the log what happened. quiet: no line when nothing changed.
// (The window code can't be built where this was written; the file it writes (death_options.hpp) is tested.)
void apply_death_options(bool quiet) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; the death options are written when you press Start.");
        return;
    }
    const DeathOptions o = death_from_ui();
    bool wrote = false;
    if (!sync_death_options(data_dir_for(game), o, &wrote)) {
        log_line("When a player dies: could not write re7mp_death.json into the game's data folder.");
    } else if (wrote || !quiet) {
        std::string what = death_mode_label(o.death_mode);
        if (death_auto_matters(o.death_mode)) what += o.auto_revives ? "; an autosave brings a dead player back too" : "; only a tape-recorder save brings a dead player back";
        log_line("When a player dies: " + what + (wrote ? " (the script in the game picks it up within a couple of seconds)." : " (already set)."));
    }
}

// ---- (13.23) the balancing page
BalanceOptions balance_from_ui() {  // (13.55) the numbers are in g.balance; the two boxes say the rest
    BalanceOptions o = g.balance;
    o.on = IsDlgButtonChecked(g.hwnd, IDC_BAL_SWITCH) == BST_CHECKED;
    o.team = IsDlgButtonChecked(g.hwnd, IDC_BAL_TEAM) == BST_CHECKED;
    o.both = IsDlgButtonChecked(g.hwnd, IDC_BAL_BOTH) == BST_CHECKED;  // (13.998)
    return balance_clean(o);
}
void show_balance() {  // (13.55) g.balance on both tabs; the choices mean something only while the switch is on
    const BalanceOptions o = g.balance = balance_from_ui();
    CheckDlgButton(g.hwnd, IDC_BAL_MAIN, o.on ? BST_CHECKED : BST_UNCHECKED);  // (13.9994)
    const bool custom = balance_is_custom(o);
    const BalancePreset& preset = kBalancePresets[o.preset];
    const int mine = custom ? balance_saved_find(o.v) : -1;  // (13.65) the list: the built-in ones, your own, "Custom"
    HWND list = GetDlgItem(g.hwnd, IDC_BAL_PRESET);
    SendMessageW(list, CB_RESETCONTENT, 0, 0);
    for (const auto& pr : kBalancePresets) SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(pr.name).c_str()));
    for (const auto& s : balance_saved()) SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(s.name).c_str()));
    SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Custom"));
    const int own = static_cast<int>(kBalancePresets.size()) + (mine >= 0 ? mine : static_cast<int>(balance_saved().size()));
    SendMessageW(list, CB_SETCURSEL, static_cast<WPARAM>(custom ? own : o.preset), 0);
    SetDlgItemTextW(g.hwnd, IDC_BAL_NOTE, widen(mine >= 0 ? balance_saved_note() : custom ? balance_custom_note() : preset.note).c_str());
    for (const int id : {IDC_BAL_NAME, IDC_BAL_SAVE}) EnableWindow(GetDlgItem(g.hwnd, id), o.on);
    EnableWindow(GetDlgItem(g.hwnd, IDC_BAL_DEL), o.on && mine >= 0);
    SetDlgItemTextW(g.hwnd, IDC_BAL_SUM, widen(balance_summary(o.v)).c_str());
    for (int i = 0; i < kBalanceCount; ++i) {
        const BalanceField& f = kBalanceFields[i];
        SetDlgItemInt(g.hwnd, IDC_BAL_EDIT + i, static_cast<UINT>(o.v[i]), FALSE);
        SetDlgItemTextW(g.hwnd, IDC_BAL_HINT + i, widen(balance_hint(preset.v[i], f.lo, f.hi, f.unit)).c_str());
        EnableWindow(GetDlgItem(g.hwnd, IDC_BAL_EDIT + i), o.on);
    }
    for (const int id : {IDC_BAL_PRESET, IDC_BAL_TEAM, IDC_BAL_BOTH}) EnableWindow(GetDlgItem(g.hwnd, id), o.on);
    for (const int id : {IDC_BAL_RESET, IDC_BAL_RESET2, IDC_BAL_RESET3, IDC_BAL_RESET4}) EnableWindow(GetDlgItem(g.hwnd, id), o.on && custom);
}
void apply_balance(bool quiet) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; the balancing choices are written when you press Start.");
        return;
    }
    BalanceOptions o = balance_from_ui();
    // (13.115) a run is being played and this makes it easier: asked first, and everything goes back on "No". Only when somebody changes it here, never for a write at Start or after an update
    static std::optional<BalanceOptions> last;
    if (!quiet && last && !(*last == o) && g.ui_running && (g_demo || g.engine.status().i_am_host)) {
        const std::string q = balance_lower_question(read_run_now(data_dir_for(game), static_cast<int64_t>(std::time(nullptr))), o);
        if (!q.empty() && MessageBoxW(g.hwnd, widen(q).c_str(), L"Balancing", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
            g.balance = o = *last;
            CheckDlgButton(g.hwnd, IDC_BAL_SWITCH, o.on ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(g.hwnd, IDC_BAL_TEAM, o.team ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(g.hwnd, IDC_BAL_BOTH, o.both ? BST_CHECKED : BST_UNCHECKED);
            show_balance();
            log_line("Balancing: left as it was, the run goes on.");
            return;
        }
    }
    last = o;
    bool wrote = false;
    if (!sync_balance(data_dir_for(game), o, &wrote)) {
        log_line("Balancing: could not write re7mp_balance.json into the game's data folder.");
    } else if (!quiet || (wrote && o.on)) {
        log_line(o.on ? "Balancing (EXPERIMENTAL): " + balance_name(o) + ". It counts when you host."
                      : std::string("Balancing: off, the game's own numbers."));
    }
}

// (10.24) The build of this exe: the BUILD label of the script it carries ("10.24"); "" when that cannot be read.
const std::string& exe_build() {
    static const std::string b = script_build(load_lua_resource());
    return b;
}

// (10.26) Which alpha of its release this exe is: the ALPHA label of the script it carries ("3" for "v0.11 alpha 3"); 0 for a normal release, and when the
// label cannot be read. exe_name() is what it is called: "v0.11" or "v0.11 alpha 3".
int exe_alpha() {
    static const int a = script_alpha(load_lua_resource());
    return a;
}
std::string exe_name() { return release_name(kReleaseVersion, exe_alpha()); }

// (10.24) Writes re7mp_channel.json (which channel this exe is on, and its own build) for the script when a game folder is picked, so the script's panel and
// the debug file say it: a report from a tester then says which build and which channel it came from. quiet: no line unless it failed.
// (The window code can't be built where this was written; the file it writes (alpha_channel.hpp) is tested.)
void apply_channel(bool quiet) {
    fs::path game;
    if (!game_dir_ok(game)) {
        if (!quiet) log_line("Pick your RE7 folder first; the channel is written when you press Start.");
        return;
    }
    bool wrote = false;
    if (!sync_channel(data_dir_for(game), g_alpha.on ? Channel::Alpha : Channel::Stable, exe_build(), &wrote)) {
        log_line("Channel: could not write re7mp_channel.json into the game's data folder.");
    } else if (wrote && !quiet) {
        log_line(std::string("Channel: ") + (g_alpha.on ? "alpha" : "stable") + ", build " + exe_build() +
                 " (the script in the game picks it up within a few seconds).");
    }
}

void do_stop();
std::string user_agent();
bool setting_refw_dll_only();
void note_install_done();
bool vr_box_ticked();  // (13.36) below, with the VR support box

// 9.45: everything this exe carries for the game folder (the script and the built-in clips and settings).
ModFiles embedded_mod_files() {
    ModFiles f;
    f.lua = load_lua_resource();
    f.defaults = load_resource(kDefaultsResourceId);
    f.models_zip = load_resource_bytes(kModelsResourceId);
    f.friend_lua = load_resource(kFriendResourceId);  // (12.157) refreshed only when it is already installed
    f.vr_lua = load_resource(kVrResourceId);  // (13.36) refreshed when it is there, put in while the VR support box is ticked
    f.vr_wanted = vr_box_ticked();
    f.probe = load_resource(kProbeResourceId);  // (12.54) refreshed by install_mod only when the developer probe is already installed  // (10.13) AfroJackX's models travel inside the exe: nothing to download
    return f;
}

// Where the author's model download may be: your Downloads folder, and next to this program.
std::vector<fs::path> model_search_dirs() {
    std::vector<fs::path> dirs;
    wchar_t buf[MAX_PATH * 2];
    const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])));
    if (n > 0 && n < sizeof(buf) / sizeof(buf[0])) dirs.push_back(fs::path(std::wstring(buf, n)) / L"Downloads");
    dirs.push_back(exe_dir());
    return dirs;
}

// Keeps the window painting while a download runs on this thread (a button clicked meanwhile is refused by g_installing).
void set_download_bar(const BarView& v);  // (13.66)
bool g_installing = false;
void pump_messages() {
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
        if (m.message == WM_QUIT) {
            PostQuitMessage(static_cast<int>(m.wParam));
            break;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

// The one install: REFramework at the tested version (asks first), the Lua script, the built-in clips and settings, and the full
// character models when the author's download is at hand. The logic is in installer.cpp (tested); this only asks, shows and logs.
// (13.15, 21 Dec, the owner: "while the game is updating the mod files or installing them it should say updating or installing depending on what it is doing") said on the button and in the
// "Game hook" row while it runs; what came of it stays in that row for a few seconds (refresh_status).
std::wstring g_install_said;
ULONGLONG g_install_said_until = 0;
void show_install_state(bool busy, bool updating, bool ok = true) {
    HWND b = GetDlgItem(g.hwnd, IDC_INSTALL);
    SetWindowTextW(b, busy ? (updating ? L"Updating..." : L"Installing...") : L"Install / update mod");
    EnableWindow(b, !busy && !g.ui_running);
    EnableWindow(g.start, !busy);
    g_install_said = busy ? (updating ? L"Updating the mod files in your RE7 folder..." : L"Installing the mod into your RE7 folder...")
                          : !ok ? L"The mod files could not be written: see the log below" : updating ? L"The mod files are updated" : L"The mod is installed";
    g_install_said_until = busy ? ~0ULL : GetTickCount64() + 6000;
    set_status(0, g.st_hook, g_install_said);
    for (HWND w : {b, g.start, g.st_hook}) UpdateWindow(w);
}
bool script_in_folder(const fs::path& game) {
    std::error_code ec;
    return fs::exists(game / "reframework" / "autorun" / "re7mp.lua", ec);
}
bool install_script(const fs::path& game, bool updating) {
    if (g_installing) return false;
    g_installing = true;
    show_install_state(true, updating);
    log_line(std::string(updating ? "Updating" : "Installing") + ": checking REFramework, then the Lua script and what it needs...");
    InstallOptions opt;
    opt.ask = [](const std::string& title, const std::string& question) {
        return MessageBoxW(g.hwnd, widen(question).c_str(), widen(title).c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES;
    };
    opt.refw_dll_only = setting_refw_dll_only();
    opt.refw_nightly = true;  // (12.53, 4 Dec: "packaging the latest nightly instead of stable") the newest REFramework nightly; the stable one only when GitHub cannot be asked
    opt.model_dirs = model_search_dirs();
    DownloadBar bar("Downloading REFramework");  // (13.66) in the Updates row of the main page
    opt.progress = [&bar](uint64_t got, uint64_t total) {  // 10.8: no status row any more: a line in the log at every 10 %, and the window keeps answering
        if (bar.step(got, total, std::chrono::steady_clock::now())) set_download_bar(bar.view());
        static int last_step = -1;
        const int step = total != 0 ? static_cast<int>(got * 10 / total) : static_cast<int>(got / (1024 * 1024));
        if (step != last_step) {
            last_step = step;
            log_line(total != 0 ? "Downloading REFramework... " + std::to_string(got * 100 / total) + "%"
                                : "Downloading REFramework... " + std::to_string(got / 1024) + " KB");
        }
        pump_messages();
    };
    auto http = make_winhttp_client(user_agent());
    const InstallReport rep = install_mod(*http, game, embedded_mod_files(), opt);
    set_download_bar(BarView{});  // (13.66: also after a failure, which the lines below say)
    for (const auto& l : rep.lines) log_line(l);
    note_install_done();
    g_installing = false;
    show_install_state(false, updating, rep.ok);
    return rep.ok;
}

// (13.14, 20 Dec, the owner: "make sure that after an update or install in the launcher the launcher will automatically install/update the scripts and check the framework to prevent
// issues like scripts being out of date while the launcher is new") THE MOD IN THE GAME FOLDER FOLLOWS THE LAUNCHER. Until now only a launcher that restarted itself after its own update
// did that: one downloaded and swapped in by hand, a restart that failed, or a folder picked later left the old script, and Start only looked whether A script was there.
//  - the first time a build of the launcher meets a game folder (re7mp.ini: scripts_for), and after its own update: the whole install (REFramework, script, defaults, models);
//  - every time it opens, a folder is picked, or Start is pressed: files that are not this program's are replaced the same way; Start also asks about a missing REFramework;
//  - a script with a HIGHER build number is never replaced without asking; a script the player took out comes back only at Start.
// Only in a folder that has re7.exe. False = do not start.
enum class KeepWhen { Opened, Updated, FolderPicked, Start };
bool keep_mod_current(const fs::path& game, KeepWhen when) {
    if (g_installing || g.ui_running) return true;
    const bool starting = when == KeepWhen::Start;
    if (!looks_like_re7(game)) {
        log_line("re7.exe is not in that folder, so the mod was not checked there. If it is the right folder, press \"Install / update mod\".");
        return true;
    }
    ModFiles mine;
    mine.lua = load_lua_resource();
    mine.defaults = load_resource(kDefaultsResourceId);
    mine.friend_lua = load_resource(kFriendResourceId);
    mine.vr_lua = load_resource(kVrResourceId);  // (13.36) the VR add-on follows the launcher too, and the box puts a missing one back
    mine.vr_wanted = vr_box_ticked();
    if (mine.lua.empty()) return true;
    const ModFilesCheck c = check_mod_files(game, mine);
    const bool no_refw = check_reframework(game).verdict == RefwVerdict::Missing;

    const std::wstring stamp = widen(c.here + "/" + std::to_string(script_alpha(mine.lua)) + "|") + game.wstring();
    wchar_t had[MAX_PATH * 2 + 64] = {};
    GetPrivateProfileStringW(L"re7mp", L"scripts_for", L"", had, static_cast<DWORD>(sizeof(had) / sizeof(had[0])), ini_path().c_str());
    const bool first = when == KeepWhen::Updated || stamp != had;
    const auto remember = [&] { WritePrivateProfileStringW(L"re7mp", L"scripts_for", stamp.c_str(), ini_path().c_str()); };

    if (c.state == ModFilesState::Newer) {
        const std::string what = "The mod script in your RE7 folder is build " + c.there + ", newer than this launcher's (build " + c.here + ")";
        if (!first || MessageBoxW(g.hwnd, widen(what + ".\n\nReplace it with this launcher's? The launcher and the script should be the same build. No keeps the newer script.").c_str(),
                                  L"Molded Together Launcher", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
            log_line(what + ": it was left alone. Update the launcher, or press \"Install / update mod\" to put in this launcher's.");
            if (no_refw) log_line("REFramework is not installed in this folder: the mod will not run until it is. Press \"Install / update mod\".");
            remember();
            return true;
        }
    } else if (!first && c.state != ModFilesState::Older && !(starting && (no_refw || c.state == ModFilesState::Missing))) {
        if (c.state == ModFilesState::Missing) log_line("The Lua script is not installed in this RE7 folder: Start puts it in, or press \"Install / update mod\".");
        else log_line("The mod in your RE7 folder is up to date (build " + c.here + ").");
        if (no_refw) log_line("REFramework is not installed in this folder: the mod will not run until it is. Press \"Install / update mod\".");
        return true;
    }

    if (c.state == ModFilesState::Older) log_line("The mod in your RE7 folder is not this launcher's (build " + (c.there.empty() ? std::string("unknown") : c.there) + ", this launcher has " + c.here + "): updating it.");
    if (c.state != ModFilesState::Current) {  // the script first: install_script may wait on its REFramework question, and a launcher closed there must not leave the old script
        std::vector<std::string> lines;
        install_script_files(game, mine, lines);
        for (const auto& l : lines) log_line(l);
    }
    const bool ok = install_script(game, c.state != ModFilesState::Missing);
    if (ok) remember();
    if (ok && c.state != ModFilesState::Current && find_running_re7()) {
        log_line("RE7 is running with the old script: restart the game.");
        MessageBoxW(g.hwnd, L"The mod was updated, but RE7 is already running with the old script.\n\nClose the game and start it again before you play.", L"Molded Together Launcher", MB_ICONINFORMATION);
    }
    if (!ok) {
        const std::wstring msg = L"The mod's script could not be put into your RE7 folder, so it may not match this launcher (the log says why). Close RE7 and try \"Install / update mod\".";
        if (starting) return MessageBoxW(g.hwnd, (msg + L"\n\nStart anyway?").c_str(), L"Molded Together Launcher", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
        MessageBoxW(g.hwnd, msg.c_str(), L"Molded Together Launcher", MB_ICONWARNING);
    }
    return true;
}

// (13.999994, 27 Dec) ANOTHER MOD IN THE RE7 FOLDER (other_mods.hpp says which and why). Looked at when the window opens, a folder is picked and at Start: written to the log (so it is in every bug
// report) and for the game script, which warns as RE7 starts. Only Start asks, and only about mods that break co-op. Nothing is removed. False = do not start.
bool other_mods_ok(const fs::path& game, bool starting) {
    const OtherMods m = find_other_mods(game);
    write_other_mods(data_dir_for(game), m, static_cast<int64_t>(std::time(nullptr)));
    if (!m.breaks.empty()) log_line("WARNING: another co-op mod (or a second copy of this one) is in your RE7 folder and will break co-op: " + other_mods_list(m.breaks, ", ") + ". Remove it, then start RE7 again.");
    if (!m.maybe.empty()) log_line("Other mods in your RE7 folder that may cause trouble in co-op: " + other_mods_list(m.maybe, ", ") + ". If something goes wrong, try without them first.");
    if (!starting || m.breaks.empty()) return true;
    const std::string q = "Another co-op mod, or a second copy of this one, is in your RE7 folder:\n\n" + other_mods_list(m.breaks, "\n") +
                          "\n\nTwo co-op mods at once get you stuck in scenes, freeze enemies and show extra bodies. Close RE7 and take these files out of the folder first (both players).\n\nStart anyway?";
    return MessageBoxW(g.hwnd, widen(q).c_str(), L"Another co-op mod is installed", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

// ---------------------------------------------------------------- start / stop

void update_enabled() {
    show_playas_for_mode(false);  // 10.5: the "Play as" drop-down is the friend's look in Ethan's friend mode
    const bool net = network_mode_selected();
    const Transport tr = selected_transport();
    const BOOL idle = g.ui_running ? FALSE : TRUE;
    EnableWindow(g.gamedir, idle);
    EnableWindow(GetDlgItem(g.hwnd, IDC_BROWSE), idle);
    EnableWindow(GetDlgItem(g.hwnd, IDC_DETECT), idle);
    EnableWindow(GetDlgItem(g.hwnd, IDC_MODE_LOOP), idle);
    EnableWindow(GetDlgItem(g.hwnd, IDC_MODE_NET), idle);
    EnableWindow(GetDlgItem(g.hwnd, IDC_TR_HOST), idle && net);
    EnableWindow(GetDlgItem(g.hwnd, IDC_TR_JOIN), idle && net);
    EnableWindow(GetDlgItem(g.hwnd, IDC_TR_STEAM), idle && net);
    EnableWindow(GetDlgItem(g.hwnd, IDC_TR_LOCAL), idle && net);  // (13.91)
    EnableWindow(GetDlgItem(g.hwnd, IDC_INSTALL), idle);
    EnableWindow(g.savedir, idle);
    EnableWindow(GetDlgItem(g.hwnd, IDC_SAVE_DETECT), idle);
    EnableWindow(g.peer, idle && net);
    // (12.31) the port is always 27015, so this row is only an IP address: the host may name the one address it accepts (empty = anyone), the joiner the host's.
    // The label is not disabled (a disabled label is drawn embossed, which looked blurred in dark mode): control_colors greys it while the box is off.
    // (13.9996) up to 3 joiners: the host's box stays optional and may name several addresses.
    const bool ip_host = tr == Transport::TcpHost;
    SetWindowTextW(g.lbl_peer, ip_host ? L"Allow only:" : L"Host's IP:");
    SendMessageW(g.peer, EM_SETCUEBANNER, FALSE,
                 reinterpret_cast<LPARAM>(ip_host ? L"empty: anyone can join (or IP addresses, with commas)" : L"for example 26.12.34.56"));
    InvalidateRect(g.lbl_peer, nullptr, TRUE);
    {   // (10.10) the same row holds the Steam controls when "Steam invites" is the connection
        const bool steam = steam_selected();
        const bool on_re7 = g.page == 1;  // (12.31) on the Resident Evil 8 tab none of this is shown
        const bool local = local_selected();  // (13.91)
        show_if(IDC_TR_LOCAL, g_alpha.on && on_re7);
        update_char_who();  // (13.199)
        const int seats = local && on_re7 && net ? local_count() : 0;  // (13.95)
        for (const int id : {IDC_LOC_P1_LBL, IDC_LOC_P1, IDC_LOC_P2_LBL, IDC_LOC_P2, IDC_LOC_COUNT, IDC_LOC_LAYOUT, IDC_LOC_FPS, IDC_LOC_LIGHT, IDC_LOC_SHARE}) show_if(id, seats > 0);
        for (const int id : {IDC_NAME_NOTE, IDC_NAME}) show_if(id, on_re7 && net && !steam && !local);  // (13.9994) over Steam it is your Steam name (my_name)
        // (13.108: the co-op saves have a page of their own)
        for (const int id : {IDC_LOC_P3_LBL, IDC_LOC_P3}) show_if(id, seats > 2);
        for (const int id : {IDC_LOC_P4_LBL, IDC_LOC_P4}) show_if(id, seats > 3);
        for (const int id : {IDC_LOC_P1, IDC_LOC_P2, IDC_LOC_P3, IDC_LOC_P4, IDC_LOC_LAYOUT, IDC_LOC_FPS, IDC_LOC_LIGHT, IDC_LOC_SHARE}) EnableWindow(GetDlgItem(g.hwnd, id), net);  // (also while the games run)
        EnableWindow(GetDlgItem(g.hwnd, IDC_LOC_COUNT), net && idle);
        const int tcp_show = (steam || local || !on_re7 || !net) ? SW_HIDE : SW_SHOW, steam_show = (steam && on_re7 && net) ? SW_SHOW : SW_HIDE;
        ShowWindow(g.lbl_peer, tcp_show);
        ShowWindow(g.peer, tcp_show);
        ShowWindow(g.steam_lbl, steam_show);
        ShowWindow(g.steam_id, steam_show);
        ShowWindow(g.steam_pick, steam_show);
        EnableWindow(g.steam_id, idle && net);
        EnableWindow(g.steam_pick, idle && net);
        if (g.lobby4) {  // (13.24) the 4-player lobby: offered on the alpha channel only; Invite while it is on over Steam (running or not)
            ShowWindow(g.lobby4, (g_alpha.on && on_re7 && steam) ? SW_SHOW : SW_HIDE);  // (13.9996: over an IP address it is always up to 4; 13.95: local co-op has a list for it)
            EnableWindow(g.lobby4, idle);
            ShowWindow(g.invite, (lobby4_on() && steam && on_re7) ? SW_SHOW : SW_HIDE);
        }
        if (steam) {
            const uint64_t me = my_steam_id();
            SetWindowTextW(g.conn_note, g_demo ? L"(your Steam ID is shown here)" : me ? (L"your Steam ID: " + widen(std::to_string(me))).c_str() : L"Steam is not running / not signed in");
        } else if (local) {
            show_local_pads(true);
        } else {
            std::wstring note = L"(e.g. a Radmin VPN address)";
            if (ip_host) {  // (13.9996) what the others have to type; looked up again every 5 s at most (Radmin VPN may be turned on later)
                static ULONGLONG at = 0;
                static std::wstring mine;
                if (at == 0 || GetTickCount64() - at > 5000) {
                    const auto ips = my_ipv4_addresses();
                    mine = !ips.empty() && ips.front().rfind("26.", 0) == 0 ? L"your Radmin IP: " + widen(ips.front()) : L"(up to 3 players can join)";
                    at = GetTickCount64();
                }
                note = mine;
            }
            SetWindowTextW(g.conn_note, note.c_str());
        }
    }
    // Ethan's friend can be moved to you while it runs.
    EnableWindow(GetDlgItem(g.hwnd, IDC_BOT_TELE), !net && g.ui_running);
    {   // (12.118) the mode is one switch: its text says which mode; the Ethan's friend row is only there in that mode
        const wchar_t* mt = net ? L"Multiplayer" : L"Ethan's friend (play alone)";
        wchar_t cur[64] = {};
        GetWindowTextW(GetDlgItem(g.hwnd, IDC_MODE_NET), cur, 63);
        if (lstrcmpW(cur, mt) != 0) SetWindowTextW(GetDlgItem(g.hwnd, IDC_MODE_NET), mt);
        const int fr = (g.page == 1 && !net) ? SW_SHOW : SW_HIDE;
        for (const int id : {IDC_FRIEND_LBL, IDC_BOT_TELE, IDC_FRIEND_NOTE, IDC_FRIEND_ADDON}) ShowWindow(GetDlgItem(g.hwnd, id), fr);
    }
    SetWindowTextW(g.start, g_lobby_first ? L"Start RE7" : re7_coming() ? L"Starting RE7..." : g.ui_running ? L"Stop" : L"Start");
    show_if(IDC_LEAVE, (g_lobby_first || re7_coming()) && g.page == 1);  // (13.155)
    for (auto& it : g_items) if (it.hw == g.conn_note) {  // (13.108) under the second row of players
        const int y = local_selected() && net ? 208 - 14 + 18 : 180;
        if (it.y != y) { it.y = y; it.hh = local_selected() && net ? 6 : 20; relayout(); }
        break;
    }
    show_if(IDC_CONN_NOTE, g.page == 1 && net && !local_selected());
    size_slots();
    fill_char_list();
}

// (13.136) ONE LAUNCHER A FOLDER. Two launchers on one RE7 folder write the same bridge files and spoil each other's connection. Named after the folder, so two RE7 folders on one PC (tests) still work.
struct OneOnly {
    HANDLE h = nullptr;
    bool take(const wchar_t* what, const fs::path& dir) {  // false = another process has it
        free();
        std::wstring p = dir.lexically_normal().wstring();
        while (!p.empty() && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();
        CharLowerBuffW(p.data(), static_cast<DWORD>(p.size()));
        uint64_t n = 1469598103934665603ull;  // (FNV-1a: a name may not hold a backslash)
        for (wchar_t c : p) n = (n ^ static_cast<uint64_t>(c)) * 1099511628211ull;
        h = CreateMutexW(nullptr, FALSE, (std::wstring(L"Local\\re7mp-") + what + L"-" + std::to_wstring(n)).c_str());
        if (h && GetLastError() == ERROR_ALREADY_EXISTS) { free(); return false; }
        return true;  // (no mutex could be made: never a reason not to start)
    }
    void free() { if (h) CloseHandle(h); h = nullptr; }
};
OneOnly g_one_launcher, g_one_game;
int window_home() {  // which folder this launcher runs from, as a number on its window (never 0)
    std::wstring p = exe_dir().wstring();
    CharLowerBuffW(p.data(), static_cast<DWORD>(p.size()));
    uint32_t n = 2166136261u;
    for (wchar_t c : p) n = (n ^ static_cast<uint32_t>(c)) * 16777619u;
    return static_cast<int>(n & 0x7fffffff) | 1;
}

void set_running_ui(bool running) {
    g.ui_running = running;
    if (!running) g_one_game.free(), g_lobby_first = false;
    update_enabled();
}

constexpr long kFixedPort = 27015;  // (12.31) the one port of the co-op connection: the host listens on it, a joiner types only the host's IP address

bool parse_peer(const std::wstring& text, Config& cfg) {
    if (text.empty()) return false;
    const auto colon = text.rfind(L':');
    std::wstring host = colon == std::wstring::npos ? text : text.substr(0, colon);
    int port = colon == std::wstring::npos ? static_cast<int>(kFixedPort) : static_cast<int>(std::wcstol(text.c_str() + colon + 1, nullptr, 10));
    if (host.empty() || port < 1 || port > 65535) return false;
    cfg.peer_host = narrow(host);
    cfg.peer_port = static_cast<uint16_t>(port);
    return true;
}

// (12.31, 16:33) Start also runs Resident Evil 7 through Steam (start_options.hpp): Steam's own address, so it starts the way a click in Steam starts it (launch options
// and the overlay are kept). Not when RE7 is already running (never a second copy), and not when launch_game=0 is in re7mp.ini. Steam asks the game to start; this only logs
// what was asked. The co-op link is already running by now, so a failure here never stops it.
// (13.156) Is the RE7 of the chosen folder open? Any re7.exe used to count: with another copy running somewhere the lobby said "Stop" and could not start the game. One that can not
// be looked into counts as open, and so does any while no folder is chosen.
bool re7_coming() { return g.ui_running && !g_demo && !g_lobby_first && !g_re7_hooked && network_mode_selected() && !local_selected() && launch_wanted_now(); }
bool own_re7_open() {
    fs::path mine;
    const bool known = game_dir_ok(mine);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return true;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    bool open = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !open; ok = Process32NextW(snap, &pe)) {
        if (lstrcmpiW(pe.szExeFile, L"re7.exe") != 0) continue;
        open = true;
        HANDLE h = known ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID) : nullptr;
        if (!h) continue;
        wchar_t buf[MAX_PATH * 2];
        DWORD n = static_cast<DWORD>(sizeof(buf) / sizeof(buf[0]));
        std::error_code ec;
        if (QueryFullProcessImageNameW(h, 0, buf, &n)) {
            const fs::path theirs = fs::path(std::wstring(buf, n)).parent_path();
            const bool same = fs::equivalent(theirs, mine, ec);
            open = ec ? true : same;
        }
        CloseHandle(h);
    }
    CloseHandle(snap);
    return open;
}

void run_game_through_steam() {
    g_re7_asked_at = GetTickCount64();
    const LaunchStep step = decide_launch(launch_wanted_now(), own_re7_open());
    log_line(launch_log_line(step));
    if (step != LaunchStep::Launch) return;
    // (16:55) "steam starts the game but the exe isn't the focused window": this window is in front now (Start was just pressed), and Windows only lets a new window take the
    // front from the process that is in front. This lets any process do it, so the game's window, when Steam starts it a moment later, comes up in front and not behind.
    AllowSetForegroundWindow(ASFW_ANY);
    const HINSTANCE r = ShellExecuteW(g.hwnd, L"open", widen(steam_run_url(kRe7SteamAppId)).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) log_line(launch_failed_line());
}

// ---------------------------------------------------------------- (12.31, 29 Nov) the Resident Evil 8 tab
//
// RE8 co-op is croissant's own mod (github.com/xXCroissantXx/RE8-coop). This tab does three things with it, all on the window's own thread (the window keeps painting
// through pump_messages, as in install_script): INSTALL looks up the newest release, downloads the package for this system and runs the package's own installer;
// START asks Steam to run Resident Evil Village; the other buttons open the releases page and copy the Linux launch option. The logic that can be tested is in
// re8_coop.cpp; this only asks, shows, starts programs and logs. NOT RUN IN THE REAL WORLD YET (this was written where Windows and Wine are not available).

// This program is a Windows program: on SteamOS / Linux it runs through Wine / Proton, and Wine says so (ntdll exports wine_get_version). re7mp.ini's re8_os=
// (windows / linux / steamos) overrides it, for a Wine that hides it and for testing.
HostOs detect_host_os() {
    wchar_t buf[64];
    GetPrivateProfileStringW(L"re7mp", L"re8_os", L"auto", buf, 64, ini_path().c_str());
    HostOs forced = HostOs::Windows;
    if (parse_host_os(narrow(buf), forced)) return forced;
    const HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    return nt != nullptr && GetProcAddress(nt, "wine_get_version") != nullptr ? HostOs::Linux : HostOs::Windows;
}

std::string re8_friend_id() {
    std::string t = narrow(get_text(GetDlgItem(g.hwnd, IDC_RE8_FRIEND)));
    while (!t.empty() && (t.back() == ' ' || t.back() == '\t')) t.pop_back();
    size_t b = 0;
    while (b < t.size() && (t[b] == ' ' || t[b] == '\t')) ++b;
    return t.substr(b);
}

// (12.31, 30 Nov) The folder box's text: no blanks around it, and no quotes (a path pasted from Explorer's "Copy as path" has them).
std::wstring re8_dir_text() {
    std::wstring t = get_text(GetDlgItem(g.hwnd, IDC_RE8_DIR));
    while (!t.empty() && iswspace(t.back())) t.pop_back();
    size_t b = 0;
    while (b < t.size() && iswspace(t[b])) ++b;
    t = t.substr(b);
    if (t.size() >= 2 && t.front() == L'"' && t.back() == L'"') t = t.substr(1, t.size() - 2);
    return t;
}

// The "Installed:" row (what is in the folder in the box: read from the disk, nothing is written) and the "Updates:" row (that folder's version against the newest
// release the last look at GitHub found). Both are worked out again from the disk each time, so a change made outside this program shows at the next call.
// Called when the box changes, after Detect / Browse, after a look at GitHub and after an install.
void update_re8_status() {
    const std::wstring dir = re8_dir_text();
    Re8Install inst;
    if (!dir.empty()) inst = inspect_re8_install(fs::path(dir));
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_STATUS), widen(describe_re8_install(narrow(dir), inst, g_re8_installed)).c_str());
    std::string tag, err, notes;
    bool checking = false;
    {
        std::lock_guard<std::mutex> lk(g_re8_check.mu);
        tag = g_re8_check.tag;
        notes = g_re8_check.notes;
        err = g_re8_check.error;
        checking = g_re8_check.phase == Re8Check::Phase::Checking;
    }
    // the version the folder says; if the mod is there but its menu script has no readable version, the release this program last installed from here
    const std::string have = inst.installed() ? (inst.version.empty() ? g_re8_installed : inst.version) : std::string();
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_UPD), widen(describe_re8_update(have, tag, err, checking)).c_str());
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_CHECK), !checking && !g_re8_busy);
    // (13.9991) the notes; only written when they changed, so the place somebody scrolled to stays
    const auto put = [](int id, const std::string& text) {
        const HWND c = GetDlgItem(g.hwnd, id);
        const std::wstring w = widen(text);
        if (c != nullptr && get_text(c) != w) SetWindowTextW(c, w.c_str());
    };
    put(IDC_RE8_NEWS_LBL, re8_news_title(tag));
    put(IDC_RE8_NEWS, re8_news_text(tag, notes, err, checking));
}

void set_re8_buttons(bool enabled) {
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_INSTALL), enabled ? widen(ui_theme::re8_install_button()).c_str() : g_re8_installed.empty() ? L"Installing..." : L"Updating...");  // (13.15)
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_INSTALL), enabled);
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_START), enabled);
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_CHECK), enabled);   // (12.31, 30 Nov) nothing of the folder row changes while an install runs either
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_BROWSE), enabled);
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_DETECT), enabled);
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_DIR), enabled);
    EnableWindow(GetDlgItem(g.hwnd, IDC_RE8_MYID), enabled);  // (12.32)
}

// (12.51, 4 Dec, alpha 11) The owner's notes: the Linux installer said "HOME is not set inside this program". Wine does not hand the Unix HOME to a Windows program on purpose
// (GetEnvironmentVariable("HOME") is empty on a Deck, in Proton and in plain Wine), so asking for it was never going to work. The places that DO know are readable through the
// Linux drive (Z:): this program's own Linux environment, the user list and the /home folder. find_linux_home (re8_coop.cpp) picks among them; this only reads them.
struct LinuxHere {
    LinuxHome home;
    std::string xdg_data_home;  // XDG_DATA_HOME from the same Linux environment, "" = not set
    std::string environ_block;  // (12.68) this program's whole Linux environment (SteamUser, SteamAppId, ... from Steam)
};
std::string windows_env_text(const wchar_t* name) {
    wchar_t buf[MAX_PATH * 2] = {};
    const DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])));
    return n > 0 && n < sizeof(buf) / sizeof(buf[0]) ? narrow(buf) : std::string();
}
// A Linux file as text. /proc files say they are 0 bytes long, so this reads until the end instead of asking for the size; `cap` keeps a surprise from filling memory.
std::string read_linux_file(const wchar_t* wine_path, size_t cap) {
    std::ifstream in(fs::path(wine_path), std::ios::binary);
    std::string out;
    char buf[4096];
    while (in && out.size() < cap) {
        in.read(buf, sizeof(buf));
        out.append(buf, static_cast<size_t>(in.gcount()));
    }
    return out;
}
LinuxHere linux_home_now() {
    LinuxHomeHints hints;
    hints.home_env = windows_env_text(L"HOME");
    hints.wine_home_dir = windows_env_text(L"WINEHOMEDIR");
    hints.user_name = windows_env_text(L"WINEUSERNAME");
    if (hints.user_name.empty()) hints.user_name = windows_env_text(L"USERNAME");
    hints.proc_environ = read_linux_file(L"Z:\\proc\\self\\environ", 1u << 20);
    hints.proc_status = read_linux_file(L"Z:\\proc\\self\\status", 1u << 16);
    hints.passwd = read_linux_file(L"Z:\\etc\\passwd", 1u << 20);
    std::error_code ec;
    for (fs::directory_iterator it(fs::path(L"Z:\\home"), ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code ec2;
        if (it->is_directory(ec2)) hints.home_subfolders.push_back(it->path().filename().u8string());
    }
    LinuxHere here;
    here.home = find_linux_home(hints);
    here.xdg_data_home = environ_value(hints.proc_environ, "XDG_DATA_HOME");
    here.environ_block = hints.proc_environ;
    return here;
}

// (12.53) The Steam account signed in right now, from Linux Steam's ~/.steam/registry.vdf (see parse_registry_vdf_active_user). Read at most every 10 s (the window asks often).
// (12.68, 6 Dec: SteamOS, the game in Proton, "Steam does not seem to be running") registry.vdf alone was not enough there: also the login name Steam hands the
// programs it starts (SteamUser), and, while Steam is running, loginusers.vdf's most recent account (pick_signed_in_account in steam_api.hpp).
std::string g_steam_account_how;  // (12.68) which source named the account, or what was missing (for the log when Start refuses)
std::string env_either(const LinuxHere& here, const wchar_t* wname, const char* name) {
    std::string v = windows_env_text(wname);
    if (v.empty()) v = environ_value(here.environ_block, name);
    return v;
}
bool linux_pid_alive(uint32_t pid) {
    if (pid == 0) return false;
    std::error_code ec;
    return fs::is_directory(fs::path(L"Z:\\proc\\" + std::to_wstring(pid)), ec);
}
uint32_t linux_active_user() {
    static ULONGLONG at = 0;
    static uint32_t last = 0;
    const ULONGLONG now = GetTickCount64();
    if (at != 0 && now - at < 10000) return last;
    at = now;
    last = 0;
    const LinuxHere here = linux_home_now();
    std::string reg_text;
    uint32_t from_reg = 0;
    if (!here.home.path.empty()) {
        for (const char* rel : {"/.steam/registry.vdf", "/.steam/steam/registry.vdf"}) {
            const std::string text = read_linux_file(widen(unix_to_wine_path(here.home.path + rel)).c_str(), 1u << 20);
            if (reg_text.empty()) reg_text = text;
            from_reg = parse_registry_vdf_active_user(text);
            if (from_reg != 0) { reg_text = text; break; }
        }
    }
    // Steam is running when it started this program (it sets these for every game and shortcut), or registry.vdf's Steam process still exists
    bool running = false;
    std::string running_why;
    for (const auto& [w, n] : {std::pair<const wchar_t*, const char*>{L"SteamClientLaunch", "SteamClientLaunch"}, {L"SteamAppId", "SteamAppId"}, {L"SteamGameId", "SteamGameId"},
                               {L"STEAM_COMPAT_CLIENT_INSTALL_PATH", "STEAM_COMPAT_CLIENT_INSTALL_PATH"}}) {
        if (!env_either(here, w, n).empty()) { running = true; running_why = std::string("Steam started this program (") + n + ")"; break; }
    }
    if (!running && linux_pid_alive(parse_registry_vdf_active_pid(reg_text))) { running = true; running_why = "Steam's process from registry.vdf is alive"; }
    std::string login_vdf;
    for (const fs::path& root : re8_steam_roots()) {
        std::ifstream f(root / L"config" / L"loginusers.vdf", std::ios::binary);
        if (!f) continue;
        login_vdf.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (!login_vdf.empty()) break;
    }
    const std::string steam_user = env_either(here, L"SteamUser", "SteamUser");
    const SignedInAccount who = pick_signed_in_account(from_reg, steam_user, running, login_vdf);
    last = who.account;
    if (who.account != 0) {
        g_steam_account_how = "Steam account " + std::to_string(who.account) + " from " + (who.how == "Steam's registry" ? std::string("registry.vdf") : who.how) + (running_why.empty() ? "" : "; " + running_why);
    } else {
        g_steam_account_how = std::string("no signed-in Steam account found: ") + (here.home.path.empty() ? "the Linux home folder was not found (" + here.home.tried + ")" : "home " + here.home.path) +
                              (reg_text.empty() ? ", registry.vdf not readable" : ", registry.vdf has no ActiveUser") + (steam_user.empty() ? ", no SteamUser" : ", SteamUser not in loginusers.vdf") +
                              (login_vdf.empty() ? ", loginusers.vdf not readable" : "") + (running ? "; " + running_why : ", no sign Steam is running");
    }
    return last;
}

// The Steam folders to look in for Resident Evil Village. Windows: the one in the registry, then the usual place. Linux / SteamOS (this program runs in Wine / Proton):
// the Linux Steam keeps its files under the home folder, so the usual places there, as Z:\ paths (12.32: more of them, see linux_steam_root_guesses), then the two Windows ones.
std::vector<fs::path> re8_steam_roots() {
    std::vector<fs::path> roots;
    if (g_host_os == HostOs::Linux) {
        // (12.51) the real home folder and XDG_DATA_HOME, not the empty ones Wine shows this program (until 12.50 anyone but the Deck's own "deck" user was guessed wrong)
        const LinuxHere here = linux_home_now();
        std::string xdg = windows_env_text(L"XDG_DATA_HOME");
        if (xdg.empty()) xdg = here.xdg_data_home;
        for (const std::string& guess : linux_steam_root_guesses(here.home.path, xdg)) roots.emplace_back(widen(unix_to_wine_path(guess)));
    }
    wchar_t buf[MAX_PATH * 2];
    DWORD size = sizeof(buf);  // bytes
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS) roots.emplace_back(std::wstring(buf));
    roots.emplace_back(L"C:\\Program Files (x86)\\Steam");
    return roots;
}

// Detect: a running Resident Evil Village first (its own folder), then every Steam library, then (Linux) the drives mounted under /run/media, /media and /mnt (a Steam Deck's SD card).
// Fills the folder box; false when it found nothing, and (unless `quiet`) the log says what was looked at, so a bug report shows what this computer really has.
bool detect_re8_game(bool quiet);
// (13.49) "Report a bug..." on the Resident Evil 8 page, see re8_bug_files. The folder box is used, else the game is looked for as Detect does.
void on_re8_bug_button() {
    if (!looks_like_re8(fs::path(re8_dir_text())) && !g_re8_busy) detect_re8_game(true);
    const fs::path game(re8_dir_text());
    std::string why;
    if (re8_bug_files(game, "", why).empty()) {  // asked first: nobody types a note for nothing
        log_line("Report a bug (Resident Evil 8): " + why + ".");
        MessageBoxW(g.hwnd, widen("No report was made: " + why + ".\n\nThe folder is set on the Settings page.").c_str(), L"Report a bug (Resident Evil 8)", MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::wstring note;
    if (!ask_bug_note(note, L"Report a bug (Resident Evil 8)",
                      widen(std::string(kRe8ReportNotice) + "\r\n\r\nWhat went wrong? Where were you and what did you do?").c_str(), 178)) return;
    const std::string id = bug_report_id();
    const Re8Install inst = inspect_re8_install(game);
    const std::string head = "Bug report " + id + " (Resident Evil 8)\r\nLauncher v" + std::string(kReleaseVersion) + "\r\nRE8 co-op version: " +
                             (inst.version.empty() ? std::string("not found") : inst.version) + "\r\n\r\n";
    const auto files = re8_bug_files(game, head + narrow(note) + "\r\n", why);
    std::error_code ec;
    const fs::path dir = exe_dir() / L"bug reports";
    fs::create_directories(dir, ec);
    const fs::path zip = dir / widen("RE8 bug report " + id + ".zip");
    if (files.empty() || !write_zip(zip, files)) {
        log_line("Report a bug (Resident Evil 8): could not write the zip" + (why.empty() ? std::string(" next to the launcher.") : ": " + why + "."));
        return;
    }
    const std::wstring arg = L"/select,\"" + zip.wstring() + L"\"";
    ShellExecuteW(g.hwnd, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL);
    log_line("Report a bug (Resident Evil 8): made " + zip.filename().u8string() + " (in the \"bug reports\" folder next to the launcher).");
}

bool detect_re8_game(bool quiet) {
    if (auto p = find_running_game(L"re8.exe")) {
        SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_DIR), p->wstring().c_str());
        log_line("Found Resident Evil Village (it is running): " + p->u8string());
        return true;
    }
    const bool linux_host = g_host_os == HostOs::Linux;
    const auto roots = re8_steam_roots();
    for (const auto& root : roots) {
        if (auto p = find_re8_in_libraries(steam_library_roots(root, linux_host))) {
            SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_DIR), p->wstring().c_str());
            log_line("Found Resident Evil Village in your Steam library: " + p->u8string());
            return true;
        }
    }
    if (linux_host) {  // (12.32) the owner's notes: "the installer for Linux cant detect the game properly"
        const std::vector<fs::path> parents = {fs::path(L"Z:\\run\\media"), fs::path(L"Z:\\media"), fs::path(L"Z:\\mnt")};
        if (auto p = find_re8_in_libraries(mounted_libraries(parents))) {
            SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_DIR), p->wstring().c_str());
            log_line("Found Resident Evil Village on a mounted drive: " + p->u8string());
            return true;
        }
    }
    if (!quiet) {
        log_line("Could not find Resident Evil Village automatically. Use Browse to pick the folder that contains re8.exe. What was looked at:");
        for (const std::string& line : explain_re8_search(roots, linux_host)) log_line("  " + line);
        if (linux_host) log_line("  and the drives mounted under /run/media, /media and /mnt (Z:\\run\\media, Z:\\media, Z:\\mnt here): no Steam library with re8.exe on them");
    }
    return false;
}

// ---- (12.32, 2 Dec) The friend row: "a way to get the steamid64 friend id for the re8 installer" ----------------------------------------------------------
// Copy my ID: your own SteamID64, to send to your friend. (12.42, 3 Dec: "get rid of the re8 pick a friend, keep the copy my id": "Pick a friend..." is gone.)

// (12.41) Your own SteamID64: from Steam's files (the account that signed in last), else from the Steam interface when it runs. 0 = not found; `how` says where it came from.
uint64_t find_my_steam_id64(std::string& how) {
    for (const auto& root : re8_steam_roots()) {
        const SteamLocalPeople p = read_steam_local_people(root);
        if (p.me.id != 0) {
            how = "from Steam's files in " + root.u8string() + (p.accounts.size() > 1 ? ": the account that signed in last" : "");
            return p.me.id;
        }
    }
    const uint64_t me = my_steam_id();
    if (me != 0) how = "from the signed-in Steam account";
    return me;
}

// (12.41, 3 Dec: "the steamid64 for re8 should autofill with your current id64 and get rid of the button to copy their friend's id") The box holds your own id unless one was picked or
// typed (g_re8_picked). Called once the window is made, and again when the box is emptied by hand. "Copy my ID" stays (12.42).
void autofill_re8_id() {
    if (g_re8_picked) return;
    std::string how;
    const uint64_t me = find_my_steam_id64(how);
    if (me == 0) {
        log_line("Resident Evil 8: your own SteamID64 could not be found (Steam's files do not name the account that signed in, and Steam is not running); the box stays empty. It is the 17 digits "
                 "in the address of your Steam profile.");
        return;
    }
    g_my_re8_id = std::to_string(me);
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_FRIEND), widen(g_my_re8_id).c_str());
    log_line("Resident Evil 8: the SteamID64 box was filled with your own (" + std::to_string(me) + ", " + how + ").");
}

// (12.42) "Copy my ID": your own SteamID64 on the clipboard (the same id the box is filled with).
void copy_my_steam_id64() {
    std::string how;
    const uint64_t me = find_my_steam_id64(how);
    if (me == 0) {
        log_line("Resident Evil 8: your own SteamID64 could not be found (Steam's files do not name the account that signed in, and Steam is not running). It is the 17 digits in the address "
                 "of your Steam profile (steamcommunity.com/profiles/<the number>).");
        MessageBoxW(g.hwnd, L"Your SteamID64 could not be found: Steam's files do not name the account that signed in, and Steam is not running.\n\nIt is the 17 digits (starting 7656119) in the "
                            L"address of your Steam profile: steamcommunity.com/profiles/<the number>.",
                    L"Molded Together Launcher", MB_ICONINFORMATION);
        return;
    }
    put_on_clipboard(widen(std::to_string(me)));
    log_line("Resident Evil 8: your SteamID64 " + std::to_string(me) + " (" + how + ") is on the clipboard.");
}

void browse_re8_game() {
    BROWSEINFOW bi{};
    bi.hwndOwner = g.hwnd;
    bi.lpszTitle = L"Select your Resident Evil Village folder (the one containing re8.exe)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    wchar_t path[MAX_PATH];
    if (SHGetPathFromIDListW(pidl, path)) {
        SetWindowTextW(GetDlgItem(g.hwnd, IDC_RE8_DIR), path);
        if (!looks_like_re8(fs::path(path))) log_line("re8.exe is not in that folder: " + narrow(path));
    }
    CoTaskMemFree(pidl);
}

// "Check now" / when the window opens: the newest release on GitHub, asked on a thread of its own (the window keeps painting). The answer is shown by the timer.
void start_re8_check() {
    {
        std::lock_guard<std::mutex> lk(g_re8_check.mu);
        if (g_re8_check.phase == Re8Check::Phase::Checking) return;
        g_re8_check.phase = Re8Check::Phase::Checking;
        g_re8_check.error.clear();
    }
    update_re8_status();  // says "Checking GitHub..." and greys the button
    const std::string agent = user_agent();
    std::thread([agent] {
        auto http = make_winhttp_client(agent);
        ReleaseInfo rel;
        std::string err;
        const bool ok = fetch_re8_release(*http, rel, err);
        std::lock_guard<std::mutex> lk(g_re8_check.mu);
        if (ok) {
            g_re8_check.tag = rel.tag.empty() ? rel.title : rel.tag;
            g_re8_check.notes = rel.notes;
            g_re8_check.error.clear();
            g_re8_check.phase = Re8Check::Phase::Done;
        } else {  // the tag of an earlier look stays: it was true then
            g_re8_check.error = err;
            g_re8_check.phase = Re8Check::Phase::Failed;
        }
        g_re8_check.news = true;
    }).detach();
}

// The 200 ms timer: when the thread has an answer, show it in the row and say it in the log (once).
void refresh_re8_check() {
    bool news = false;
    {
        std::lock_guard<std::mutex> lk(g_re8_check.mu);
        news = g_re8_check.news;
        g_re8_check.news = false;
    }
    if (!news) return;
    update_re8_status();
    const std::wstring text = GetWindowTextLengthW(GetDlgItem(g.hwnd, IDC_RE8_UPD)) > 0 ? get_text(GetDlgItem(g.hwnd, IDC_RE8_UPD)) : std::wstring();
    if (!text.empty()) log_line("Resident Evil 8 co-op: " + narrow(text));
}

// While a download or an installer of this tab runs: the buttons are off and the RE7 install / start wait (g_installing), and the window cannot be closed.
struct Re8Busy {
    Re8Busy() {
        g_installing = g_re8_busy = true;
        set_re8_buttons(false);
    }
    ~Re8Busy() {
        g_installing = g_re8_busy = false;
        if (IsWindow(g.hwnd)) set_re8_buttons(true);
    }
};

// Keeps the window painting for `ms` (or until the window is gone); false when it is gone.
bool wait_painting(DWORD ms) {
    MsgWaitForMultipleObjects(0, nullptr, FALSE, ms, QS_ALLINPUT);
    pump_messages();
    return IsWindow(g.hwnd) != FALSE;
}

// Windows: unpack the .zip next to this program (RE8-coop\<release>\) and run its Install.cmd in a console window of its own (it asks what it needs there);
// this waits until that window is closed and reports its exit code. Install.cmd is started through cmd.exe so there is a process to wait for.
bool re8_install_windows(const std::vector<uint8_t>& zip, const ReleaseInfo& rel, const std::string& friend_id, const std::string& game_dir) {
    const fs::path dest = exe_dir() / L"RE8-coop" / fs::u8path(safe_folder_name(rel.tag));
    std::vector<std::string> names;
    std::string err;
    if (!extract_zip_to(zip, dest, names, err)) {
        log_line("Could not unpack the package: " + err);
        return false;
    }
    log_line("Unpacked " + std::to_string(names.size()) + " files into " + dest.u8string());
    const std::string install_cmd = find_in_names(names, "Install.cmd");
    if (install_cmd.empty()) {
        log_line("The package has no Install.cmd, so there is nothing to run. Open " + dest.u8string() + " and look.");
        return false;
    }
    const fs::path cmd = dest / fs::u8path(install_cmd);
    wchar_t comspec[MAX_PATH * 2] = {};
    if (GetEnvironmentVariableW(L"ComSpec", comspec, static_cast<DWORD>(sizeof(comspec) / sizeof(comspec[0]))) == 0) lstrcpyW(comspec, L"cmd.exe");
    const std::wstring args = widen(windows_installer_args(friend_id, game_dir));
    if (!game_dir.empty()) {  // (12.31, 30 Nov) the folder box reaches the installer as -GameDir, for the case that it cannot find the game itself
        if (cmd_safe_game_dir(game_dir).empty()) log_line("The game folder has a character that cmd.exe would misread (& % ^ ! | < > or a quote), so the installer is not told about it and looks for the game itself.");
        else log_line("Telling the installer where the game is: " + cmd_safe_game_dir(game_dir));
    }
    std::wstring line = L"\"" + std::wstring(comspec) + L"\" /c \"\"" + cmd.wstring() + L"\"" + (args.empty() ? L"" : L" " + args) + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    const std::wstring work = cmd.parent_path().wstring();
    if (!CreateProcessW(nullptr, &line[0], nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, work.c_str(), &si, &pi)) {
        log_line("Could not start Install.cmd (Windows error " + std::to_string(GetLastError()) + "). You can run it yourself: " + cmd.u8string());
        return false;
    }
    CloseHandle(pi.hThread);
    log_line("Install.cmd is running in its own window. Answer it there; this window waits until it is closed.");
    while (MsgWaitForMultipleObjects(1, &pi.hProcess, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
        pump_messages();
        if (!IsWindow(g.hwnd)) {
            CloseHandle(pi.hProcess);
            return false;
        }
    }
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    if (code != 0) {
        log_line("The installer window closed with code " + std::to_string(code) + ": something stopped it. Read what it said there; you can run it again from " + cmd.u8string());
        return false;
    }
    log_line("The installer finished.");
    return true;
}

// Starts a program of the Linux side from here (this program runs inside Wine): CreateProcess on a Unix file. True when Wine took it; it says nothing about
// whether it worked (the script's log does).
bool start_unix_process(const std::wstring& command_line) {
    std::wstring line = command_line;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, &line[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return false;
    if (pi.hThread) CloseHandle(pi.hThread);
    if (pi.hProcess) CloseHandle(pi.hProcess);
    return true;
}

std::string read_text_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// The lines of a piece of text (a trailing newline does not make an empty last line; carriage returns are dropped).
std::vector<std::string> split_log_lines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (const char c : text) {
        if (c == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur += c;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

// Linux / SteamOS: save the .tar.gz in ~/MoldedTogether/RE8-coop, write a small script beside it and run it with the system's sh. There is no window for the
// installer to ask in, so the script answers its questions (see linux_install_script) and everything it says goes to install.log, which is read here as it grows and
// shown in the log. If the system will not start the script from here, the file is still there and the log says what to type in a terminal.
bool re8_install_linux(const std::vector<uint8_t>& tarball, const ReleaseAsset& asset, const std::string& friend_id, const std::string& game_dir) {
    // (12.51, 4 Dec, alpha 11) Wine hides HOME from this program, so it is looked up through the Linux side (linux_home_now); until 12.50 an empty HOME ended the install here.
    const LinuxHere here = linux_home_now();
    const std::string home = here.home.path;
    if (home.empty()) {
        log_line("Could not find your Linux home folder, so there is nowhere to put the package (looked: " + here.home.tried + "). Download " + asset.name +
                 " from " + kRe8ReleasesPage + " and follow the README there.");
        return false;
    }
    log_line("Your Linux home folder is " + home + " (found through " + here.home.how + ").");
    const std::string dir_unix = home + "/MoldedTogether/RE8-coop";
    const fs::path dir = fs::path(widen(unix_to_wine_path(dir_unix)));
    std::error_code ec;
    fs::create_directories(dir, ec);
    const std::string tar_name = safe_folder_name(asset.name), script_name = "run-installer.sh", log_name = "install.log";
    {
        std::ofstream t(dir / fs::u8path(tar_name), std::ios::binary | std::ios::trunc);
        if (t) t.write(reinterpret_cast<const char*>(tarball.data()), static_cast<std::streamsize>(tarball.size()));
        std::ofstream sh(dir / script_name, std::ios::binary | std::ios::trunc);  // LF line endings: written as bytes, not through a text-mode conversion
        std::string game_unix;  // (12.31, 30 Nov) the folder box as a Unix path, for install-linux.sh --game-dir; only a folder on the Linux drive (Z:) has one
        if (!game_dir.empty()) {
            if (wine_to_unix_path(game_dir, game_unix)) log_line("Telling the installer where the game is: " + game_unix);
            else log_line("The game folder is not on the Linux drive (Z:), so the installer is not told about it and looks for the game itself.");
        }
        const std::string script = linux_install_script(dir_unix, tar_name, friend_id, log_name, game_unix);
        if (sh) sh.write(script.data(), static_cast<std::streamsize>(script.size()));
        if (!t || !sh) {
            log_line("Could not write into " + dir_unix + " (is it write-protected?).");
            return false;
        }
    }
    fs::remove(dir / log_name, ec);
    log_line("Saved " + tar_name + " and the install script in " + dir_unix);
    const std::wstring script_unix = widen(dir_unix + "/" + script_name);
    // Two ways to ask Wine to run a Linux program; the second only when the first did not make the log appear.
    const std::vector<std::wstring> ways = {L"Z:\\bin\\sh \"" + script_unix + L"\"", L"cmd.exe /c start \"\" /unix /bin/sh \"" + script_unix + L"\""};
    bool started = false;
    for (const auto& way : ways) {
        if (!start_unix_process(way)) continue;
        for (int i = 0; i < 40 && !started; ++i) {  // up to 16 seconds for the log to appear
            if (!wait_painting(400)) return false;
            started = fs::exists(dir / log_name, ec);
        }
        if (started) break;
    }
    if (!started) {
        log_line("This system did not start the installer from here. Everything is ready, so do it by hand: open a terminal (Konsole, in Desktop Mode) and type:");
        log_line("    cd '" + dir_unix + "' && sh run-installer.sh");
        log_line("Its progress is written to " + dir_unix + "/" + log_name + ".");
        return false;
    }
    log_line("The installer is running in the background (no window). Its progress follows:");
    size_t shown = 0;
    for (int i = 0; i < 3000; ++i) {  // up to about 20 minutes
        const std::string text = read_text_file(dir / log_name);
        for (const std::string& l : split_log_lines(log_news(text, shown))) {
            if (!linux_log_noise(l)) log_line("  " + l);  // (12.53) the Steam overlay's ld.so / "fork without exec" lines are left out (the installer's own log keeps them)
        }
        int status = 0;
        if (parse_linux_done(text, status)) {
            if (status != 0) log_line("The installer stopped with code " + std::to_string(status) + ". The lines above say why; the whole text is in " + dir_unix + "/" + log_name);
            else log_line("The installer finished.");
            return status == 0;
        }
        if (!wait_painting(400)) return false;
    }
    log_line("The installer is still going after 20 minutes. It keeps running by itself; read " + dir_unix + "/" + log_name + " to see where it is.");
    return false;
}

void open_re8_page() {
    ShellExecuteW(g.hwnd, L"open", widen(kRe8ReleasesPage).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

// "Install / update co-op": the newest release -> the file for this system -> the question -> the download -> the installer.
void do_re8_install() {
    if (g_installing || g_re8_busy) return;
    const bool linux_host = g_host_os == HostOs::Linux;
    const std::string friend_id = re8_friend_id();
    if (!friend_id.empty() && !is_steam_id64(friend_id)) {
        MessageBoxW(g.hwnd, L"That does not look like a SteamID64: it is 17 digits and starts with 7656119.\n\nYour own is filled in for you, and "
                            L"\"Copy my ID\" copies it; a friend's is in their Steam profile address (steamcommunity.com/profiles/<the number>). Or leave the box empty (Windows only) and the installer asks.",
                    widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
        return;
    }
    if (linux_host && friend_id.empty()) {
        MessageBoxW(g.hwnd, L"Fill in the SteamID64 first (17 digits starting with 7656119; the box is normally filled with your own; \"Copy my ID\" copies it). The Linux installer runs without a window, so it cannot ask you.",
                    widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
        return;
    }
    if (linux_host && re8_dir_text().empty()) detect_re8_game(true);  // (12.32) the box is empty: look in Steam's folders and on the mounted drives, so the installer is told where the game is
    std::string game_dir;  // (12.31, 30 Nov) what the folder box holds: handed to the installer, which then does not have to find the game; "" = the installer looks by itself
    {
        const std::wstring dir_w = re8_dir_text();
        if (!dir_w.empty()) {
            if (!looks_like_re8(fs::path(dir_w))) {
                MessageBoxW(g.hwnd, L"re8.exe is not in the folder in the RE8 folder box, so the installer cannot use it.\n\nPick the folder Resident Evil Village is installed in "
                                    L"(Detect finds it through Steam), or empty the box and the installer looks for the game itself.",
                            widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
                return;
            }
            game_dir = narrow(dir_w);
        }
    }
    Re8Busy busy;
    log_line(std::string("Resident Evil 8 co-op: looking for the newest release on GitHub (this computer: ") + host_os_label(g_host_os) + ")...");
    auto http = make_winhttp_client(user_agent());
    ReleaseInfo rel;
    std::string err;
    if (!fetch_re8_release(*http, rel, err)) {
        log_line(err);
        log_line(std::string("You can get it yourself from ") + kRe8ReleasesPage);
        return;
    }
    {   // what was just read is the same answer the Updates row looks for: show it there too (the row compares it with the folder's own version)
        std::lock_guard<std::mutex> lk(g_re8_check.mu);
        g_re8_check.tag = rel.tag.empty() ? rel.title : rel.tag;
        g_re8_check.notes = rel.notes;
        g_re8_check.error.clear();
        g_re8_check.phase = Re8Check::Phase::Done;
    }
    update_re8_status();
    const Re8Pick pick = choose_re8_asset(rel, g_host_os);
    log_line("Newest release: " + (rel.tag.empty() ? rel.title : rel.tag) + (pick.ok ? ", for you: " + describe_asset(pick.asset) : std::string()));
    if (!pick.ok) {
        log_line(pick.why);
        log_line(std::string("Releases: ") + kRe8ReleasesPage);
        MessageBoxW(g.hwnd, widen(pick.why).c_str(), widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
        return;
    }
    const std::string tag = rel.tag.empty() ? rel.title : rel.tag;
    if (MessageBoxW(g.hwnd, widen(ui_theme::re8_confirm_text(tag, describe_asset(pick.asset), linux_host)).c_str(), widen(ui_theme::app_title()).c_str(),
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        log_line("Cancelled: nothing was downloaded.");
        return;
    }
    std::vector<uint8_t> bytes;
    int last_step = -1;
    const bool got = download_re8_asset(*http, pick.asset, g_host_os, bytes, err, [&](uint64_t have, uint64_t total) {  // a line at every 10 %, and the window keeps answering
        const int step = total != 0 ? static_cast<int>(have * 10 / total) : static_cast<int>(have / (1024 * 1024));
        if (step != last_step) {
            last_step = step;
            log_line(total != 0 ? "Downloading " + pick.asset.name + "... " + std::to_string(have * 100 / total) + "%" : "Downloading " + pick.asset.name + "... " + std::to_string(have / 1024) + " KB");
        }
        pump_messages();
    });
    if (!got) {
        log_line("Download failed: " + err);
        return;
    }
    log_line("Downloaded " + describe_asset(pick.asset) + ".");
    const bool ok = linux_host ? re8_install_linux(bytes, pick.asset, friend_id, game_dir) : re8_install_windows(bytes, rel, friend_id, game_dir);
    if (!IsWindow(g.hwnd)) return;
    if (ok) {
        g_re8_installed = tag;
        save_ini();
        if (re8_dir_text().empty()) detect_re8_game(true);  // the installer found the game by itself: find it the same way here, so the rows below can look inside it
        update_re8_status();
        {   // (12.31, 30 Nov) the installer said it finished; this looks in the folder and says whether the files really are there
            const std::wstring dir_w = re8_dir_text();
            if (dir_w.empty()) log_line("The game folder is not known here, so the installed files were not checked. Use Detect or Browse, then read the Installed row.");
            else log_line("Checked the game folder: " + describe_re8_install(narrow(dir_w), inspect_re8_install(fs::path(dir_w)), tag));
        }
        log_line("Resident Evil 8 co-op " + tag + " is installed. Press Start Resident Evil 8 (or start the game from Steam)." +
                 (linux_host ? std::string(" On Linux / SteamOS, set the Steam launch option once (the button copies it).") : std::string()));
    }
}

// "Start Resident Evil 8": Steam's own address, so it starts the way a click in Steam starts it (launch options and the overlay are kept). Not when the game is
// already running. Steam asks the game to start; this only logs what was asked. (Under Wine / Proton the address goes to the system's Steam; if that fails, the log says so.)
void do_re8_start() {
    if (g_installing || g_re8_busy) return;
    if (find_running_game(L"re8.exe").has_value()) {
        log_line("Resident Evil Village is already running: not starting a second copy.");
        return;
    }
    {   // (12.31, 30 Nov) the game starts either way; this only says so when the co-op is missing from the folder in the box
        const std::wstring dir_w = re8_dir_text();
        if (!dir_w.empty()) {
            const Re8Install inst = inspect_re8_install(fs::path(dir_w));
            if (inst.folder_ok && !inst.installed()) log_line("Note: " + describe_re8_install(narrow(dir_w), inst, g_re8_installed) + " The game starts without the co-op.");
        }
    }
    log_line("Asking Steam to start Resident Evil Village...");
    AllowSetForegroundWindow(ASFW_ANY);  // so the game's window comes up in front, as for RE7
    const HINSTANCE r = ShellExecuteW(g.hwnd, L"open", widen(steam_run_url(kRe8SteamAppId)).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) {
        log_line("Steam could not be asked from here (is Steam installed and signed in?). Start Resident Evil Village from Steam yourself.");
    }
}

// ---------------------------------------------------------------- (13.91) local co-op: "Local / split screen"
// Start brings a copy of the game for each player up to date (local_coop.hpp), links them on this PC and starts them; local_tick() then waits for each copy's script, puts its window in
// its place, keeps it there, and closes a copy whose saves are not apart. The player's normal RE7 folder, settings and saves are only read.

// (13.92) Both lists: the keyboard and the controllers that are connected, by model. Player 2 (or whoever has nothing) gets the first one nobody has.
void fill_local_lists(bool again) {
    const auto pads = seen_pads();
    const int n = local_count();
    const auto taken = [&](const std::string& id) { return std::find(g_local_want, g_local_want + n, id) != g_local_want + n; };
    for (int i = 1; i <= n; ++i) {
        std::string& w = g_local_want[i % n];  // (player 1 last: they begin on the keyboard)
        if (w.empty()) for (const auto& p : pads) if (!taken(p.id)) { w = p.id; break; }
    }
    std::vector<std::string> ids{kKeyboardId};
    std::vector<std::wstring> lines{L"Keyboard and mouse"};
    for (const auto& p : pads) {
        ids.push_back(p.id);
        lines.push_back(widen(p.name));
    }
    for (int i = 0; i < n; ++i)
        if (const auto& w = g_local_want[i]; std::find(ids.begin(), ids.end(), w) == ids.end()) {
            ids.push_back(w);
            lines.push_back(w.empty() ? L"Connect a controller" : widen(pad_name_of_id(w)) + L" (not connected)");
        }
    static std::vector<std::wstring> shown;
    static std::vector<std::string> sel;
    const std::vector<std::string> want(g_local_want, g_local_want + n);
    if (!again && ids == g_local_items && lines == shown && sel == want) return;
    for (int i = 0; i < n; ++i)
        if (HWND b = GetDlgItem(g.hwnd, kLocLists[i]); !b || SendMessageW(b, CB_GETDROPPEDSTATE, 0, 0)) return;  // somebody is choosing: next time
    g_local_items = ids;
    shown = lines;
    sel = want;
    for (int i = 0; i < n; ++i) {
        HWND box = GetDlgItem(g.hwnd, kLocLists[i]);
        SendMessageW(box, CB_RESETCONTENT, 0, 0);
        for (const auto& t : lines) SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t.c_str()));
        SendMessageW(box, CB_SETCURSEL, static_cast<WPARAM>(std::find(ids.begin(), ids.end(), want[static_cast<size_t>(i)]) - ids.begin()), 0);
    }
}

// Right of the radios: how many controllers there are, and which one somebody is pressing right now (to tell two of the same model apart)
void show_local_pads(bool again) {
    static std::wstring shown;
    fill_local_lists(false);
    const auto pads = seen_pads();
    std::wstring t = pads.empty() ? L"no controller found" : pads.size() == 1 ? L"1 controller found" : std::to_wstring(pads.size()) + L" controllers found";
    for (const auto& p : pads) if (p.pressed) t = L"pressed: " + widen(p.name);
    if (!again && t == shown) return;
    shown = t;
    SetWindowTextW(g.conn_note, t.c_str());
}

// Which of RE7's devices each player's controller is (PadMatcher), told to the copies when it changes and every 5 s
void write_local_flags(bool only_changes = false) {
    static PadMatcher match[kLocalMax + 1];
    static int64_t since = 0;
    static int told[kLocalMax + 1];
    if (since != g.local_since) {
        since = g.local_since;
        for (int p = 1; p <= kLocalMax; ++p) match[p] = {}, told[p] = -2;
    }
    const auto pads = seen_pads();
    std::map<std::string, uint32_t> real;
    for (const auto& p : pads) real[p.id] = p.presses;
    for (int p = 1; p <= local_count(); ++p) {
        const fs::path dir = data_dir_for(local_copy_dir(g.local_game, p));
        if (const auto seen = local_game_pads(dir, p, since)) match[p].tick(static_cast<int64_t>(GetTickCount64()), real, *seen);
        const std::string& want = g_local_want[p - 1];
        const bool keys = want == kKeyboardId;
        const int dev = keys ? -1 : match[p].device(want);
        std::string name = keys ? "" : pad_name_of_id(want);
        for (const auto& s : pads) if (s.id == want) name = s.name;
        if (only_changes && dev == told[p]) continue;
        if (write_local_flag(dir, p, local_count(), keys, dev, name, static_cast<int64_t>(std::time(nullptr)), kLocalFps[local_fps_index()], local_light()) && dev != told[p]) {
            if (dev >= 0) log_line("Local co-op: player " + std::to_string(p) + "'s " + name + " is found in their game.");
            told[p] = dev;
        }
    }
}

// (13.120) The owner: "people might play with 2 monitors and a keyboard and mouse on one pc", and one person who tests both sides
void say_keyboard_shared() {
    static bool said = false;
    const bool now = keyboard_shared({g_local_want, g_local_want + local_count()});
    if (now && !said) log_line("Local co-op: the keyboard and mouse are shared. They play the game in front: press Alt+Tab to change over (RE7 keeps the mouse inside its window). The others stand still meanwhile.");
    said = now;
}

void on_local_choice(int id) {
    if (id == IDC_LOC_COUNT) {
        for (int i = local_count(); i < kLocalMax; ++i) g_local_want[i].clear();  // (who does not play holds nothing)
        for (int i = 0; i < local_count(); ++i) for (int k = 0; k < i; ++k) if (g_local_want[i] == g_local_want[k] && g_local_want[i] != kKeyboardId) g_local_want[i].clear();
        fill_local_lists(true);
        update_enabled();
    } else if (id != IDC_LOC_LAYOUT && id != IDC_LOC_FPS && id != IDC_LOC_LIGHT && id != IDC_LOC_SHARE) {  // two players never hold the same controller: the other one gets what this one had. (13.120) The keyboard and mouse may be shared
        const int me = static_cast<int>(std::find(kLocLists, kLocLists + kLocalMax, id) - kLocLists);
        const int at = static_cast<int>(SendMessageW(GetDlgItem(g.hwnd, id), CB_GETCURSEL, 0, 0));
        if (at >= 0 && at < static_cast<int>(g_local_items.size())) {
            const std::string had = g_local_want[me];
            g_local_want[me] = g_local_items[static_cast<size_t>(at)];
            for (int o = 0; o < local_count(); ++o) if (o != me && g_local_want[me] != kKeyboardId && g_local_want[o] == g_local_want[me]) g_local_want[o] = had == g_local_want[me] ? "" : had;
        }
        fill_local_lists(true);
        g.local_fronted = false;  // the keyboard player's game comes in front
        say_keyboard_shared();
    }
    save_ini();
    if (g.local_on) write_local_flags();
}

// The first time: which of your saves both local players begin with (from the co-op saves if there are any, else the single-player ones). Copied for each; the originals are only read.
// false = cancelled.
bool local_saves_ready() {
    const fs::path sp(get_text(g.savedir));
    if (coop_dir_for(sp).empty()) return true;  // no save folder known: RE7 makes the players' folders itself, and they begin a new game
    fs::path dirs[kLocalMax + 1];
    const int n = local_count();
    bool all = true;
    for (int p = 1; p <= n; ++p) {
        dirs[p] = coop_dir_for(sp).parent_path() / local_save_name(p);
        all = all && coop_dir_ready(dirs[p]);
    }
    if (!all) {
        // (13.95) somebody new joins players who have local saves already: they get what player 1 has, or they could not go on from there together
        const bool joins = coop_dir_ready(dirs[1]) && !save_rows(dirs[1]).empty();
        const fs::path co = coop_dir_for(sp), from = joins ? dirs[1] : coop_dir_ready(co) && !save_rows(co).empty() ? co : sp;
        const auto rows = save_rows(from);
        std::vector<std::string> ticked;
        if (joins) {
            for (const auto& row : rows) if (row.slot <= kMaxSlot) ticked.push_back(row.file);  // (13.181: what is past the 15 stays with player 1)
            log_line("Local co-op: the new player begins with a copy of player 1's local saves.");
        } else if (!rows.empty()) {
            CoopManifest notes(coop_notes_file(data_dir_for(fs::path(get_text(g.gamedir))), co));
            notes.load();
            auto lines = save_lines(from, rows, notes);
            for (auto& l : lines) l.ticked = false;
            int room = kMaxSlot;  // (13.181)
            for (int p = 1; p <= n; ++p) if (!coop_dir_ready(dirs[p])) room = std::min(room, room_for_saves(dirs[p]));
            if (save_window_limited(L"Local co-op has its own saves for each player.\n\nTick the saves everyone begins with (15 at most): each gets a copy, and your own saves stay as they are. "
                                    L"Tick nothing to begin a new game. This is asked once.",
                                    lines, rows, room, L"Continue", L"Cancel") != 1)
                return false;
            for (size_t i = 0; i < rows.size(); ++i) if (lines[i].ticked) ticked.push_back(rows[i].file);
        }
        for (int p = 1; p <= n; ++p) {
            if (coop_dir_ready(dirs[p])) continue;
            const CopyOutcome r = prepare_saves_dir(from, dirs[p], ticked);
            if (!r.ok) {
                log_line("Local co-op: player " + std::to_string(p) + "'s saves could not be set up: " + r.why + ".");
                MessageBoxW(g.hwnd, (L"The saves for local co-op could not be set up: " + widen(r.why) + L".\n\nYour own saves were not changed.").c_str(), L"Local / split screen", MB_ICONWARNING);
                return false;
            }
        }
        log_line("Local co-op: each player has their own saves now (" + std::to_string(ticked.size()) + " copied). Your own saves were not changed.");
    }
    for (int p = 1; p <= n; ++p) if (!list_saves_in_steam(dirs[p])) return false;
    return true;
}

void do_local_start(const fs::path& game) {
    // (13.120) Not twice at once: a second Start that came in while a question of the first was open started every game two times (seen with a test program's press; the mouse cannot, the window is locked then)
    static bool busy = false;
    if (busy || g.local_on) return;
    busy = true;
    struct Free { ~Free() { busy = false; } } free_at_end;
    const wchar_t* title = L"Local / split screen";
    const auto say = [&](const std::wstring& t) { MessageBoxW(g.hwnd, t.c_str(), title, MB_ICONINFORMATION); };
    if (is_local_copy(game)) return say(L"The RE7 folder on the settings page is a local player's copy. Press Detect there to go back to the real one.");
    const int players = local_count();
    const std::string twice = local_pads_problem({g_local_want, g_local_want + players});
    if (!twice.empty()) return say(widen(twice));
    if (my_steam_id() == 0) return say(L"Steam does not seem to be running (or nobody is signed in). Start Steam, then press Start again.");
    bool runs[kLocalMax + 1] = {};
    bool all = true, any = false;
    for (int p = 1; p <= players; ++p) {
        runs[p] = local_game_pid(local_copy_dir(game, p)) != 0;
        all = all && runs[p];
        any = any || runs[p];
    }
    if (!any && find_running_re7()) return say(L"Resident Evil 7 is open. Close it first: local co-op starts one game for each player.");
    if (GetPrivateProfileIntW(L"re7mp", L"local_told", 0, ini_path().c_str()) == 0) {
        if (MessageBoxW(g.hwnd,
                        L"Local co-op is EXPERIMENTAL.\n\n"
                        L"It runs Resident Evil 7 once for each player on this PC, and links the games. That needs a lot of memory: for two players 32 GB is best and 16 GB is tight. Three or four players need a very strong PC.\n\n"
                        L"The first start makes a folder for each player beside your RE7 folder (about 250 MB each; the big files are shared). Your normal game, its settings and its saves are not changed: "
                        L"each local player has saves of their own.\n\nGo on?",
                        title, MB_YESNO | MB_ICONINFORMATION) != IDYES) return;
        WritePrivateProfileStringW(L"re7mp", L"local_told", L"1", ini_path().c_str());
    }
    const double gb = free_memory_gb();
    if (!any && gb < kLocalGameGb * players) {
        wchar_t t[400];
        swprintf_s(t, L"This PC has room for about %.0f GB more (memory and page file). %d games need about %d GB, even with low settings, and one of them may close by itself.\n\nClose other programs or restart the PC first, or start anyway?", gb, players, static_cast<int>(kLocalGameGb * players + 0.5));
        if (MessageBoxW(g.hwnd, t, title, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    if (!any && !local_saves_ready()) {
        log_line("Not started.");
        return;
    }
    apply_character(true);
    apply_story_sync(true);
    apply_enemy_sync(true);
    apply_health_bars(true);
    apply_boss_bar(true);
    apply_speedrun(true);
    apply_death_options(true);
    apply_balance(true);
    apply_channel(true);
    if (!all) {
        log_line("Local co-op: getting each player's copy of the game ready...");
        g_installing = true;
        LocalPrepared r[kLocalMax + 1];
        std::atomic<bool> done{false};
        std::thread t([&] {
            for (int p = 1; p <= players; ++p) {
                if (runs[p]) r[p].ok = true;  // (its files are in use)
                else r[p] = prepare_local_copy(game, p);
                if (!r[p].ok) break;
            }
            done = true;
        });
        while (!done) {
            pump_messages();
            Sleep(20);
        }
        t.join();
        g_installing = false;
        for (int p = 1; p <= players; ++p) {
            if (!r[p].ok) {
                log_line("Local co-op: player " + std::to_string(p) + "'s copy is not ready: " + r[p].why + ".");
                return say(L"Player " + std::to_wstring(p) + L"'s copy of the game could not be made ready:\n\n" + widen(r[p].why) + L".");
            }
            log_line("Local co-op: player " + std::to_string(p) + "'s copy is ready (" + std::to_string(r[p].linked) + " shared, " + std::to_string(r[p].copied) + " copied, " +
                     std::to_string(r[p].removed) + " removed).");
        }
    }
    g.local_game = game;
    g.local_since = static_cast<int64_t>(std::time(nullptr));
    g.local_n = players;
    write_local_flags();  // before the games start: their scripts read it as they load
    for (int p = 1; p <= players; ++p) {  // (13.199) who plays whom
        const std::string key = local_character(p);
        sync_local_character(game, p, character_open_here(key) ? key : "auto", creator_here(), characters_open_here());
    }
    std::string err;
    const auto stop_links = [&] { for (int p = players; p >= 1; --p) local_engine(p).stop(); };
    const auto hub = std::make_shared<LocalLinkHub>();  // (13.95) three and four are linked in here, as a lobby (local_link.hpp)
    for (int p = 1; p <= players; ++p) {
        Config c;
        c.data_dir = data_dir_for(local_copy_dir(game, p));
        c.mode = Mode::Network;
        c.name = p == 1 ? narrow(get_text(g.name)) : "Player " + std::to_string(p);
        c.build = exe_build();  // (13.9998)
        if (players == 2) {
            c.transport = p == 1 ? Transport::TcpHost : Transport::TcpJoin;
            c.listen_port = c.peer_port = kLocalPort;
            c.peer_host = "127.0.0.1";  // the host listens on this PC only
        } else {
            c.transport = p == 1 ? Transport::SteamHost : Transport::SteamJoin;
            c.lobby4 = p == 1;
            c.peer_steam_id = p == 1 ? 0 : local_link_id(1);
            c.steam_api = [hub, p, name = c.name] { return std::make_unique<LocalLink>(hub, p, name); };
        }
        if (!local_engine(p).start(c, err)) {
            stop_links();
            return say(L"Could not start: " + widen(err));
        }
        for (int i = 0; players > 2 && p > 1 && i < 100 && g.engine.status().lobby_rows.size() < static_cast<size_t>(p); ++i) {  // one after the other: the order they come in is their number
            pump_messages();
            Sleep(20);
        }
    }
    for (int p = 1; p <= players; ++p) {
        g.local_p[p] = {};
        g.local_p[p].ready = runs[p];
        g.local_p[p].at = g.local_since;
        if (!runs[p] && players > 2 && p > 1) {  // (13.95) three games loading at once left Windows 0.2 GB for a moment: one after the other
            g.local_p[p].waits = true;
            continue;
        }
        if (!runs[p] && !start_local_game(local_copy_dir(game, p), err)) {
            log_line("Local co-op: player " + std::to_string(p) + "'s game did not start: " + err);
            stop_links();
            for (int q = 1; q < p; ++q) if (!runs[q]) close_local_game(local_copy_dir(game, q));
            return say(L"Player " + std::to_wstring(p) + L"'s game did not start: " + widen(err));
        }
        g.local_p[p].started = true;
        log_line("Local co-op: player " + std::to_string(p) + (runs[p] ? "'s game is open already." : "'s game is starting."));
    }
    g.local_on = true;
    g.local_fronted = false;
    g.local_last_keys = 0;
    g.local_away = 0;
    say_keyboard_shared();
    g.running_mode = Mode::Network;
    save_ini();
    set_running_ui(true);
}

// (13.95) What the links say. Three and four players use the lobby's own link, which speaks of Steam: nothing of theirs goes over Steam, so those lines are left out.
bool local_line_ok(const std::string& l) { return !g.local_on || g.local_n == 2 || l.find("Steam") == std::string::npos; }
void drain_local_logs() {
    for (int p = 2; p <= kLocalMax; ++p)
        for (const auto& l : local_engine(p).drain_log()) if (local_line_ok(l)) log_line("Player " + std::to_string(p) + ": " + l);
}

// five times a second, from refresh_status
// (13.200, the owner: "build the shared cutscene screen for splitscreen") All players in the same scene or film: one live picture over all their windows, that of the player whose game began it. Five times a second; the slow look
// (local_tick) has found the games. Not with a screen for each player, and only while one of the games is in front: over anybody's desktop it would be in the way.
void shared_scene_tick(ULONGLONG now) {
    static std::vector<LocalScene> was;
    static int showing = 0;
    static ULONGLONG told_at = 0;
    static int64_t session = 0;
    static bool said = false, sorry = false;
    if (session != g.local_since) session = g.local_since, was.clear(), showing = 0, told_at = 0, said = false;
    int want = 0;
    LocalRect area;
    HWND game = nullptr;
    const size_t n = static_cast<size_t>(g.local_n);
    bool possible = g.local_on && local_share() && (static_cast<LocalLayout>(local_layout_index()) != LocalLayout::Screens || GetSystemMetrics(SM_CMONITORS) < 2);
    const DWORD front = possible ? front_pid() : 0;
    bool in_front = false;
    for (size_t i = 0; possible && i < n; ++i) {
        const auto& p = g.local_p[i + 1];
        possible = p.ready && !p.gone && p.pid != 0;
        in_front = in_front || p.pid == front;
    }
    if (possible && in_front) {
        was.resize(n);
        for (size_t i = 0; i < n; ++i) {
            int64_t for_ms = 0;
            const std::string id = read_local_scene(data_dir_for(local_copy_dir(g.local_game, static_cast<int>(i) + 1)), static_cast<int>(i) + 1, static_cast<int64_t>(std::time(nullptr)), for_ms);
            if (id != was[i].id) was[i] = {id, static_cast<int64_t>(now) - for_ms};
        }
        want = local_scene_to_show(was, showing);
        if (want) {
            area = around(local_rects(static_cast<LocalLayout>(local_layout_index()), screen_rects(true), g.local_n));
            game = local_game_window(g.local_p[want].pid);
            if (!show_shared_picture(game, area, shared_picture(area))) {
                if (!sorry) log_line("Local co-op: Windows could not show one picture for the cutscene here. Each player keeps their own.");
                sorry = true, want = 0;
            }
        }
    }
    if (!want && showing) hide_shared_picture();
    if (want && !said) said = true, log_line("Local co-op: a cutscene everybody is in is shown as one picture (this one: player " + std::to_string(want) + "'s).");
    if (want != showing || (want && now - told_at >= 1000)) {
        told_at = now;
        for (size_t i = 1; i <= n && !g.local_game.empty(); ++i) write_local_show(data_dir_for(local_copy_dir(g.local_game, static_cast<int>(i))), want, static_cast<int64_t>(std::time(nullptr)));
    }
    showing = want;
}
// (13.211, 2 Jan, the owner: "When a player loads a manual save instead of continue, the other player automatically gets loaded in the continue save instead") When each copy's saves were made, for its script: the others load
// their own save of the same moment (CFG.couch). Only when something changed.
void write_local_labels() {
    static std::array<std::string, 8> last;
    for (int p = 1; p <= g.local_n && p < static_cast<int>(last.size()); ++p) {
        const fs::path dir = fs::path(get_text(g.savedir)).parent_path() / local_save_name(p);
        std::error_code ec;
        if (!fs::is_directory(dir, ec)) continue;
        std::string now = dir.u8string();
        for (const auto& r : save_rows(dir)) now += ";" + std::to_string(r.slot) + "=" + std::to_string(r.when.time_since_epoch().count());
        if (now == last[static_cast<size_t>(p)]) continue;
        const fs::path data = data_dir_for(local_copy_dir(g.local_game, p));
        if (write_coop_labels(data, dir, CoopManifest(data / "re7mp_coop_saves.json"))) last[static_cast<size_t>(p)] = now;
    }
}
void local_tick() {
    static ULONGLONG pads_at = 0, slow_at = 0, flag_at = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - pads_at >= 400 && g.page == 1 && local_selected()) {
        pads_at = now;
        show_local_pads(false);
    }
    shared_scene_tick(now);  // (13.200)
    if (!g.local_on) return;
    drain_local_logs();
    write_local_flags(true);
    if (now - slow_at < 1000) return;
    slow_at = now;
    if (now - flag_at >= 5000) {
        flag_at = now;
        write_local_flags();
        write_local_labels();  // (13.211)
        for (int p = 1; p <= g.local_n; ++p) refresh_local_options(g.local_game, p);
        apply_local_characters(true);  // (13.199)
    }
    const auto layout = static_cast<LocalLayout>(local_layout_index());
    const auto rects = local_rects(layout, screen_rects(true), g.local_n);
    int running = 0, placed = 0;
    const DWORD front = front_pid();
    const std::vector<std::string> holds(g_local_want, g_local_want + g.local_n);
    const bool keys = std::find(holds.begin(), holds.end(), kKeyboardId) != holds.end();  // somebody has the keyboard and mouse
    int in_front = 0;  // whose game is in front
    bool game_in_front = false;
    for (int p = 2; p <= g.local_n; ++p) {  // (13.95)
        auto& me = g.local_p[p];
        if (!me.waits) continue;
        const auto& before = g.local_p[p - 1];
        const int64_t t = static_cast<int64_t>(std::time(nullptr));
        if (!before.ready && !before.gone && t - before.at < 40) break;
        me.waits = false;
        me.started = true;
        me.at = t;
        std::string err;
        me.gone = !start_local_game(local_copy_dir(g.local_game, p), err);
        log_line("Local co-op: player " + std::to_string(p) + (me.gone ? "'s game did not start: " + err : "'s game is starting."));
        break;
    }
    for (int p = 1; p <= g.local_n; ++p) {
        auto& me = g.local_p[p];
        if (!me.started || me.gone) continue;
        const fs::path dir = local_copy_dir(g.local_game, p);
        const DWORD pid = local_game_pid(dir);
        me.pid = pid;  // (13.200)
        if (pid == 0) {
            if (static_cast<int64_t>(std::time(nullptr)) - me.at > 5) {
                me.gone = true;
                log_line("Local co-op: player " + std::to_string(p) + "'s game was closed.");
            }
            continue;
        }
        ++running;
        if (!me.ready) {  // its window is left alone until its script runs: touching it earlier has frozen the game
            const std::string word = local_ready(data_dir_for(dir), p, g.local_since);
            if (word.empty()) continue;
            if (word != "ok") {
                log_line("Local co-op: player " + std::to_string(p) + "'s game did not take its own save folder (" + word + "): it is closed, so no other save is written over. Press Stop, then Start again.");
                close_local_game(dir);
                me.gone = true;
                continue;
            }
            me.ready = true;
            log_line("Local co-op: player " + std::to_string(p) + "'s game is ready, with its own saves.");
        }
        if (static_cast<size_t>(p) <= rects.size() && place_local_game(pid, rects[static_cast<size_t>(p - 1)], keys && holds[static_cast<size_t>(p - 1)] != kKeyboardId)) ++me.placed;
        if (pid == front) game_in_front = true, in_front = p;
    }
    // Steam hands controllers to RE7 only while a window of RE7 is in front (24 Dec: with another window in front neither game saw a button; with either game in front both did).
    // So one is put there when all are in place: the keyboard player's, who needs it, else player 1's. After that the players' own clicks decide.
    for (int p = 1; p <= g.local_n; ++p) placed += g.local_p[p].placed > 0 && !g.local_p[p].gone ? 1 : 0;
    if (running == 0 || placed < running) return;
    if (!g.local_fronted) {
        g.local_fronted = true;
        const int first = keyboard_game_to_front(holds, -1, 0);
        front_local_game(local_game_pid(local_copy_dir(g.local_game, first > 0 ? first : 1)));
        return;
    }
    // (13.92) the keyboard only reaches the game in front: a controller player's does not stay there. (13.120) Players who share the keyboard change over themselves
    if (in_front && holds[static_cast<size_t>(in_front - 1)] == kKeyboardId) g.local_last_keys = in_front;
    if (const int back = keyboard_game_to_front(holds, in_front, g.local_last_keys)) {
        const DWORD theirs = local_game_pid(local_copy_dir(g.local_game, back));
        if (theirs != 0 && theirs != front) front_local_game(theirs);
    }
    g.local_away = game_in_front ? 0 : g.local_away + 1;
    if (g.local_away == 5) log_line("Local co-op: no game is in front, so the controllers do nothing. Click one of the games (any of them works for all players).");
}

void stop_local() {
    if (!g.local_on) return;
    g.local_on = false;
    const int players = g.local_n;
    for (int p = kLocalMax; p >= 2; --p) local_engine(p).stop();
    drain_local_logs();
    bool open = false;
    for (int p = 1; p <= players; ++p) open = open || local_game_pid(local_copy_dir(g.local_game, p)) != 0;
    if (open && MessageBoxW(g.hwnd, L"The link between the games has stopped.\n\nClose the games too? Anything since the last save is lost.", L"Local / split screen", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
        for (int p = 1; p <= players; ++p) close_local_game(local_copy_dir(g.local_game, p));
}

void apply_all_for_game() {  // what the script reads as RE7 starts (13.155: again when the lobby starts the game, it may have been changed there)
    apply_story_sync(true); // 9.33: ...and whether story sync is on
    apply_enemy_sync(true); // 10.19: ...and whether enemy and Molded sync is on
    apply_health_bars(true); // 12.4: ...and whether the health bars above enemies are on
    apply_speedrun(true);   // (13.9994)
    apply_boss_bar(true);   // 12.176: ...and the boss bar at the top of the screen
    apply_death_options(true); // (12.31) ...and what happens when a player dies
    apply_balance(true);    // (13.23) ...and the balancing
    apply_channel(true);    // (10.24) ...and which channel and build this exe is (the script says it in its panel and the debug file)
}
void start_from_lobby() {  // (13.155)
    if (!g_lobby_first) return;
    g_lobby_first = g_re7_seen = g_re7_hooked = false;  // (13.156) (not "Start RE7" again before Steam had time to start it)
    if (!g_demo) {
        apply_character(true);
        apply_all_for_game();
        save_ini();
        run_game_through_steam();
    }
    update_enabled();
}
void do_start(bool meet) {
    g_id_typed_at = 0;
    if (g_demo) {  // (13.108)
        g_lobby_first = meet || GetPrivateProfileIntW(L"re7mp", L"demo_lobby", 0, ini_path().c_str()) != 0;  // (only to look at)
        g_demo_since = GetTickCount64();
        set_running_ui(true);
        return;
    }
    g.kicked_told = false;  // (13.24)
    g.shown_host = 0;
    if (g_installing) return;
    fs::path game;
    if (!game_dir_ok(game)) {
        show_page(4);  // (13.15)
        MessageBoxW(g.hwnd, L"Pick your RE7 folder first (Detect or Browse, on the settings page).", L"Molded Together Launcher", MB_ICONINFORMATION);
        return;
    }
    look_for_seed(false);  // (13.55) only does something when the folder was changed since the last look
    if (seed_job_running()) {  // (13.55) the game must not read a seed that is being written
        MessageBoxW(g.hwnd, L"A BioRand seed is being checked or put in: try again in a few seconds.", L"Molded Together Launcher", MB_ICONINFORMATION);
        return;
    }
    if (!seed_ready(game)) return;  // (13.60)
    if (!keep_mod_current(game, KeepWhen::Start)) {  // (13.14) an old script with a new launcher is never started
        log_line("Not started: the mod in your RE7 folder could not be updated.");
        return;
    }
    if (!other_mods_ok(game, true)) {  // (13.999994)
        log_line("Not started: another co-op mod is in your RE7 folder.");
        return;
    }
    if (!network_mode_selected() && !offer_friend(game)) {  // (12.157) that mode is nothing without its add-on
        log_line("Not started: Ethan's friend is not installed.");
        return;
    }
    if (network_mode_selected() && local_selected()) {  // (13.91)
        do_local_start(game);
        return;
    }
    const long port = kFixedPort;  // (12.31) the host listens on 27015 and a joiner connects to it (an "ip:port" typed by hand still wins on the joining side)
    {
        std::lock_guard<std::mutex> lk(g_friends.mu);
        if (g_friends.busy) {
            MessageBoxW(g.hwnd, L"Still reading your Steam friends list: try again in a few seconds.", L"Molded Together Launcher", MB_ICONINFORMATION);
            return;
        }
    }
    fix_save_dir_for_active_account();  // Steam may have switched accounts since this window opened
    Config cfg;
    cfg.data_dir = data_dir_for(game);
    cfg.listen_port = static_cast<uint16_t>(port);
    cfg.mode = network_mode_selected() ? Mode::Network : Mode::Loopback;
    if (g.steam_name.empty()) g.steam_name = steam_persona_now();
    cfg.name = my_name();
    if (creators_name(cfg.name) && g_card.creator != kPassCreator) log_line("Your name is (nearly) that of the mod's creator. The others see you as \"Player\"; with another name they see yours.");  // (13.134)
    cfg.build = exe_build();  // (13.9998)
    cfg.transport = selected_transport();
    cfg.bot_mode = BotMode::Follow;  // (10.26) it starts out following you; the script's F5 key switches follow / stay in the game
    cfg.bot_character = friend_look_key();  // 10.5: what Ethan's friend looks like
    cfg.save_sync = !get_text(g.savedir).empty();  // (12.158) always: the copy of the single-player folder
    cfg.save_dir = fs::path(get_text(g.savedir));
    if (cfg.mode == Mode::Network && steam_selected()) {   // (10.10) over Steam's relay: the other player's Steam ID, no port
        uint64_t theirs = 0;
        std::string why;
        cfg.lobby4 = lobby4_on();  // (13.24)
        std::wstring box = get_text(g.steam_id);
        box.erase(0, box.find_first_not_of(L" \t"));
        const bool open_lobby = cfg.lobby4 && box.empty();  // (13.24) no friend entered: open a lobby for up to 3 friends
        if (!open_lobby && !parse_steam_id_text(narrow(get_text(g.steam_id)), theirs, &why)) {
            const std::wstring msg = L"Enter your friend's Steam ID (17 digits), or paste their invite line, or use \"Pick a friend...\".\n\n(" + widen(why) + L")";
            MessageBoxW(g.hwnd, msg.c_str(), L"Molded Together Launcher", MB_ICONINFORMATION);
            return;
        }
        const uint64_t me = my_steam_id();
        if (me == 0) {
            if (!g_steam_account_how.empty()) log_line("Steam: " + g_steam_account_how);  // (12.68) what was looked at, for a bug report
            MessageBoxW(g.hwnd, L"Steam does not seem to be running (or nobody is signed in). Start Steam, then press Start again.", L"Molded Together Launcher", MB_ICONINFORMATION);
            return;
        }
        if (!open_lobby && me == theirs) {
            MessageBoxW(g.hwnd, L"That is your own Steam ID: enter your friend's.", L"Molded Together Launcher", MB_ICONINFORMATION);
            return;
        }
        cfg.peer_steam_id = theirs;  // (13.24: 0 when opening a lobby)
        cfg.transport = (open_lobby || steam_i_host(me, theirs)) ? Transport::SteamHost : Transport::SteamJoin;  // the lower Steam ID hosts (the engine checks it again with Steam's own answer)
        const auto dirs = steam_dll_dirs();
        const int app = steam_app_id();
        cfg.steam_api = [dirs, app] { return make_steam_api_dynamic(dirs, app); };
        save_ini();
    } else if (cfg.mode == Mode::Network) {
        const std::wstring peer_text = get_text(g.peer);
        cfg.ip_lobby = true;  // (13.9996) up to 4
        bool ok = true;
        if (cfg.transport == Transport::TcpHost) {  // the optional "Allow only" list: empty = anyone may join
            for (size_t b = 0; b < peer_text.size() && ok;) {
                const size_t e = std::min(peer_text.find_first_of(L" ,;\t", b), peer_text.size());
                if (e > b) {
                    Config one;
                    ok = parse_peer(peer_text.substr(b, e - b), one);
                    if (ok) cfg.ip_allow.push_back(one.peer_host);
                }
                b = e + 1;
            }
        } else {
            ok = parse_peer(peer_text, cfg);
        }
        if (!ok) {
            MessageBoxW(g.hwnd, L"Enter the host's IP address, for example 26.12.34.56 (the connection always uses port 27015).",
                        L"Molded Together Launcher", MB_ICONINFORMATION);
            return;
        }
    }

    if (cfg.mode == Mode::Network) apply_character(true);  // 9.31: the file the script reads says what "Play as" shows (10.5: in Ethan's friend mode the drop-down is the friend's look, not yours)
    apply_all_for_game();

    if (!choose_coop_folder(game, cfg)) {  // (12.158; 13.9994: always)
        log_line("Not started.");
        return;
    }

    std::string err;
    g.engine.set_hours(my_re7_minutes());  // (13.88)
    g.engine.set_trophies(my_trophies());  // (13.185)
    cfg.beat = &g_watch.engine;  // (13.103)
    if (!re7_running_for_steam()) keep_framework_log(game);  // (13.103) before RE7 throws it away
    if (!g_one_game.take(L"game", game)) {  // (13.136)
        log_line("Not started: another launcher is running a session with this RE7 folder.");
        MessageBoxW(g.hwnd, L"Another launcher is already running a session with this RE7 folder. Press Stop there, or close it, then start here.", L"Molded Together Launcher", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!g.engine.start(cfg, err)) {
        g_one_game.free();
        const std::wstring msg = L"Could not start: " + widen(err);
        MessageBoxW(g.hwnd, msg.c_str(), L"Molded Together Launcher", MB_ICONERROR);
        return;
    }
    g.running_mode = cfg.mode;
    save_ini();
    g_lobby_first = meet && launch_wanted_now() && !own_re7_open();  // (13.155)
    g_re7_seen = g_re7_hooked = false;
    set_running_ui(true);
    if (g_lobby_first) log_line("You are in the lobby. RE7 has not been started: press \"Start RE7\" when everybody is here.");
    else run_game_through_steam();  // (12.31, 16:33) "make the start button run the game on steam"
}

void do_stop() {
    if (g_demo) return set_running_ui(false);  // (13.108)
    voice_end();  // (13.207)
    g.engine.stop();
    stop_local();  // (13.91)
    for (const auto& l : g.engine.drain_log()) if (local_line_ok(l)) log_line(l);
    set_running_ui(false);
    log_line("Stopped.");
}

// ---------------------------------------------------------------- updates and REFramework
// Network work runs on short-lived threads and reports through `upd`; the GUI's 200 ms timer shows it (refresh_updates).

struct Updates {
    std::mutex mu;
    enum class Phase { Idle, Checking, UpToDate, Available, Downloading, Ready, Failed } phase = Phase::Idle;
    std::string status = "Not checked yet.";
    BarView bar;                   // (13.66) while something is downloaded; no text = no bar
    ReleaseInfo release;
    UpdatePackage pkg;             // the downloaded program and its script, waiting to be swapped in
    std::deque<std::string> log;   // lines for the log box (it can only be written from the GUI thread)
    bool include_prerelease = false;  // re7mp.ini: include_prerelease=1 (playtesters who were given that option)
    bool refw_dll_only = false;       // re7mp.ini: reframework_files=dll
    bool refw_busy = false;           // an install is running
    bool refw_state_busy = false;     // the folder is being looked at
    bool refw_known = false;
    RefwState refw_state;
    std::wstring refw_for;            // the folder refw_state describes
    std::string refw_progress;
    // (10.24) the alpha channel (the setting itself is g_alpha)
    bool auto_download = false;       // the player said yes in the alpha window: download as soon as the running check has found the build
    bool back_to_stable = false;      // the running check is the one for leaving the alpha: the newest normal release counts whatever its number
    enum class Peek { Idle, Looking, Done } peek = Peek::Idle;  // the look at the newest alpha build that the "join" window needs
    UpdateCheck peeked;
    // (13.136) what the last look that worked has found, kept while a new one runs or fails: for bug reports
    bool known = false;
    std::string newest;               // "" = this one is the newest
    uint64_t known_at = 0;            // GetTickCount64
    std::string peek_status;          // what the status row said before the look (it says "Looking..." meanwhile)
};
Updates upd;

void set_download_bar(const BarView& v) {
    std::lock_guard<std::mutex> lk(upd.mu);
    if (upd.phase != Updates::Phase::Downloading && upd.phase != Updates::Phase::Ready) upd.bar = v;
}

std::string user_agent() { return std::string("re7mp/") + kReleaseVersion; }
bool setting_refw_dll_only() { return upd.refw_dll_only; }
void note_install_done() {  // so the REFramework row looks at the folder again
    std::lock_guard<std::mutex> lk(upd.mu);
    upd.refw_for.clear();
}

// "v0.11 alpha 3" or "version 0.11": what the status row and the log call a release.
std::string update_name(const ReleaseInfo& r) { return r.alpha ? release_label(r) : "version " + r.version; }

// (10.24) back_to_stable: leaving the alpha: the newest NORMAL release is wanted, whatever its number (this build is an alpha of the same release).
// auto_download: the player already said yes in a window (join / leave): the download starts as soon as this check has found the release.
// On the alpha channel (g_alpha.on) the check looks for alpha builds at the alpha source instead.
void start_update_check(bool back_to_stable = false, bool auto_download = false) {
    const bool alpha = g_alpha.on && !back_to_stable;
    const std::string repo = g_alpha.repo;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        if (upd.phase == Updates::Phase::Checking || upd.phase == Updates::Phase::Downloading ||
            upd.phase == Updates::Phase::Ready || upd.peek == Updates::Peek::Looking) {
            return;
        }
        upd.phase = Updates::Phase::Checking;
        upd.back_to_stable = back_to_stable;
        upd.auto_download = auto_download;
        upd.status = alpha ? "Checking for alpha builds..." : "Checking for updates...";
    }
    const bool pre = upd.include_prerelease;
    const int my_alpha = exe_alpha();
    const std::string my_name = exe_name();
    std::thread([pre, alpha, back_to_stable, repo, my_alpha, my_name] {
        auto http = make_winhttp_client(user_agent());
        const UpdateCheck c = alpha ? check_alpha(*http, repo, kReleaseVersion, my_alpha)
                                    : (back_to_stable ? check_back_to_stable(*http, pre) : check_for_update(*http, kReleaseVersion, pre, my_alpha));
        std::lock_guard<std::mutex> lk(upd.mu);
        upd.release = c.release;
        bool news = true;  // (13.136) it looks after every session now: the same update is written into the log once
        if (c.state != UpdateCheck::State::Failed && !back_to_stable) {
            const std::string newest = c.state == UpdateCheck::State::Available ? update_name(c.release) : std::string();
            news = newest != upd.newest || upd.auto_download;
            upd.newest = newest;
            upd.known = true;
            upd.known_at = GetTickCount64();
        }
        if (c.state == UpdateCheck::State::Available) {
            upd.phase = Updates::Phase::Available;
            if (alpha) {  // (10.26) the newest of the alpha and normal releases; c.message says which and what this exe is ("v0.12 alpha 3 is available (you have v0.11).")
                upd.status = c.message;
                if (news) upd.log.push_back(c.message +
                                  (upd.auto_download ? std::string(" Downloading it now.") : std::string(" Click the button in the Updates row to install it.")));
            } else if (back_to_stable) {
                upd.status = "The newest normal release is version " + c.release.version + ".";
            } else {
                upd.status = "Version " + c.release.version + " is available (you have " + my_name + ").";
                if (news) upd.log.push_back("Update available: version " + c.release.version + ". Click the button in the Updates row to install it.");
            }
        } else if (c.state == UpdateCheck::State::UpToDate) {
            upd.phase = Updates::Phase::UpToDate;
            upd.status = "Up to date (" + my_name + ").";
            upd.auto_download = false;
        } else {
            upd.phase = Updates::Phase::Failed;
            upd.status = c.message;
            upd.log.push_back(c.message);
            upd.auto_download = false;
        }
    }).detach();
}

// (13.136) the window of a bug report says whether this launcher is the newest; it looks again when the last look is older than ten minutes (never with the box in Updates off)
VersionWord my_version_word() {
    std::lock_guard<std::mutex> lk(upd.mu);
    return version_word(upd.known, upd.phase == Updates::Phase::Checking, upd.newest, exe_name());
}
void look_for_update_for_report() {
    if (g_demo || IsDlgButtonChecked(g.hwnd, IDC_UPD_AUTO) != BST_CHECKED) return;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        if (upd.known && GetTickCount64() - upd.known_at < 600000) return;
    }
    start_update_check();
}

void start_update_download() {
    ReleaseInfo rel;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        if (upd.phase != Updates::Phase::Available) return;
        upd.phase = Updates::Phase::Downloading;
        upd.status = "Downloading " + update_name(upd.release) + "...";
        upd.bar = bar_moving(upd.status);
        rel = upd.release;
    }
    std::thread([rel] {
        auto http = make_winhttp_client(user_agent());
        UpdatePackage pkg;
        std::string err;
        DownloadBar bar("Downloading " + update_name(rel));  // (13.66)
        const bool ok = fetch_update_package(*http, rel, pkg, err, [&bar](uint64_t got, uint64_t total) {
            if (!bar.step(got, total, std::chrono::steady_clock::now())) return;
            std::lock_guard<std::mutex> lk(upd.mu);
            upd.bar = bar.view();  // (the window's timer shows it)
            upd.status = total != 0 ? "Downloading... " + std::to_string(got * 100 / total) + "%"
                                    : "Downloading... " + std::to_string(got / 1024) + " KB";
        });
        std::lock_guard<std::mutex> lk(upd.mu);
        if (ok) {
            upd.pkg = std::move(pkg);
            upd.phase = Updates::Phase::Ready;
            upd.status = "Downloaded. Restarting...";
            upd.bar = bar_moving("Restarting...");
        } else {
            upd.phase = Updates::Phase::Failed;
            upd.bar = BarView{};
            upd.status = "Update failed: " + err;
            upd.log.push_back("Update failed: " + err);
            upd.log.push_back(std::string("You can download it yourself from ") + kReleasesPage);
        }
    }).detach();
}

// On the GUI thread, once the download is ready: swap the program, start the new one, close this one.
void apply_update() {
    if (g_installing) return;  // (13.14) an install is still writing the game folder: the timer comes back here when it is done
    if (seed_job_writes()) return;  // (13.66) the same for a seed: the old one may be out already and the new one not in yet
    UpdatePackage pkg;
    std::string version;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        pkg = std::move(upd.pkg);
        version = update_name(upd.release);
        upd.phase = Updates::Phase::Idle;  // so this runs once
    }
    if (g.ui_running) do_stop();
    wchar_t buf[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])));
    const fs::path me(std::wstring(buf, n));
    // 9.45: the program is swapped and the script that came with it is installed into the game folder in the same step.
    fs::path game;
    if (!game_dir_ok(game)) game.clear();
    const UpdateApply applied = apply_update_package(me, pkg, game);
    if (!applied.ok) {
        std::lock_guard<std::mutex> lk(upd.mu);
        upd.phase = Updates::Phase::Failed;
        upd.bar = BarView{};
        upd.status = "Update failed: " + applied.err;
        upd.log.push_back("Update failed: " + applied.err);
        upd.log.push_back(std::string("You can download it yourself from ") + kReleasesPage);
        return;
    }
    for (const auto& l : applied.lines) log_line(l);
    log_line("Updated to " + version + ". Restarting...");
    save_ini();  // so the new program starts with the same settings
    const HINSTANCE r = ShellExecuteW(g.hwnd, L"open", me.wstring().c_str(), L"--updated", me.parent_path().wstring().c_str(), SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) {
        MessageBoxW(g.hwnd, L"The launcher was updated. Please start it again.", L"Molded Together Launcher", MB_ICONINFORMATION);
    }
    DestroyWindow(g.hwnd);
}

void set_button_text(int slot, HWND h, const std::wstring& text) {
    if (g.shown[slot] == text) return;
    g.shown[slot] = text;
    SetWindowTextW(h, text.c_str());
}

// (10.24) Joins or leaves the alpha channel: remembers it (re7mp.ini), tells the script (re7mp_channel.json) and the log. Nothing is downloaded here.
void set_alpha(bool on) {
    g_alpha.on = on;
    if (!on && IsDlgButtonChecked(g.hwnd, IDC_TR_LOCAL) == BST_CHECKED) CheckRadioButton(g.hwnd, IDC_TR_HOST, IDC_TR_LOCAL, IDC_TR_HOST);  // (13.91) the switch goes with the alpha
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        if (upd.phase != Updates::Phase::Checking && upd.phase != Updates::Phase::Downloading && upd.phase != Updates::Phase::Ready) {
            upd.phase = Updates::Phase::Idle;  // what the last check found belongs to the other channel
        }
        upd.back_to_stable = false;
        upd.known = false;  // (13.136)
        upd.newest.clear();
        upd.status = on ? "Alpha channel: on (" + exe_name() + ", build " + exe_build() + ")." : "Not checked yet.";
    }
    save_ini();
    apply_channel(true);
    log_line(on ? "Alpha channel: ON. \"Check now\" looks for alpha builds at github.com/" + g_alpha.repo + " from now on."
                : "Alpha channel: off. \"Check now\" looks at the normal releases again.");
}

// (10.24) The window that asks whether to join, with what has changed in the newest alpha build and the warning. `c` is what the look at the alpha
// source found. Yes: join, and download the build when it is newer than this exe. Nothing changes unless the player says yes.
void show_alpha_window(const UpdateCheck& c) {
    if (c.state == UpdateCheck::State::Failed) {
        log_line(c.message);
        const std::wstring m = widen(c.message) + L"\n\nNothing was changed.";
        MessageBoxW(g.hwnd, m.c_str(), L"Molded Together Launcher - the alpha", MB_OK | MB_ICONWARNING);
        return;
    }
    const std::wstring q = widen(alpha_join_text(g_alpha.repo, c.release, kReleaseVersion, exe_alpha()));
    if (MessageBoxW(g.hwnd, q.c_str(), L"Molded Together Launcher - join the alpha?", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
        log_line("The alpha: you stayed on the normal releases.");
        return;
    }
    set_alpha(true);
    if (c.state == UpdateCheck::State::Available) {
        start_update_check(false, true);  // the alpha source is asked again (it is one small request), then the build is downloaded without asking twice
    } else {
        std::lock_guard<std::mutex> lk(upd.mu);
        upd.phase = Updates::Phase::UpToDate;
        upd.status = "Up to date (" + exe_name() + ").";
    }
}

void refresh_updates() {
    std::vector<std::string> lines;
    std::string status;
    BarView bar;  // (13.66)
    Updates::Phase phase;
    Updates::Peek peek;
    std::string version, rel_label;
    bool back = false, go_download = false, peek_done = false;
    UpdateCheck peeked;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        while (!upd.log.empty()) {
            lines.push_back(std::move(upd.log.front()));
            upd.log.pop_front();
        }
        if (upd.peek == Updates::Peek::Done) {  // (10.24) the look at the newest alpha build is over: its window is shown below, outside the lock
            peek_done = true;
            peeked = upd.peeked;
            upd.peek = Updates::Peek::Idle;
            upd.status = upd.peek_status;
        }
        status = upd.status;
        bar = upd.bar;
        phase = upd.phase;
        peek = upd.peek;
        version = upd.release.version;
        rel_label = release_label(upd.release);
        back = upd.back_to_stable;
        if (phase == Updates::Phase::Available && upd.auto_download) {  // (10.24) the player already said yes (join / leave window)
            upd.auto_download = false;
            go_download = true;
        }
    }
    for (const auto& l : lines) log_line(l);

    set_status(6, g.upd_st, widen(status));
    if (g.page == 1) {  // (13.66)
        show_if(IDC_UPD_BAR, bar.bar);
        show_if(IDC_UPD_ST, !bar.bar);
        if (bar.bar) set_bar(IDC_UPD_BAR, bar);
    }
    std::wstring label = L"Check now";
    bool enable = true;
    switch (phase) {
        case Updates::Phase::Available:
            label = back ? L"Back to v" + widen(version) : L"Update to " + widen(rel_label);  // (10.26) "Update to v0.13" / "Update to v0.12 alpha 3"
            break;
        case Updates::Phase::Checking: label = L"Checking..."; enable = false; break;
        case Updates::Phase::Downloading: label = L"Downloading..."; enable = false; break;
        case Updates::Phase::Ready: label = L"Restarting..."; enable = false; break;
        default: break;
    }
    if (peek == Updates::Peek::Looking) {
        label = L"Looking...";
        enable = false;
    }
    set_button_text(7, GetDlgItem(g.hwnd, IDC_UPD_BTN), label);
    EnableWindow(GetDlgItem(g.hwnd, IDC_UPD_BTN), enable);
    // (10.24) the alpha button waits while anything is running, like the update button
    set_button_text(8, GetDlgItem(g.hwnd, IDC_ALPHA_BTN), g_alpha.on ? L"Leave the alpha..." : L"Join the alpha...");
    EnableWindow(GetDlgItem(g.hwnd, IDC_ALPHA_BTN), enable);

    if (go_download) start_update_download();
    if (peek_done) show_alpha_window(peeked);
    if (phase == Updates::Phase::Ready) {
        if (HWND b = GetDlgItem(g.hwnd, IDC_UPD_BAR)) UpdateWindow(b);  // (13.66: "Restarting..." is seen before the window goes)
        apply_update();
    }
}

void on_update_button() {
    Updates::Phase phase;
    ReleaseInfo rel;
    bool back;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        phase = upd.phase;
        rel = upd.release;
        back = upd.back_to_stable;
    }
    if (phase == Updates::Phase::Available) {
        const std::string notes = shorten_notes(rel.notes, 700);
        std::wstring q;
        if (back) {  // (10.24) leaving the alpha
            q = L"The newest normal release is version " + widen(rel.version) + L".\n\nInstall it in place of this build and restart now? Your settings are kept.";
        } else if (rel.alpha) {  // (10.24) an alpha build (10.26: named "v0.12 alpha 3")
            q = widen(release_label(rel)) + L" is available (you have " + widen(exe_name()) + L").\n\nWhat's new:\n" + widen(notes) +
                L"\n\nDownload it and restart now? Your settings are kept. The other player needs the same alpha.";
        } else {
            q = L"Version " + widen(rel.version) + L" is available (you have " + widen(exe_name()) + L").\n\nWhat's new:\n" + widen(notes) +
                L"\n\nDownload it and restart now? Your settings are kept. The other player needs the same version.";
        }
        if (g.ui_running) q += L"\n\nYour session is running: it ends for you, and the other player loses the connection.";  // (13.136)
        if (MessageBoxW(g.hwnd, q.c_str(), L"Molded Together Launcher", MB_YESNO | MB_ICONQUESTION | (g.ui_running ? MB_DEFBUTTON2 : 0)) == IDYES) start_update_download();
    } else if (phase == Updates::Phase::Idle || phase == Updates::Phase::UpToDate || phase == Updates::Phase::Failed) {
        start_update_check();
    }
}

// (13.136) After every session and every time RE7 closes, GitHub is asked for an update, and one that is there is offered: once for each version, with nothing running, and never installed without a yes.
// Called from the window's timer. The box "Check for updates when this opens and after playing" switches it off.
bool re7_process_there();  // (below)
void update_after_session() {
    static UpdateAsk ask;
    static ULONGLONG looked = 0;
    static bool game = false;
    if (g_demo) return;
    const ULONGLONG now = GetTickCount64();
    if (now - looked >= 2000) { looked = now; game = re7_process_there(); }
    const bool look = ask.look(g.ui_running, game, static_cast<int64_t>(now));
    if (IsDlgButtonChecked(g.hwnd, IDC_UPD_AUTO) != BST_CHECKED) return;
    if (look) start_update_check();
    if (!IsWindowEnabled(g.hwnd) || g_installing || g_re8_busy || seed_job_running()) return;  // (another window of ours is open, or something is being installed)
    std::string name;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        if (upd.phase == Updates::Phase::Available && !upd.back_to_stable && !upd.auto_download) name = upd.newest;
    }
    if (ask.ask(name, g.ui_running, game)) on_update_button();
}

// (10.24) The join window needs the notes of the newest alpha build, so the alpha source is looked at first (on a thread, like every network step);
// the timer (refresh_updates) shows the window when the look is over.
void start_alpha_peek() {
    const std::string repo = g_alpha.repo;
    const int my_alpha = exe_alpha();
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        if (upd.peek != Updates::Peek::Idle) return;
        upd.peek = Updates::Peek::Looking;
        upd.peek_status = upd.status;
        upd.status = "Looking up the newest alpha...";
    }
    std::thread([repo, my_alpha] {
        auto http = make_winhttp_client(user_agent());
        const UpdateCheck c = check_alpha(*http, repo, kReleaseVersion, my_alpha);
        std::lock_guard<std::mutex> lk(upd.mu);
        upd.peeked = c;
        upd.peek = Updates::Peek::Done;
    }).detach();
}

// (10.24) "Join the alpha..." / "Leave the alpha...". Nothing is installed or changed unless the player says yes in the window that follows.
void on_alpha_button() {
    bool busy;
    {
        std::lock_guard<std::mutex> lk(upd.mu);
        busy = upd.phase == Updates::Phase::Checking || upd.phase == Updates::Phase::Downloading || upd.phase == Updates::Phase::Ready ||
               upd.peek != Updates::Peek::Idle;
    }
    if (busy) {
        log_line("The alpha: wait for the update that is running to finish first.");
        return;
    }
    if (g_alpha.on) {  // leave: Yes = back to the newest normal release now, No = just stop looking for alpha builds
        const std::wstring q = widen(alpha_leave_text());
        const int a = MessageBoxW(g.hwnd, q.c_str(), L"Molded Together Launcher - leave the alpha?", MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON3);
        if (a == IDCANCEL) return;
        set_alpha(false);
        if (a == IDYES) {
            log_line("Leaving the alpha: looking for the newest normal release to put in place of this build...");
            start_update_check(true, true);
        }
    } else if (g_alpha.repo.empty()) {  // no alpha is linked in this build: the same warning as a preview, nothing is installed
        const std::wstring q = widen(alpha_preview_text());
        MessageBoxW(g.hwnd, q.c_str(), L"Molded Together Launcher - the alpha", MB_OK | MB_ICONINFORMATION);
    } else {
        start_alpha_peek();
    }
}

// (10.25) One of the two "coming later" boxes was clicked (the box has already changed itself). It is saved; when it was just ticked the warning is shown
// ("not implemented yet, we are only preparing"). Nothing else happens: the script, the game and the other player never hear of it.
// (12.41) The VR Reloaded button is shown on the Resident Evil 7 page while the VR support box is ticked, and nowhere else.
void update_vr_link() {
    HWND b = GetDlgItem(g.hwnd, IDC_FUT_VR_LINK);
    if (b == nullptr) return;
    const bool on = g.page == 1 && IsDlgButtonChecked(g.hwnd, IDC_FUT_VR) == BST_CHECKED;
    ShowWindow(b, on ? SW_SHOW : SW_HIDE);
}

void open_vr_reloaded_page() {
    const HINSTANCE r = ShellExecuteW(g.hwnd, L"open", widen(kVrReloadedPage).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    log_line(reinterpret_cast<INT_PTR>(r) > 32 ? std::string("Opened the VR Reloaded page (") + kVrReloadedPage + "): download it there and install it as its page says."
                                                : std::string("Could not open the browser. VR Reloaded is at ") + kVrReloadedPage);
}

// (13.36) The VR support box is the VR add-on's switch: ticked = addons/vr.lua (resource 106) goes into reframework\autorun\re7mp and the window says what it does; unticked = it
// is taken out. While the box is ticked, "Install / update mod" and the launcher's update keep it current and put it back if it is missing (ModFiles::vr_wanted).
bool vr_box_ticked() { return g.hwnd != nullptr && IsDlgButtonChecked(g.hwnd, IDC_FUT_VR) == BST_CHECKED; }

void on_vr_box(bool on) {
    fs::path game;
    if (!game_dir_ok(game)) {
        log_line(on ? "Pick your RE7 folder first: the VR add-on is put into its reframework\\autorun\\re7mp folder once the folder is set (or press \"Install / update mod\")."
                    : "No RE7 folder is set, so there was no VR add-on to take out.");
        return;
    }
    std::vector<std::string> lines;
    const bool ok = on ? install_vr(game, load_resource(kVrResourceId), lines) : remove_vr(game, lines);
    for (const auto& l : lines) log_line(l);
    if (on && ok) {
        const std::wstring text = widen(future_tick_text(FutureFeature::Vr)), title = widen(future_tick_title(FutureFeature::Vr));
        MessageBoxW(g.hwnd, text.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
    }
}

void on_future_box(FutureFeature f) {
    const bool on = vr_box_ticked();
    save_ini();
    update_vr_link();
    log_line(future_log_line(f, on));
    on_vr_box(on);  // (13.36) it installs / removes the VR add-on
}

// ---------------------------------------------------------------- the BioRand 7 page (13.55)
// biorand_seed.hpp does the work; here are the two buttons and a worker thread, so the window never waits for a big ZIP. One job at a time; "Start" waits for it.

constexpr UINT kMsgSeedJob = WM_APP + 40;

struct SeedJob {
    enum What { Look, Read, Install, Remove, Shared } what = Look;  // (13.66) Shared: what came from the host is put in
    fs::path game;
    SeedPack pack;
    InstalledSeed now;
    SeedResult res;
    // (13.66)
    std::shared_ptr<const SeedOffer> offer;  // Shared: what came. After every job: what this PC can give to others, or nothing
    std::string no_offer;
    fs::path folder, found;                  // Shared: where it lies; Look: a seed ZIP in Downloads
};
struct {
    bool busy = false;
    bool looked = false;
    fs::path game;       // the folder `now` is about
    InstalledSeed now;
    std::wstring shown;  // the status text on the page
    std::string doing;   // what the worker is doing, for that text
    bool rechecked = false;  // (13.60) seed_ready() asked for a new look once
    fs::path found;          // (13.66) the newest seed ZIP in Downloads
    std::string no_offer;    // why this seed cannot be given to others
    ULONGLONG game_looked_at = 0;
    bool game_there = false;
    int act = 0, row_act = 0;  // what the two buttons do now (SeedAct)
    bool writes = false;       // the job changes the game folder
    SeedInstallGate gate;      // what the player said yes to, and whether it was put in
} g_seed;

bool seed_job_running() { return g_seed.busy; }
bool seed_job_writes() { return g_seed.busy && g_seed.writes; }

// Is there any re7.exe? (find_running_re7 says no for a game this program may not look into; here "not sure" has to count as running.)
bool re7_process_there() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return true;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    bool there = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !there; ok = Process32NextW(snap, &pe)) there = lstrcmpiW(pe.szExeFile, L"re7.exe") == 0;
    CloseHandle(snap);
    return there;
}
SeedHooks seed_hooks() {
    SeedHooks h;
    h.game_running = re7_process_there;
    return h;
}

// (13.66) What there is to do or to see about seeds between the players, for the BioRand page and the row on the main page: a line or a bar, and one button.
enum SeedAct { kActNone = 0, kActGet, kActCancel, kActTakeOut, kActStop, kActPage, kActReport };
struct SeedNow { BarView view; int act = kActNone; const wchar_t* button = L""; };
SeedNow seed_now(const Status& st, bool one_line) {
    SeedNow n;
    if (g_seed.busy) {
        n.view = bar_moving(g_seed.doing);
        return n;
    }
    if (!st.running) return n;
    if (st.i_am_host) {
        if (st.seed_rows.empty()) return n;
        if (st.seed_sending) { n.act = kActStop; n.button = L"Stop sending"; }
        else if (one_line) { n.act = kActPage; n.button = L"Open BioRand page"; }
        const Status::SeedRow* show = nullptr;  // on one line: who is getting it, else who has not got it yet
        size_t have = 0;
        for (const auto& r : st.seed_rows) {
            if (r.percent >= 0 && (!show || show->percent < 0)) show = &r;
            if (r.text.find("has your seed") != std::string::npos) ++have;
            else if (!show) show = &r;
        }
        if (!one_line) n.view = bar_text(have == st.seed_rows.size() ? "Everybody has your seed. Start a new game." : std::to_string(have) + " of " + std::to_string(st.seed_rows.size()) + " have your seed:");
        else if (!show) n.view = bar_text(st.seed_rows.size() == 1 ? st.seed_rows[0].text : "Everybody has your seed.");
        else n.view = show->percent >= 0 ? BarView{true, show->percent, show->text} : show->moving ? bar_moving(show->text) : bar_text(show->text);
        return n;
    }
    const SeedGetView& v = st.seed_get;
    const std::string host = st.seed_host.empty() ? std::string("The host") : st.seed_host;
    const std::string t = seed_get_text(v, host, note_of(g_seed.now));
    if (v.doing == SeedDoing::Getting || v.doing == SeedDoing::Checking) {
        n.view = v.doing == SeedDoing::Getting && !v.waiting ? bar_of("Getting the seed", v.have, v.total, seed_time_left(v.seconds_left)) : BarView{true, v.percent, t};
        n.act = kActCancel;
        n.button = L"Cancel";
    } else if (v.doing == SeedDoing::WaitGame) {
        n.view = bar_moving(t);
        n.act = kActCancel;
        n.button = L"Cancel";
    } else if (!t.empty()) {
        n.view = bar_text(t);
        const SeedNote mine = note_of(g_seed.now);
        if (v.offer && !(mine.state == "in" && mine.fingerprint == v.offer->fingerprint)) {
            n.act = kActGet;
            n.button = L"Get it and install";
        }
    } else if (st.seed_host_none) {
        n.view = bar_text(host + " plays WITHOUT a seed now, and you have one in. Take it out?");
        n.act = kActTakeOut;
        n.button = L"Take the seed out";
    }
    return n;
}
void show_if(int id, bool on) {
    HWND h = GetDlgItem(g.hwnd, id);
    if (h && (GetWindowLongPtrW(h, GWL_STYLE) & WS_VISIBLE ? true : false) != on) ShowWindow(h, on ? SW_SHOW : SW_HIDE);
}
void set_text_if(int id, const std::wstring& t) {
    HWND h = GetDlgItem(g.hwnd, id);
    if (h && get_text(h) != t) SetWindowTextW(h, t.c_str());
}

void show_seed_status(const Status& st) {
    if (g.page == 1) {  // the row on the main page: people will not look on the other one
        SeedNow n = seed_now(st, true);
        const bool report = !g_bug_row.view.text.empty() && (g_bug_row.view.bar || !n.view.bar);  // a report that is on its way or just ended goes first; a seed has its own page as well
        if (report) {
            n = SeedNow{};
            n.view = g_bug_row.view;
            if (g_bug_row.open) { n.act = kActReport; n.button = L"Open folder"; }
        }
        const bool on = !n.view.text.empty() && st.running;
        g_seed.row_act = on ? n.act : kActNone;
        set_text_if(IDC_ROW_LBL, on ? (report ? L"Report:" : L"BioRand:") : L"Packets:");
        show_if(IDC_ST_PKTS, !on);
        show_if(IDC_ROW_BAR, on);
        show_if(IDC_ROW_BTN, on && n.act != kActNone);
        if (on) {
            set_bar(IDC_ROW_BAR, n.view);
            if (n.act != kActNone) set_text_if(IDC_ROW_BTN, n.button);
        }
    }
    if (g.page != 3) return;
    const SeedNow n = seed_now(st, false);
    g_seed.act = n.act;
    show_if(IDC_BR_ACT, !n.view.text.empty());
    show_if(IDC_BR_ACT_BTN, n.act != kActNone);
    set_bar(IDC_BR_ACT, n.view);
    if (n.act != kActNone) set_text_if(IDC_BR_ACT_BTN, n.button);
    for (int i = 0; i < 3; ++i) {
        const bool on = !g_seed.busy && st.running && st.i_am_host && static_cast<size_t>(i) < st.seed_rows.size();
        show_if(IDC_BR_HOST + i, on);
        if (!on) continue;
        const auto& r = st.seed_rows[static_cast<size_t>(i)];
        set_bar(IDC_BR_HOST + i, r.percent >= 0 ? BarView{true, r.percent, r.text} : r.moving ? bar_moving(r.text) : bar_text(r.text));
    }
    show_if(IDC_BR_FOUND, !g_seed.found.empty() && !g_seed.busy);
    show_if(IDC_BR_USE, !g_seed.found.empty() && !g_seed.busy);
    if (!g_seed.found.empty()) set_text_if(IDC_BR_FOUND, L"Found: " + g_seed.found.filename().wstring() + L". Use it?");
    std::string t = g_seed.looked ? g_seed.now.text : g_seed.busy ? std::string() : std::string("Your RE7 folder is not set yet: open Settings, then press Browse.");
    if (g_seed.looked && g_seed.now.state != SeedState::None) {
        std::string list;
        for (const auto& x : g_seed.now.about.shuffles) list += (list.empty() ? "" : ", ") + x;
        if (!list.empty()) t += "\nIt shuffles: " + list + ".";
        list.clear();
        for (const auto& x : g_seed.now.about.unsupported) list += (list.empty() ? "" : "; ") + x;
        if (!list.empty()) t += "\nNOT SUPPORTED IN CO-OP YET, but this seed uses it: " + list + ".";
        if (!g_seed.no_offer.empty()) t += "\nThe others cannot get this one from you (" + g_seed.no_offer + "): they need the same ZIP.";
    }
    if (st.running && st.seed_rows.empty() && !st.seed_get.offer && !st.seed_text.empty()) t += "\n" + st.seed_text;
    std::wstring w = widen(t);
    const bool busy_changed = IsWindowEnabled(GetDlgItem(g.hwnd, IDC_BR_ADD)) == (g_seed.busy ? TRUE : FALSE);
    if (w == g_seed.shown && !busy_changed) return;
    g_seed.shown = w;
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_BR_STATUS), w.c_str());
    EnableWindow(GetDlgItem(g.hwnd, IDC_BR_ADD), !g_seed.busy);
    EnableWindow(GetDlgItem(g.hwnd, IDC_BR_REMOVE), !g_seed.busy && (g_seed.now.state == SeedState::Ours || g_seed.now.state == SeedState::Broken));
}

fs::path downloads_folder() {
    PWSTR p = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, 0, nullptr, &p))) out = p;
    if (p) CoTaskMemFree(p);
    return out;
}
fs::path seed_stage(const fs::path& game) { return game / "reframework" / "data" / "re7mp_seedget"; }

void run_seed_job(std::unique_ptr<SeedJob> job, const std::string& doing, std::function<void(SeedJob&)> work) {
    g_seed.busy = true;
    g_seed.doing = doing;
    const bool files_change = job->what == SeedJob::Install || job->what == SeedJob::Remove || job->what == SeedJob::Shared;
    g_seed.writes = files_change;
    if (files_change) g.engine.set_seed_offer(nullptr);  // (13.66) nobody is sent files that are about to go
    show_seed_status(g.engine.status());
    const HWND hw = g.hwnd;
    SeedJob* j = job.release();
    std::thread([j, hw, files_change, work = std::move(work)] {
        try {
            if (files_change) Sleep(150);  // (the engine reads a stretch at a time and closes the file again)
            work(*j);
            if (j->what != SeedJob::Read) {  // (13.66) what this PC can give to the others
                auto o = std::make_shared<SeedOffer>();
                j->offer.reset();
                if (j->now.state == SeedState::Ours && offer_of_installed(j->game, *o, j->no_offer)) j->offer = std::move(o);
                j->found = find_seed_zip(downloads_folder(), j->now.seed);
            }
        } catch (const std::exception&) {  // out of memory, or a drive that went away
            j->pack.ok = false;
            j->pack.err = j->res.message = "Something went wrong while reading or writing the files (no memory left, or the drive went away). Press Remove seed if one is shown.";
            j->res.ok = false;
            j->offer.reset();  // (13.66: in a Shared job this is still the HOST'S list; it was handed on as what this PC can give)
            j->no_offer = "it could not be read";
            std::vector<SeedFile>().swap(j->pack.files);
            try {  // (13.60) what was half-way goes, and what is there now is said: "no seed" was told to the other players here, whatever was in the folder
                SeedResult undone;
                if (j->what == SeedJob::Install || j->what == SeedJob::Shared) recover_seed(j->game, seed_hooks(), undone);
                j->res.lines.insert(j->res.lines.end(), undone.lines.begin(), undone.lines.end());
                j->now = installed_seed(j->game, false);
            } catch (const std::exception&) {
            }
        }
        if (!PostMessageW(hw, kMsgSeedJob, 0, reinterpret_cast<LPARAM>(j))) delete j;
    }).detach();
}

// Which seed is in the folder? After the start, when the folder changed, when the page is opened. A seed that was cut off half-way is taken out again first.
void look_for_seed(bool again) {
    fs::path game;
    if (g_seed.busy || !game_dir_ok(game)) return;
    if (!again && g_seed.looked && g_seed.game == game) return;
    auto job = std::make_unique<SeedJob>();
    job->game = game;
    const bool first = !g_seed.looked;  // (13.66) after the start: a download that was given up days ago can be 1.5 GB
    run_seed_job(std::move(job), "Looking...", [first](SeedJob& j) {
        if (first) clear_seed_stage(seed_stage(j.game), std::chrono::hours(72));
        recover_seed(j.game, seed_hooks(), j.res);
        j.now = installed_seed(j.game, true);
    });
}

// (13.60) Start: is what was looked at still what is in the folder, and is it whole? A seed can be put in or taken out by hand, or by a second copy of this launcher, while this one is open, and
// with half a seed the game runs with changed items and without the scripts that belong to them. False = do not start now (the player was told why).
bool seed_ready(const fs::path& game) {
    if (!g_seed.looked || g_seed.game != game) return true;
    const InstalledSeed now = installed_seed(game, false);
    if ((now.state != g_seed.now.state || now.seed != g_seed.now.seed || now.foreign_pak != g_seed.now.foreign_pak) && !g_seed.rechecked) {
        g_seed.rechecked = true;  // (once: whatever the new look finds, the next press goes on)
        look_for_seed(true);
        MessageBoxW(g.hwnd, L"The BioRand files in your RE7 folder changed since they were looked at. They are being checked: press Start again in a few seconds.", L"BioRand 7", MB_ICONINFORMATION);
        return false;
    }
    g_seed.rechecked = false;
    if (now.state != SeedState::Broken) return true;
    const std::wstring q = widen(now.text + "\n\nStart anyway? The game may have missing items, or not start at all.");
    if (MessageBoxW(g.hwnd, q.c_str(), L"BioRand 7", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) return true;
    show_page(3);
    return false;
}

void read_seed_job(const fs::path& game, const fs::path& zip);

// The question before a seed is put in the folder can wait for a player: not while RE7 runs.
bool seed_may_add(fs::path& game) {
    if (g_seed.busy) return false;
    if (!game_dir_ok(game)) {
        show_page(4);
        MessageBoxW(g.hwnd, L"Pick your RE7 folder first (Detect or Browse, on the settings page).", L"Molded Together Launcher", MB_ICONINFORMATION);
        return false;
    }
    if (re7_process_there()) {
        MessageBoxW(g.hwnd, L"Close Resident Evil 7 first: a seed can only be put in while the game is closed.", L"BioRand 7", MB_ICONINFORMATION);
        return false;
    }
    return true;
}

void on_seed_add() {
    fs::path game;
    if (!seed_may_add(game)) return;
    fs::path zip;
    IFileOpenDialog* dlg = nullptr;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) {
        const COMDLG_FILTERSPEC types[] = {{L"BioRand seed (ZIP)", L"*.zip"}};
        dlg->SetFileTypes(1, types);
        dlg->SetTitle(L"Pick the seed ZIP you downloaded from BioRand (the one called \"Patch\")");
        IShellItem* item = nullptr;
        PWSTR path = nullptr;
        if (SUCCEEDED(dlg->Show(g.hwnd)) && SUCCEEDED(dlg->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) zip = path;
        if (path) CoTaskMemFree(path);
        if (item) item->Release();
        dlg->Release();
    } else {
        log_line("BioRand: Windows could not open its file window.");
    }
    if (SUCCEEDED(com)) CoUninitialize();
    if (!zip.empty()) read_seed_job(game, zip);
}
// (13.66) "Use it": the ZIP that was found in Downloads. And a ZIP dropped onto the window.
void on_seed_found() {
    fs::path game;
    if (!g_seed.found.empty() && seed_may_add(game)) read_seed_job(game, g_seed.found);
}
void on_seed_drop(HDROP drop) {
    wchar_t name[MAX_PATH * 4] = L"";
    const UINT n = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    const UINT got = n == 1 ? DragQueryFileW(drop, 0, name, static_cast<UINT>(sizeof(name) / sizeof(name[0]))) : 0;
    DragFinish(drop);
    if (g.page != 3) return;  // (only on the BioRand page: elsewhere it would be a surprise)
    const fs::path zip(name);
    if (got == 0 || lstrcmpiW(zip.extension().c_str(), L".zip") != 0) {
        MessageBoxW(g.hwnd, L"Drop one ZIP here: the \"Patch\" ZIP you downloaded from BioRand.", L"BioRand 7", MB_ICONINFORMATION);
        return;
    }
    fs::path game;
    if (seed_may_add(game)) read_seed_job(game, zip);
}

void read_seed_job(const fs::path& game, const fs::path& zip) {
    auto job = std::make_unique<SeedJob>();
    job->what = SeedJob::Read;
    job->game = game;
    run_seed_job(std::move(job), "Checking the ZIP...", [zip](SeedJob& j) {
        std::error_code ec;
        const auto size = fs::file_size(zip, ec);
        if (ec || size > 1024ull * 1024 * 1024) {
            j.pack.err = ec ? "That file could not be read." : "That file is far too big to be a seed.";
            return;
        }
        std::ifstream f(zip, std::ios::binary);
        std::vector<uint8_t> data(static_cast<size_t>(size));
        if (!data.empty()) f.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!f) {
            j.pack.err = "That file could not be read.";
            return;
        }
        j.pack = read_seed_zip(data);
        j.now = installed_seed(j.game, false);
    });
}

// (13.66) The hosts a seed was taken from before (re7mp.ini, their Steam IDs): the first time, "No" is the answer that is ready. Over TCP there is no ID, so it is always the first time.
bool seed_host_known(uint64_t id, bool remember) {
    if (id == 0) return false;
    wchar_t buf[2048] = L"";
    GetPrivateProfileStringW(L"re7mp", L"seed_hosts", L"", buf, 2048, ini_path().c_str());
    std::wstring all(buf);
    const std::wstring me = std::to_wstring(id) + L";";
    if (all.find(me) != std::wstring::npos) return true;
    if (remember) {
        if (all.size() > 1500) all.clear();
        WritePrivateProfileStringW(L"re7mp", L"seed_hosts", (all + me).c_str(), ini_path().c_str());
    }
    return false;
}

void on_seed_remove();
// (13.66) The one button beside the line about the others' seed.
void on_seed_act(int act) {
    const Status st = g.engine.status();
    fs::path game;
    if (act == kActCancel) g.engine.seed_get_doing(SeedDoing::Cancelled);
    if (act == kActStop) g.engine.seed_send_stop();
    if (act == kActPage) show_page(3);
    if (act == kActReport) show_in_folder(g_bug.zip);
    if (act == kActTakeOut) on_seed_remove();
    if (act != kActGet || !st.seed_get.offer || g_seed.busy) return;
    if (!game_dir_ok(game)) {
        show_page(4);
        MessageBoxW(g.hwnd, L"Pick your RE7 folder first (Detect or Browse, on the settings page).", L"Molded Together Launcher", MB_ICONINFORMATION);
        return;
    }
    if (g_seed.now.state == SeedState::ByHand) {
        MessageBoxW(g.hwnd, L"A BioRand seed was put into your RE7 folder by hand or by another program. Take it out the same way first; this launcher only takes out what it put in itself.", L"BioRand 7", MB_ICONINFORMATION);
        return;
    }
    const std::shared_ptr<const SeedOffer> offer = st.seed_get.offer;
    const bool known = seed_host_known(st.host_steam_id, false);
    const bool have = g_seed.now.state == SeedState::Ours || g_seed.now.state == SeedState::Broken;
    const std::wstring q = widen(seed_get_question(*offer, st.seed_host, have, known));
    const bool careful = !known || !seed_scripts_known(*offer);
    if (MessageBoxW(g.hwnd, q.c_str(), L"BioRand 7", MB_YESNO | (careful ? MB_ICONWARNING | MB_DEFBUTTON2 : MB_ICONQUESTION)) != IDYES) return;
    seed_host_known(st.host_steam_id, true);
    g_seed.gate.agree(*offer);
    g.engine.seed_get(*offer, seed_stage(game));  // (only this very list: a host that changed the seed meanwhile has to be asked again)
    log_line("BioRand: getting the seed from " + st.seed_host + ".");
}

// (13.66) What came from the host is put in as soon as RE7 is closed. Called from the window's timer.
void seed_arrived(const Status& st) {
    const SeedDoing d = st.seed_get.doing;
    fs::path game;
    if (g_seed.busy || !st.running || !st.seed_get.offer || (d != SeedDoing::Arrived && d != SeedDoing::WaitGame && d != SeedDoing::Installing) || !game_dir_ok(game)) return;
    const auto game_there = [&] {
        const ULONGLONG t = GetTickCount64();
        if (d == SeedDoing::Arrived || t - g_seed.game_looked_at > 1500) {
            g_seed.game_looked_at = t;
            g_seed.game_there = re7_process_there();
        }
        return g_seed.game_there;
    };
    switch (g_seed.gate.next(st.seed_get, st.i_am_host, game_there)) {
        case SeedInstallGate::SayWait: g.engine.seed_get_doing(SeedDoing::WaitGame); return;
        case SeedInstallGate::AskInstall: g.engine.seed_get_doing(SeedDoing::Installing); return;  // (begun when the engine says so too)
        case SeedInstallGate::Drop:
            log_line("BioRand: what came is not the seed you said yes to, so it is not put in.");
            g.engine.seed_get_doing(SeedDoing::Cancelled);
            return;
        case SeedInstallGate::Nothing: return;
        case SeedInstallGate::Start: break;
    }
    auto job = std::make_unique<SeedJob>();
    job->what = SeedJob::Shared;
    job->game = game;
    job->offer = st.seed_get.offer;
    job->folder = st.seed_get.folder;
    run_seed_job(std::move(job), "Checking the seed and putting it in...", [](SeedJob& j) {
        j.pack = read_seed_folder(j.folder, *j.offer);  // everything a ZIP is checked for, before anything of the old one goes
        if (!j.pack.ok) j.res.message = j.pack.err;
        else j.res = replace_seed(j.game, j.pack, seed_hooks());
        std::error_code ec;
        if (j.res.ok || !j.pack.ok) fs::remove_all(seed_stage(j.game), ec);
        j.now = installed_seed(j.game, true);
    });
}

void on_seed_remove() {
    if (g_seed.busy) return;
    const std::wstring q = widen(seed_remove_text(g_seed.now));
    if (MessageBoxW(g.hwnd, q.c_str(), L"BioRand 7", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    auto job = std::make_unique<SeedJob>();
    job->what = SeedJob::Remove;
    job->game = g_seed.game;
    const Status st = g.engine.status();
    const SeedDoing d = st.seed_get.doing;
    const bool coming = st.running && (d == SeedDoing::Checking || d == SeedDoing::Getting || d == SeedDoing::Arrived || d == SeedDoing::WaitGame || d == SeedDoing::Installing);
    run_seed_job(std::move(job), "Taking the seed out...", [coming](SeedJob& j) {
        if (!coming) clear_seed_stage(seed_stage(j.game), std::chrono::hours(0));  // (13.66) nor what is left of a download that was given up
        j.res = remove_seed(j.game, seed_hooks());
        j.now = installed_seed(j.game, true);
    });
}

void seed_job_done(std::unique_ptr<SeedJob> j) {
    g_seed.busy = false;
    if (j->what == SeedJob::Read) {
        if (!j->pack.ok) {
            log_line("BioRand: the ZIP was not taken: " + j->pack.err);
            MessageBoxW(g.hwnd, widen(j->pack.err).c_str(), L"BioRand 7", MB_OK | MB_ICONWARNING);
        } else if (MessageBoxW(g.hwnd, widen(seed_confirm_text(j->pack, j->now)).c_str(), L"BioRand 7", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
            j->what = SeedJob::Install;
            run_seed_job(std::move(j), "Putting the seed in...", [](SeedJob& k) {
                k.res = replace_seed(k.game, k.pack, seed_hooks());
                k.now = installed_seed(k.game, true);
            });
            return;
        }
        show_seed_status(g.engine.status());
        return;
    }
    g_seed.looked = true;
    g_seed.game = j->game;
    g_seed.now = j->now;
    g_seed.found = j->found;  // (13.66)
    g_seed.no_offer = j->now.state == SeedState::Ours && !j->offer ? j->no_offer : std::string();
    g.engine.set_seed(note_of(j->now));
    g.engine.set_seed_offer(j->offer);
    for (const auto& l : j->res.lines) log_line(l);
    if (j->what == SeedJob::Look) {
        if (g_seed.now.state != SeedState::None) log_line("BioRand: " + g_seed.now.text + (g_seed.now.fingerprint.empty() ? "" : " Check code " + g_seed.now.fingerprint + "."));
    } else if (j->what == SeedJob::Shared) {  // (13.66) said in the row and on the page; only a failure stops the player
        g.engine.seed_get_doing(j->res.ok ? SeedDoing::Installed : SeedDoing::Failed, j->res.ok ? std::string() : j->res.message);
        log_line("BioRand: " + (j->res.ok ? std::string("ready, you have the host's seed. Start a new game for it.") : j->res.message));
        if (!j->res.ok) MessageBoxW(g.hwnd, widen(j->res.message).c_str(), L"BioRand 7", MB_OK | MB_ICONWARNING);
    } else {
        log_line("BioRand: " + j->res.message);
        MessageBoxW(g.hwnd, widen(j->res.message).c_str(), L"BioRand 7", MB_OK | (j->res.ok ? MB_ICONINFORMATION : MB_ICONWARNING));
    }
    show_seed_status(g.engine.status());
}

// ---------------------------------------------------------------- live status

void refresh_status() {
    g_watch.window.at = watch_ms();  // (13.103)
    const Status st = g_demo ? demo_status() : g.engine.status();
    note_met_names(st);  // (13.49) for the reports: who to take out
    for (const auto& l : g.engine.drain_log()) if (local_line_ok(l)) log_line(l);
    local_tick();  // (13.91)
    recording_tick(st);  // (13.9998)
    g_slot_voice = st.running ? st.lobby_voice : std::vector<uint64_t>{};  // (13.208)
    voice_tick();  // (13.207)
    take_bug_notes();  // (12.118)
    take_bug_progress(st);  // (13.66)
    ask_bug_again(st);      // (13.103)
    for (const auto& l : g_watch.drain()) log_line(l);
    if (static ULONGLONG kept = 0; GetTickCount64() - kept >= 3000) { kept = GetTickCount64(); keep_log(); }
    seed_arrived(st);  // (13.66)
    show_seed_status(st);  // (13.55; 13.66: also the row on the main page)
    if (g_id_typed_at && GetTickCount64() - g_id_typed_at >= 1200 && !g_join_prompt_open) {  // (13.155) a whole ID of somebody else: into the lobby with them
        g_id_typed_at = 0;
        uint64_t theirs = 0;
        std::string why;
        if (!g.ui_running && !g_demo && g.page == 1 && network_mode_selected() && steam_selected() && parse_steam_id_text(narrow(get_text(g.steam_id)), theirs, &why) && theirs != my_steam_id()) do_start(true);
    }
    // (13.155) RE7 was started another way: Stop. (13.156, the owner: "change the stop to start RE7") Connected and RE7 is not open (closed, crashed, or it never came up): Start RE7 again.
    if (static ULONGLONG looked = 0; g.ui_running && st.running && !g_demo && network_mode_selected() && !local_selected() && GetTickCount64() - looked >= 2000) {
        looked = GetTickCount64();
        const bool open = st.game_hooked || own_re7_open();
        if (open) g_re7_seen = true;
        const bool hooked = open && (g_re7_hooked || st.game_hooked);  // (kept through loading screens, when the script is quiet)
        const bool waiting = !open && launch_wanted_now() && (g_lobby_first || g_re7_seen || looked - g_re7_asked_at >= 90000);  // Steam may need a while
        if (waiting != g_lobby_first || hooked != g_re7_hooked) {
            g_lobby_first = waiting;
            g_re7_hooked = hooked;
            update_enabled();
        }
    }
    if (g.ui_running && !st.running) {
        set_running_ui(false);
        log_line("The networking engine stopped.");
    }

    const bool loop = g.running_mode == Mode::Loopback;
    std::wstring hook = L"Not running";
    std::wstring peer = L"-";
    if (st.running) {
        hook = st.game_hooked ? L"Connected: the Lua script is sending positions"
                              : L"Waiting for RE7 and the Lua script (start the game and load a save)";
        if (loop) peer = st.peer_active ? L"Ethan's friend is with you" : L"Waiting for your first position";
        else peer = st.peer_active ? L"Connected" : L"Waiting for the other player";
        if (st.peer_active && !st.remote_name.empty()) peer += L": " + widen(st.remote_name);
        if (st.foreign_protocol != 0) {
            peer = L"INCOMPATIBLE: the other player's re7mp.exe is a different version (protocol " +
                   std::to_wstring(st.foreign_protocol) + L", yours is " + std::to_wstring(static_cast<int>(kProtocolVersion)) +
                   L"). Both of you need v" + widen(kReleaseVersion);
        }
    }
    wchar_t buf[160];
    std::wstring local = L"-", remote = L"-";
    if (st.have_local) {
        swprintf_s(buf, L"You %.1f, %.1f, %.1f", st.lx, st.ly, st.lz);
        local = buf;
    }
    if (st.have_remote) {
        swprintf_s(buf, L"     Them %.1f, %.1f, %.1f", st.rx, st.ry, st.rz);
        local = (st.have_local ? local : std::wstring()) + buf;
    }
    // (12.117) the lobby list: rewritten only when a row changes (no flicker)
    {
        std::wstring all;
        for (const auto& r : st.lobby_rows) all += widen(r) + L"\n";
        for (uint64_t id : st.lobby_who) all += widen(std::to_string(id)) + L";";  // (13.88)
        for (const auto& c : st.lobby_cards) {  // (13.129) not the minutes: they are only on the card's own page
            all += L"/" + (c.have ? std::to_wstring(c.rank) + widen(tape_colours(c.tape) + c.tape.line + "|" + std::to_string(c.tape.finish) + "." + std::to_string(c.tape.sticker) + "." + c.tape.pic) : std::wstring());
            for (const auto& k : c.worn) all += widen(k) + (c.marked(k) ? L"*" : L".");
        }
        g_slot_cards = st.running ? st.lobby_cards : std::vector<ShownCard>{};
        g_slot_profiles = st.running ? st.lobby_profiles : std::vector<ShownProfile>{};  // (13.143)
        for (size_t i = 0; i < g_slot_cards.size() && i < g_slot_profiles.size(); ++i)  // (13.187) the ranks above the fifth: by their badges
            if (g_slot_cards[i].have && g_slot_profiles[i].have) g_slot_cards[i].rank = std::max(g_slot_cards[i].rank, rank_of(g_slot_profiles[i].points()));
        g_slot_minutes = st.running ? st.lobby_minutes : std::vector<int>{};
        g_slot_trophies = st.running ? st.lobby_trophies : std::vector<Trophies>{};  // (13.185)
        for (const auto& p : g_slot_profiles) all += L"~" + widen(p.character + sticks_code(p.sticks));  // (13.147: the stickers)
        g_slot_creator.assign(g_slot_cards.size(), 0);  // (13.133)
        for (size_t i = 0; i < g_slot_creator.size() && i < st.lobby_passes.size() && i < st.lobby_who.size(); ++i)
            if (const int kind = creator_seen(st.lobby_who[i], st.lobby_passes[i])) g_slot_creator[i] = static_cast<char>(kind), all += L"!" + std::to_wstring(i) + L"." + std::to_wstring(kind);
        for (uint64_t id : st.lobby_ids) all += widen(std::to_string(id)) + L",";  // (13.24) a row that gains or loses its Kick is drawn again
        if (!st.running) all.clear();
        const int slots = slot_count();  // (13.108) the empty places are rows too
        const bool friendly = !network_mode_selected(), over_steam = !friendly && steam_selected();
        all += std::to_wstring(slots) + (st.running ? L"r" : L"-") + (friendly ? L"f" : over_steam ? L"s" : L"t") + (selected_transport() == Transport::TcpJoin ? L"j" : L"h") + (local_selected() ? L"l" : L"");
        if (all != g.shown[3]) {
            g.shown[3] = all;
            g.row_ids = st.running ? st.lobby_ids : std::vector<uint64_t>{};
            g_lobby_who = st.running ? st.lobby_who : std::vector<uint64_t>{};  // (13.88)
            g_slot_mine = 0;  // (13.129)
            for (size_t i = 0; st.running && i < st.lobby_rows.size(); ++i) if (st.lobby_rows[i].find(" (you)\t") != std::string::npos) { g_slot_mine = static_cast<int>(i); break; }
            for (auto& id : g_lobby_who) if (is_local_link_id(id)) id = 0;  // (13.95) made up: no picture to ask Steam for
            SendMessageW(g.st_remote, LB_RESETCONTENT, 0, 0);
            for (const auto& r : st.lobby_rows) if (st.running) SendMessageW(g.st_remote, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(r).c_str()));
            if (!st.running) {
                SendMessageW(g.st_remote, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(local_selected() ? L"Player 1\tThis PC" : L"You\tReady to start"));
                if (over_steam && !g_demo) g_lobby_who = {my_steam_id()};
            }
            for (int at = static_cast<int>(SendMessageW(g.st_remote, LB_GETCOUNT, 0, 0)); at < slots; ++at) {
                const wchar_t* t = friendly ? L"Ethan's friend\tWalks with you" : local_selected() ? L"Free place\tPlays on this PC" : over_steam ? L"Invite a friend\tClick for your Steam list"
                                 : selected_transport() == Transport::TcpJoin ? L"The host\tType their IP above" : L"Free place\tWaiting for a player";
                const LRESULT row = SendMessageW(g.st_remote, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t));
                SendMessageW(g.st_remote, LB_SETITEMDATA, static_cast<WPARAM>(row), 1);
            }
            size_slots();
        }
    }
    lobby_pics_tick();  // (13.88)
    card_tick(st);      // (13.129)
    their_refresh();    // (13.143)
    // (13.24, the owner: "make the friend ID fill with just the hosts when people have joined and should change when the host is passed")
    if (st.running && st.host_steam_id != 0 && !is_local_link_id(st.host_steam_id) && st.host_steam_id != g.shown_host) {
        g.shown_host = st.host_steam_id;
        if (st.host_steam_id != my_steam_id()) SetWindowTextW(g.steam_id, widen(std::to_string(st.host_steam_id)).c_str());
    }
    if (st.kicked && !g.kicked_told) {  // (13.24)
        g.kicked_told = true;
        MessageBoxW(g.hwnd, L"The host removed you from the game.\n\nYour link has stopped; your game goes on by itself.", widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
    }
    {
        const bool on = st.running && st.can_give_host;
        const std::wstring text = on ? L"Give host to " + widen(st.give_to) : std::wstring(L"Give host");
        if (on != g.give_on) { g.give_on = on; EnableWindow(g.give_host, on ? TRUE : FALSE); }
        if (text != g.give_text) { g.give_text = text; SetWindowTextW(g.give_host, text.c_str()); }
    }
    swprintf_s(buf, L"Sent %llu   Received %llu     Messages: %llu out, %llu in", static_cast<unsigned long long>(st.sent),
               static_cast<unsigned long long>(st.received), static_cast<unsigned long long>(st.messages_sent),
               static_cast<unsigned long long>(st.messages_received));
    if (g_lobby_first) hook = L"Not started yet: press Start RE7 when everybody is here";  // (13.155)
    if (!st.running && !g_install_said.empty() && GetTickCount64() < g_install_said_until) hook = g_install_said;  // (13.15)
    set_status(0, g.st_hook, hook);
    set_status(1, g.st_peer, peer);
    (void)local; (void)remote;  // (12.117) positions are no longer shown
    set_status(4, g.st_pkts, buf);
    set_status(5, g.st_save, widen(st.last_save_event.empty() ? "-" : st.last_save_event));
    shell_tick(st);  // (13.108)
    refresh_updates();
    update_after_session();  // (13.136)
    refresh_re8_check();  // (12.31, 30 Nov) the Resident Evil 8 page's Updates row, when its look at GitHub has an answer
}

// ---------------------------------------------------------------- window

// (10.25) g_yoff: every y that make() is given is moved down by this much. The old layout (all the numbers below were written for it) is created with
// g_yoff = ui_layout::kTopBand, which makes room for the strip at the top; the strip itself is created with 0. g_log_h is the log's height in logical
// pixels (ui_layout::fit_log_height says it, from the screen, before the window is made).
int g_yoff = 0;

HWND make(const wchar_t* cls, const wchar_t* text, DWORD style, DWORD ex, int x, int y, int w, int h, int id);
// (12.118) a control that is still made (code names it) but never shown: hidden and left out of the tabs' show / hide and the layout
HWND retire(HWND h) {
    if (!h) return h;
    ShowWindow(h, SW_HIDE);
    g_items.erase(std::remove_if(g_items.begin(), g_items.end(), [&](const Item& it) { return it.hw == h; }), g_items.end());
    return h;
}
HWND make(const wchar_t* cls, const wchar_t* text, DWORD style, DWORD ex, int x, int y, int w, int h, int id) {
    const bool plain = lstrcmpiW(cls, L"BUTTON") == 0 && ((style & 0xF) == BS_PUSHBUTTON || (style & 0xF) == BS_DEFPUSHBUTTON);  // (13.108) drawn by us
    if (plain) style = (style & ~static_cast<DWORD>(0xF)) | BS_OWNERDRAW;
    const bool boxy = lstrcmpiW(cls, L"EDIT") == 0 || id == IDC_CHAR_LIST;
    if (boxy) ex &= ~static_cast<DWORD>(WS_EX_CLIENTEDGE);
    if (id == IDC_CHAR_LIST) style |= WS_BORDER;  // (13.144: not for a text box, which would paint a second frame inside ours)
    HWND hw = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y + g_yoff), S(w), S(h), g.hwnd,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g.inst, nullptr);
    if (hw) g_items.push_back(Item{hw, x, y + g_yoff, w, h, A_NONE, g_page_new});  // (12.31) relayout() and the tabs know every control
    if (hw && (boxy || (lstrcmpiW(cls, L"BUTTON") == 0 && (style & 0xF) == BS_OWNERDRAW))) install_shell_subclass(hw);
    if (hw && boxy) SetWindowPos(hw, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);  // (13.144)
    if (hw && lstrcmpiW(cls, L"BUTTON") == 0) {  // (12.31) radio buttons and check boxes are painted by box_proc in dark mode
        const LONG_PTR t = style & 0xF;
        if (t == BS_AUTOCHECKBOX || t == BS_CHECKBOX || t == BS_AUTORADIOBUTTON || t == BS_RADIOBUTTON) install_box_subclass(hw);
    }
    return hw;
}

void show_page(int page, bool refresh);
#include "gui_voice.inl"  // (13.207)

BOOL CALLBACK set_font_proc(HWND child, LPARAM) {
    SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(g.font), TRUE);
    return TRUE;
}

void create_controls() {
    using ui_layout::kExtraW;  // (10.25) the controls that used to reach the right edge (x + w = 668) are this much wider; each one says so below
    const DWORD tab = WS_TABSTOP;
    g_yoff = ui_layout::kTopBand;  // (10.25) the old layout starts under the strip at the top (the strip is made at the end of this function)
    // (13.15, 21 Dec, the owner: "the save folder and the re7 folder setting in the exe should be put in the very top right in the exe in its own submenu") the folder rows are on the
    // settings page now (the gear, page 4, made further down); everything below them moved up by the row they left.
    g_yoff -= kFolderRow;

    make(L"STATIC", L"Mode:", 0, 0, 12, 52, 80, 20, -1);
    // (12.118, the owner: "Lets make the modes one tick that switches between them rather than 2 seperate ticks") one switch: on = Multiplayer, off = Ethan's friend
    // (its text says which, update_enabled). IDC_MODE_LOOP is still made (hidden, retired) for the code that names it.
    retire(make(L"BUTTON", L"Ethan's friend (play alone)", BS_AUTOCHECKBOX, 0, 0, 0, 0, 0, IDC_MODE_LOOP));
    make(L"BUTTON", L"Multiplayer", BS_AUTOCHECKBOX | WS_GROUP | tab, 0, 96, 50, 320, 22, IDC_MODE_NET);

    make(L"STATIC", L"Connection:", 0, 0, 12, 84, 80, 20, -1);
    make(L"BUTTON", L"Host", BS_AUTORADIOBUTTON | WS_GROUP | tab, 0, 96, 82, 58, 22, IDC_TR_HOST);  // (12.31) was "TCP: I host"
    make(L"BUTTON", L"Join", BS_AUTORADIOBUTTON, 0, 158, 82, 54, 22, IDC_TR_JOIN);  // (12.31) was "TCP: I join"
    make(L"BUTTON", L"Steam invites", BS_AUTORADIOBUTTON, 0, 216, 82, 108, 22, IDC_TR_STEAM);  // 10.10
    make(L"BUTTON", L"Local / split screen", BS_AUTORADIOBUTTON, 0, 328, 82, 144, 22, IDC_TR_LOCAL);  // (13.91, the owner: "a toggle next to steam that says Local/split screen")
    g.conn_note = make(L"STATIC", L"(e.g. a Radmin VPN address)", 0, 0, 476, 86, 192 + kExtraW, 20, IDC_CONN_NOTE);

    // 10.10: Steam invites uses this row instead of the IP address (update_enabled shows one set and hides the other)
    g.steam_lbl = make(L"STATIC", L"Friend's ID:", 0, 0, 12, 118, 84, 20, IDC_STEAM_LBL);
    g.steam_id = make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 96, 114, 440 + kExtraW, 24, IDC_STEAM_ID);
    g.steam_pick = make(L"BUTTON", L"Invite a friend...", BS_PUSHBUTTON | tab, 0, 544 + kExtraW, 113, 124, 26, IDC_STEAM_PICK);
    // (12.31) no Port box: the connection always uses 27015, so this row is just the IP address (its label and hint change with Host / Join, update_enabled)
    g.lbl_peer = make(L"STATIC", L"Host's IP:", 0, 0, 12, 118, 84, 20, IDC_LBL_PEER);
    g.peer = make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 96, 114, 330, 24, IDC_PEER);
    // (13.91) Local / split screen uses the same row: what each player holds, and where the two pictures go
    make(L"STATIC", L"Player 1:", 0, 0, 12, 118, 80, 20, IDC_LOC_P1_LBL);
    make(L"STATIC", L"Player 2:", 0, 0, 280, 118, 60, 20, IDC_LOC_P2_LBL);
    make(L"STATIC", L"Player 3:", 0, 0, 12, 152, 80, 20, IDC_LOC_P3_LBL);  // (13.95) one row further down, in place of the co-op saves (update_enabled)
    make(L"STATIC", L"Player 4:", 0, 0, 280, 152, 60, 20, IDC_LOC_P4_LBL);
    for (int i = 0; i < kLocalMax; ++i) {
        HWND c = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | tab, 0, i % 2 == 0 ? 96 : 342, i < 2 ? 114 : 148, 172, 200, kLocLists[i]);
        SendMessageW(c, CB_SETDROPPEDWIDTH, 290, 0);  // "Xbox Series X|S controller 2 (not connected)"
    }
    HWND many = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | tab, 0, 526, 114, 100, 200, IDC_LOC_COUNT);
    for (const wchar_t* t : {L"2 players", L"3 players", L"4 players"}) SendMessageW(many, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t));
    SendMessageW(many, CB_SETCURSEL, 0, 0);
    HWND lay = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | tab, 0, 634, 114, 34 + kExtraW, 200, IDC_LOC_LAYOUT);
    for (const wchar_t* t : {L"Vertical split", L"Horizontal split", L"A screen each"}) SendMessageW(lay, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t));

    // (13.9994, the owner: "the your name section shouldnt be there if you have selected steam invites ... but should pop up when you click host or join") beside the IP address
    make(L"STATIC", L"Your name:", 0, 0, 440, 118, 78, 20, IDC_NAME_NOTE);
    g.name = make(L"EDIT", L"Player", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 520, 114, 148 + kExtraW, 24, IDC_NAME);
    SendMessageW(g.name, EM_SETLIMITTEXT, 24, 0);
    // (13.994) in local co-op the right end of the next row holds the frame limit of every copy and Light mode
    HWND fps = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | tab, 0, 526, 148, 100, 200, IDC_LOC_FPS);
    for (const int f : kLocalFps) SendMessageW(fps, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>((L"Max " + std::to_wstring(f) + L" FPS").c_str()));
    SendMessageW(fps, CB_SETCURSEL, kLocalFpsFirst, 0);
    make(L"BUTTON", L"Light mode", BS_AUTOCHECKBOX | tab, 0, 634, 150, 34 + kExtraW, 22, IDC_LOC_LIGHT);
    make(L"BUTTON", L"One picture for cutscenes", BS_AUTOCHECKBOX | tab, 0, 634, 150, 34 + kExtraW, 22, IDC_LOC_SHARE);  // (13.200)

    // (12.158) RE7 saves into win64_save_coop while Start is on, so co-op never writes over a single-player save. (13.9994, the owner: "co op saves seperate tick box can be kept
    // permanently on since we know it works but keep the co op saves button") always on: the box is gone.
    make(L"STATIC", L"Co-op saves:", 0, 0, 12, 152, 84, 20, IDC_SAVES_LBL);  // (13.15) the folder itself is on the settings page
    make(L"BUTTON", L"Co-op saves...", BS_PUSHBUTTON | tab, 0, 96, 147, 128, 26, IDC_COOP_SAVES);
    make(L"STATIC", L"Kept apart from your single-player saves. Copy the ones you want here.", 0, 0, 234, 152, 434 + kExtraW, 20, IDC_SAVES_NOTE);
    // (13.9994, the owner: "We should have the balancing tick on the main page ... underneath the co op saves and the balancing button next to it", "a tick box for the speedrun mode")
    make(L"STATIC", L"Gameplay:", 0, 0, 12, 184, 84, 20, -1);
    make(L"BUTTON", L"Co-op balancing (experimental)", BS_AUTOCHECKBOX | tab, 0, 96, 182, 216, 22, IDC_BAL_MAIN);
    make(L"BUTTON", widen(balance_button()).c_str(), BS_PUSHBUTTON | tab, 0, 316, 180, 100, 26, IDC_BALANCE);  // (13.17) the balancing page
    make(L"BUTTON", L"Speedrun mode (times your next new game)", BS_AUTOCHECKBOX | tab, 0, 424, 182, 244 + kExtraW, 22, IDC_SPEEDRUN);

    // 9.33: story sync (EXPERIMENTAL): one box for story sync, FORCE and both moves; written to re7mp_story.json for the script. Starts off.
    retire(make(L"BUTTON", L"Sync story events", BS_AUTOCHECKBOX, 0, 0, 0, 0, 0, IDC_STORY));  // (12.118) always on: hidden
    // 10.19: enemies and the Molded (the host runs them, the joiner's copies are put onto the host's); written to re7mp_enemysync.json for the script. Starts ON.
    // (12.4) the label is a little shorter and the box narrower (it reached the right edge), so that "Health bars above enemies" fits on the same row; written to
    // re7mp_healthbars.json for the script. Starts ON.
    retire(make(L"BUTTON", L"Sync enemies", BS_AUTOCHECKBOX, 0, 0, 0, 0, 0, IDC_ENEMY));  // (12.118) always on: hidden
    make(L"BUTTON", L"Health bars above enemies", BS_AUTOCHECKBOX | tab, 0, 96, 214, 300, 20, IDC_HEALTHBARS);
    // (12.176, the owner: "make the boss bar a separate toggle in the exe so people get the choice") written to re7mp_bossbar.json. Starts ON.
    make(L"BUTTON", L"Boss health bar (top of the screen)", BS_AUTOCHECKBOX | tab, 0, 424, 214, 244, 20, IDC_BOSSBAR);

    // (10.26) The follows / stays put / beside you radios are gone: that choice is the F5 key in the game now (the script shows "F5 ..." in a corner of the
    // screen and tells this program). What stays here is the button, moved up next to the label, and a one-line note where the radios were.
    // (12.118, the owner: "When the ethans friend is ticked then show the ethans friend label and ethans friend move to me, when multiplayer is ticked then get rid of it")
    make(L"STATIC", L"Ethan's friend:", 0, 0, 12, 118, 84, 20, IDC_FRIEND_LBL);
    make(L"BUTTON", L"Move friend to me", BS_PUSHBUTTON | tab, 0, 96, 113, 136, 26, IDC_BOT_TELE);  // (13.9994) in the IP address row, which this mode does not use
    make(L"BUTTON", L"Ethan's friend add-on...", BS_PUSHBUTTON | tab, 0, 240, 113, 170, 26, IDC_FRIEND_ADDON);  // (12.157)
    make(L"STATIC", L"In the game, F5: follow you / stay put.", 0, 0, 420, 118, 248 + kExtraW, 20, IDC_FRIEND_NOTE);
    g_yoff -= kLogUp - kFolderRow;

    // 9.31: which character this player is shown as to the other player (re7mp_char.json, read by the script). Unbuilt/untested in the real
    // game: the window code cannot be compiled where this was written; the file writing it uses (character.hpp) is tested.
    g.playas_label = make(L"STATIC", L"Play as:", 0, 0, 12, 290, 80, 20, -1);
    g.playas = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | tab, 0, 96, 286, 250, 420, IDC_PLAYAS);
    for (const auto& c : character_choices()) SendMessageW(g.playas, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(c.label).c_str()));
    SendMessageW(g.playas, CB_SETCURSEL, 0, 0);
    g.playas_note = make(L"STATIC", L"(the other player sees you as this)", 0, 0, 354, 282, 314 + kExtraW, 36, -1);  // 10.5: both texts change with the mode (show_playas_for_mode)

    // (12.31) WHEN A PLAYER DIES (the rows below are moved down by kDeathH): the drop-down, the grey line that says what the picked mode does, and the autosave box. (13.17, the owner: the
    // "While dead: At full health, but nothing can hurt them" row "is no longer needed and clutters it too much"; the autosave box and the grey line stay.)
    make(L"STATIC", L"On death:", 0, 0, 12, 326, 80, 20, -1);
    g.death_mode = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | tab, 0, 96, 322, 572 + kExtraW, 160, IDC_DEATH_MODE);
    for (int m = kDeathModeFirst; m <= kDeathModeLast; ++m) SendMessageW(g.death_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(death_mode_label(m)).c_str()));
    SendMessageW(g.death_mode, CB_SETCURSEL, kDeathModeLast - kDeathModeFirst, 0);
    g.death_note = make(L"STATIC", L"", 0, 0, 96, 349, 572 + kExtraW, 18, IDC_DEATH_NOTE);
    make(L"BUTTON", widen(death_auto_label()).c_str(), BS_AUTOCHECKBOX | tab, 0, 96, 368, 400, 20, IDC_DEATH_AUTO);
    g_yoff += ui_layout::kDeathH;  // everything below (Start ... the log) moves down by these rows

    g.start = make(L"BUTTON", L"Start", BS_DEFPUSHBUTTON | tab, 0, 12, 322, 120, 32, IDC_START);
    make(L"BUTTON", L"Install / update mod", BS_PUSHBUTTON | tab, 0, 140, 322, 150, 32, IDC_INSTALL);

    make(L"STATIC", L"Game hook:", 0, 0, 12, 370, 90, 20, -1);
    g.st_hook = make(L"STATIC", L"Not running", 0, 0, 110, 370, 558 + kExtraW, 20, IDC_ST_HOOK);
    // (12.118, the owner: "since we have the new lobby system get rid of the other player underneath the game hook") made but retired (set_status still writes it)
    retire(make(L"STATIC", L"Other player:", 0, 0, 0, 0, 0, 0, -1));
    g.st_peer = retire(make(L"STATIC", L"-", 0, 0, 0, 0, 0, 0, IDC_ST_PEER));
    // (12.116) THE LOBBY ROW: the two position rows are one ("Positions"), and the row under it lists who is in the session and who hosts, with the
    // host's button to hand the role on (the host's game runs the enemies; before this it was always the lower Steam ID).
    // (12.117, the owner: "I dont think the positions should be shown on the exe, we should make a lobby system that lists the players rather than seperating by comma") the two
    // rows are one list of the players, one per row, the host first, with the button beside it. st_local stays as a hidden control (nothing shows positions now).
    make(L"STATIC", L"Lobby:", 0, 0, 12, 396, 90, 20, -1);
    // (13.24) drawn by lobby_row_draw: the name, the state, and a Kick box on the rows the host may remove (a click on it asks first)
    g.st_remote = make(L"LISTBOX", L"", LBS_NOINTEGRALHEIGHT | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_MULTICOLUMN, 0, 110, 394, 388 + kExtraW, 70 + ui_layout::kLobbyGrow, IDC_ST_REMOTE);
    {
        int stops[1] = { 150 };
        SendMessageW(g.st_remote, LB_SETTABSTOPS, 1, reinterpret_cast<LPARAM>(stops));
    }
    g.st_local = retire(make(L"STATIC", L"", 0, 0, 0, 0, 0, 0, IDC_ST_LOCAL));
    g.give_host = make(L"BUTTON", L"Give host", BS_PUSHBUTTON | tab, 0, 504 + kExtraW, 394, 164, 26, IDC_GIVE_HOST);
    make(L"BUTTON", L"Leave lobby", BS_PUSHBUTTON | tab, 0, 340 + kExtraW, 394, 150, 26, IDC_LEAVE);  // (13.155)
    // (13.24, the owner: "a lobby system and invite system that would work for up to 4 players ... marked as experimental as a switch in the exe
    // underneath the give host button"; "we are keeping it in the alpha builds for now") shown only on the alpha channel (update_enabled)
    g.lobby4 = make(L"BUTTON", L"4 players (experimental)", BS_AUTOCHECKBOX | tab, 0, 504 + kExtraW, 424, 164, 20, IDC_LOBBY4);
    g.invite = make(L"BUTTON", L"Invite friends...", BS_PUSHBUTTON | tab, 0, 504 + kExtraW, 446, 164, 24, IDC_INVITE);
    EnableWindow(g.give_host, FALSE);
    g_yoff += ui_layout::kLobbyGrow;  // (13.88) everything under the lobby list, down to the log
    make(L"STATIC", L"Packets:", 0, 0, 12, 472, 90, 20, IDC_ROW_LBL);
    g.st_pkts = make(L"STATIC", L"-", 0, 0, 110, 472, 558 + kExtraW, 20, IDC_ST_PKTS);
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 110, 471, 386 + kExtraW, 22, IDC_ROW_BAR);  // (13.66) over it: what there is to say about the players' BioRand seed
    make(L"BUTTON", L"", BS_PUSHBUTTON | tab, 0, 504 + kExtraW, 470, 164, 24, IDC_ROW_BTN);
    // (12.118, the owner: "the co op saves label isnt needed since people can already see when they have it on, get rid of it") made but retired
    retire(make(L"STATIC", L"Co-op saves:", 0, 0, 0, 0, 0, 0, -1));
    g.st_save = retire(make(L"STATIC", L"-", 0, 0, 0, 0, 0, 0, IDC_ST_SAVE));

    make(L"STATIC", L"Updates:", 0, 0, 12, 500, 90, 20, -1);
    g.upd_st = make(L"STATIC", L"Not checked yet.", 0, 0, 110, 500, 440 + kExtraW, 20, IDC_UPD_ST);
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 110, 498, 436 + kExtraW, 22, IDC_UPD_BAR);  // (13.66)
    make(L"BUTTON", L"Check now", BS_PUSHBUTTON | tab, 0, 556 + kExtraW, 496, 112, 26, IDC_UPD_BTN);
    // 10.8: the "REFramework:" row (its status and its own Install button) is gone: "Install / update mod" above does the same and asks first
    make(L"BUTTON", L"Check for updates when this opens and after playing", BS_AUTOCHECKBOX | tab, 0, 110, 528, 300 + kExtraW, 22, IDC_UPD_AUTO);
    // (10.24) the alpha channel: everyone starts on the normal releases; this button joins the alpha (after a warning window) or leaves it
    make(L"BUTTON", L"Join the alpha...", BS_PUSHBUTTON | tab, 0, 416 + kExtraW, 525, 252, 26, IDC_ALPHA_BTN);
    // (12.118, the owner: "make it easier to send the debug for both players and a note of what went wrong to me ... add a button that links the discord")
    make(L"STATIC", L"Help:", 0, 0, 12, 560, 90, 20, -1);
    make(L"BUTTON", L"Report a bug...", BS_PUSHBUTTON | tab, 0, 110, 556, 180, 26, IDC_BUG);
    make(L"BUTTON", L"Join the Discord", BS_PUSHBUTTON | tab, 0, 298, 556, 180, 26, IDC_DISCORD);

    g_page_new = 0;  // (12.31) the credit line and the log are shown on every tab
    make(L"STATIC", widen(ui_theme::credit_line()).c_str(), SS_RIGHT, 0, 408 + kExtraW, 588, 260, ui_layout::kCreditH - 2, IDC_CREDIT);  // right, just above the log
    // (13.9994, the owner: "The exe should have a show/hide log setting or the log at the bottom since it clutters quite a lot") hidden unless re7mp.ini says show_log=1
    make(L"BUTTON", L"Show log", BS_PUSHBUTTON | tab, 0, 12, 583, 84, 23, IDC_LOG_BTN);
    g.log_last = make(L"STATIC", L"", SS_NOPREFIX | SS_ENDELLIPSIS, 0, 104, 588, 296 + kExtraW, ui_layout::kCreditH - 2, IDC_LOG_LAST);
    g.log = make(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, WS_EX_CLIENTEDGE, 12, 588 + ui_layout::kCreditH, 656 + kExtraW,
                 ui_layout::kLogWant, IDC_LOG);  // (10.25) wider, and taller unless the screen is small (fit_log_height); (12.31) it grows with the window
    SendMessageW(g.log, EM_SETLIMITTEXT, 200000, 0);

    // (12.31) THE HEADER (y = 0 to kHeaderH, shown on every tab): the two tabs on the left, Full screen and Dark mode on the right, a divider under them.
    // Made after the old controls, so Tab still starts in them. The tabs are owner-drawn buttons (draw_owner_button): the shown one is in its game's colour.
    g_yoff = ui_layout::kBannerH;  // (12.118) under the banner (painted in WM_ERASEBKGND, paint_banner)
    g_page_new = 0;
    make(L"BUTTON", widen(ui_theme::tab_title(ui_theme::Game::Re7)).c_str(), BS_OWNERDRAW | tab, 0, 12, 7, 150, 28, IDC_TAB_RE7);
    make(L"BUTTON", widen(ui_theme::tab_title(ui_theme::Game::Re8)).c_str(), BS_OWNERDRAW | tab, 0, 168, 7, 170, 28, IDC_TAB_RE8);
    // (12.31, 16:33) the top right: the red BioRand 7 menu, then the sun / moon pill (a click switches; the text is only what a screen reader says)
    make(L"BUTTON", widen(ui_theme::tab_title(ui_theme::Game::BioRand)).c_str(), BS_OWNERDRAW | tab, 0, ui_layout::kClientW - 12 - 64 - 8 - 108, 7, 108, 28, IDC_TAB_BIORAND);
    // (13.15) the gear, in the banner above the coloured line
    g_yoff = 0;
    make(L"BUTTON", L"Settings", BS_OWNERDRAW | tab, 0, ui_layout::kClientW - 12 - 30, 12, 30, 30, IDC_SETTINGS);
    g_yoff = ui_layout::kBannerH;

    HWND header_line = make(L"STATIC", L"", 0, 0, 12, 40, ui_layout::kClientW - 24, 2, IDC_HEADER_LINE);  // (12.31) 2 px, in the colour of the shown tab (control_colors)

    // THE STRIP (Resident Evil 7 tab): the two boxes for features that are only being PREPARED, and a short line that says so. They do nothing:
    // load_ini ticks them from re7mp.ini, a click saves them and shows the warning (on_future_box).
    g_yoff = ui_layout::kBannerH + ui_layout::kHeaderH;
    g_page_new = 1;
    make(L"STATIC", widen(future_band_title()).c_str(), 0, 0, 12, 7, 90, 20, -1);
    make(L"BUTTON", widen(future_label(FutureFeature::Vr)).c_str(), BS_AUTOCHECKBOX | tab, 0, 104, 4, 170, 22, IDC_FUT_VR);  // (12.31, 16:33) BioRand has its own menu now
    make(L"STATIC", widen(future_band_note()).c_str(), 0, 0, 284, 7, ui_layout::kClientW - 12 - 284 - 240, 20, IDC_STRIP_NOTE);
    // (12.41, 3 Dec: "the VR reloaded mod doesn't allow us to use assets so we will have to link it in the exe, expose the link button when the vr support is ticked") VR Reloaded's files cannot
    // be shipped with this program, so a button on the right of the strip opens its Nexus page; it is shown only while the VR support box is ticked (update_vr_link).
    make(L"BUTTON", widen(future_vr_link_button()).c_str(), BS_PUSHBUTTON | tab, 0, ui_layout::kClientW - 12 - 232, 2, 232, 26, IDC_FUT_VR_LINK);

    // THE RESIDENT EVIL 8 TAB (12.31, 29 Nov; the folder, Installed and Updates rows 30 Nov): croissant's RE8-coop. A heading and a text that says which package this system gets, the friend's SteamID64 for
    // the installer, three buttons (Install / update, Start through Steam, the releases page), a status line, and on Linux / SteamOS the Steam launch option
    // with a button that copies it. Hidden until its tab is clicked (show_page). Everything it does is in do_re8_install / do_re8_start.
    g_page_new = 2;
    const bool lx = g_host_os == HostOs::Linux;
    g.re8_head = make(L"STATIC", widen(ui_theme::re8_heading()).c_str(), 0, 0, 12, 18, ui_layout::kClientW - 24, 32, IDC_RE8_HEAD);
    make(L"STATIC", widen(ui_theme::re8_text(lx)).c_str(), 0, 0, 12, 58, ui_layout::kClientW - 24, 104, IDC_RE8_TEXT);
    // (12.31, 30 Nov) the folder row comes first now (the same three controls as the Resident Evil 7 page): "just in case it cannot find re8.exe", the player can point at the
    // folder, and what is looked at (the Installed row), what is installed into (the installer's -GameDir / --game-dir) and what is checked afterwards all use it.
    g_yoff -= kFolderRow;  // (13.15) that row is on the settings page now
    make(L"STATIC", widen(ui_theme::re8_friend_label()).c_str(), 0, 0, 12, 214, 130, 20, IDC_RE8_FRIEND_LBL);
    make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 146, 211, 190, 24, IDC_RE8_FRIEND);  // (12.32) 190 wide (17 digits need about 130): room for the two buttons
    make(L"BUTTON", widen(ui_theme::re8_myid_button()).c_str(), BS_PUSHBUTTON | tab, 0, 342, 210, 112, 26, IDC_RE8_MYID);
    make(L"STATIC", widen(ui_theme::re8_friend_hint(lx)).c_str(), 0, 0, 462, 214, ui_layout::kClientW - 12 - 462, 20, IDC_RE8_HINT);  // (12.42) beside "Copy my ID"
    make(L"BUTTON", widen(ui_theme::re8_install_button()).c_str(), BS_PUSHBUTTON | tab, 0, 12, 250, 200, 32, IDC_RE8_INSTALL);
    make(L"BUTTON", widen(ui_theme::re8_start_button()).c_str(), BS_PUSHBUTTON | tab, 0, 220, 250, 200, 32, IDC_RE8_START);
    make(L"BUTTON", widen(ui_theme::re8_releases_button()).c_str(), BS_PUSHBUTTON | tab, 0, 428, 250, 140, 32, IDC_RE8_PAGE);
    make(L"STATIC", widen(ui_theme::re8_installed_label()).c_str(), 0, 0, 12, 298, 90, 20, -1);
    make(L"STATIC", L"", 0, 0, 110, 298, ui_layout::kClientW - 24 - 98, 40, IDC_RE8_STATUS);  // what is in the folder above (update_re8_status)
    make(L"STATIC", widen(ui_theme::re8_updates_label()).c_str(), 0, 0, 12, 344, 90, 20, -1);
    make(L"STATIC", L"", 0, 0, 110, 344, ui_layout::kClientW - 24 - 98 - 124, 36, IDC_RE8_UPD);  // the folder's version against the newest release
    make(L"BUTTON", widen(ui_theme::re8_check_button()).c_str(), BS_PUSHBUTTON | tab, 0, ui_layout::kClientW - 12 - 112, 340, 112, 26, IDC_RE8_CHECK);
    make(L"BUTTON", widen(ui_theme::re8_auto_label()).c_str(), BS_AUTOCHECKBOX | tab, 0, 110, 384, 300, 22, IDC_RE8_AUTO);
    make(L"BUTTON", L"Report a bug...", BS_PUSHBUTTON | tab, 0, ui_layout::kClientW - 12 - 180, 380, 180, 28, IDC_RE8_BUG);  // (13.49)
    make(L"BUTTON", widen(ui_theme::re8_copy_button()).c_str(), BS_PUSHBUTTON | tab, 0, 12, 424, 200, 28, IDC_RE8_COPY);  // Linux / SteamOS only (show_page hides it on Windows)
    make(L"STATIC", widen(ui_theme::re8_launch_note()).c_str(), 0, 0, 12, 458, ui_layout::kClientW - 24, 52, IDC_RE8_NOTE);
    {   // (13.9991) the newest release's notes fill what is left above the credit line (on Linux / SteamOS the launch option above takes a part of it)
        const int top = lx ? 516 : 420;
        const int bottom = ui_layout::kTopBand + ui_layout::kLogTop - ui_layout::kCreditH - kLogUp - 8 - g_yoff;  // (the log starts a folder row higher since 13.15)
        make(L"STATIC", L"", SS_NOPREFIX, 0, 12, top, ui_layout::kClientW - 24, 20, IDC_RE8_NEWS_LBL);
        make(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | tab, WS_EX_CLIENTEDGE, 12, top + 22, ui_layout::kClientW - 24, bottom - top - 22, IDC_RE8_NEWS);
    }
    g_yoff += kFolderRow;
    // (13.15) THE SETTINGS PAGE (the gear): what most players set once or never.
    g_page_new = 4;
    g.set_head = make(L"STATIC", L"Settings", 0, 0, 12, 18, 300, 32, -1);
    make(L"STATIC", L"The launcher finds these folders by itself. Change them only if it picked the wrong one.", 0, 0, 12, 56, ui_layout::kClientW - 24, 20, -1);
    make(L"STATIC", L"RE7 folder:", 0, 0, 12, 92, 104, 20, -1);
    g.gamedir = make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 120, 88, 436, 24, IDC_GAMEDIR);
    make(L"BUTTON", L"Browse...", BS_PUSHBUTTON | tab, 0, 564, 87, 88, 26, IDC_BROWSE);
    make(L"BUTTON", L"Detect", BS_PUSHBUTTON | tab, 0, 660, 87, 88, 26, IDC_DETECT);
    make(L"STATIC", L"RE7 saves:", 0, 0, 12, 128, 104, 20, -1);
    g.savedir = make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 120, 124, 532, 24, IDC_SAVEDIR);
    make(L"BUTTON", L"Detect", BS_PUSHBUTTON | tab, 0, 660, 123, 88, 26, IDC_SAVE_DETECT);
    make(L"STATIC", widen(ui_theme::re8_folder_label()).c_str(), 0, 0, 12, 164, 104, 20, -1);
    make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 120, 160, 436, 24, IDC_RE8_DIR);
    make(L"BUTTON", L"Browse...", BS_PUSHBUTTON | tab, 0, 564, 159, 88, 26, IDC_RE8_BROWSE);
    make(L"BUTTON", L"Detect", BS_PUSHBUTTON | tab, 0, 660, 159, 88, 26, IDC_RE8_DETECT);
    make(L"STATIC", L"Mod files:", 0, 0, 12, 208, 104, 20, -1);
    make(L"BUTTON", L"Open data folder", BS_PUSHBUTTON | tab, 0, 120, 203, 150, 28, IDC_OPEN_DATA);
    make(L"STATIC", L"debug.json and the script's settings. \"Report a bug\" collects them for you.", 0, 0, 282, 208, ui_layout::kClientW - 12 - 282, 20, -1);
    make(L"STATIC", L"For testers:", 0, 0, 12, 246, 104, 20, -1);
    // (12.54, 4 Dec: "mark it as a developer tool in the exe with a seperate button to the side where the testers can install it automatically"; 13.15: smaller)
    make(L"BUTTON", L"Developer probe...", BS_PUSHBUTTON | tab, 0, 120, 243, 124, 24, IDC_PROBE);
    make(L"BUTTON", L"Back", BS_PUSHBUTTON | tab, 0, 12, 288, 100, 30, IDC_SET_BACK);
    // (13.17; 13.55: two tabs) THE BALANCING PAGE (docs/BALANCING.md): the heading, the switch, the tabs and Back are on both
    {
        constexpr int kW = ui_layout::kClientW - 24, kEnemyX = 270, kBossX = 520;
        g_page_new = kPageBalBoth;
        g.bal_head = make(L"STATIC", widen(balance_heading()).c_str(), 0, 0, 12, 18, kW, 32, -1);
        make(L"STATIC", widen(balance_text()).c_str(), 0, 0, 12, 54, kW, 40, IDC_BAL_TEXT);
        make(L"BUTTON", widen(balance_switch_label()).c_str(), BS_AUTOCHECKBOX | tab, 0, 12, 100, kW, 22, IDC_BAL_SWITCH);
        make(L"BUTTON", widen(balance_tab_presets()).c_str(), BS_OWNERDRAW | tab, 0, 12, 134, 120, 28, IDC_BAL_TAB_PRESETS);
        make(L"BUTTON", widen(balance_tab_advanced()).c_str(), BS_OWNERDRAW | tab, 0, 138, 134, 120, 28, IDC_BAL_TAB_ADV);
        make(L"BUTTON", widen(balance_tab_bosses()).c_str(), BS_OWNERDRAW | tab, 0, 264, 134, 120, 28, IDC_BAL_TAB_BOSS);
        make(L"BUTTON", widen(balance_tab_supplies()).c_str(), BS_OWNERDRAW | tab, 0, 390, 134, 150, 28, IDC_BAL_TAB_SUP);  // (13.998)
        make(L"BUTTON", widen(balance_tab_dlcs()).c_str(), BS_OWNERDRAW | tab, 0, 546, 134, 120, 28, IDC_BAL_TAB_DLC);  // (13.107)

        g_page_new = kPageBalPresets;
        make(L"STATIC", L"Preset:", 0, 0, 12, 184, 104, 20, -1);
        HWND c = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | tab, 0, 120, 180, 260, 160, IDC_BAL_PRESET);
        (void)c;  // (filled by show_balance)
        make(L"STATIC", L"", 0, 0, 120, 216, kW - 108, 56, IDC_BAL_NOTE);
        make(L"STATIC", L"", 0, 0, 120, 280, kW - 108, 96, IDC_BAL_SUM);
        make(L"STATIC", L"Save as:", 0, 0, 12, 388, 104, 20, -1);  // (13.65) presets of your own
        SendMessageW(make(L"EDIT", L"", ES_AUTOHSCROLL | tab, WS_EX_CLIENTEDGE, 120, 384, 260, 26, IDC_BAL_NAME), EM_SETLIMITTEXT, kBalanceSavedNameMax, 0);
        make(L"BUTTON", L"Save", BS_PUSHBUTTON | tab, 0, 390, 383, 90, 28, IDC_BAL_SAVE);
        make(L"BUTTON", L"Delete this preset", BS_PUSHBUTTON | tab, 0, 490, 383, 170, 28, IDC_BAL_DEL);

        g_page_new = kPageBalAdvanced;
        make(L"STATIC", L"Enemies", 0, 0, kEnemyX, 176, 200, 20, -1);
        make(L"STATIC", L"Boss fights", 0, 0, kBossX, 176, 200, 20, -1);
        auto box = [&](int i, int x, int y, int w) {
            make(L"EDIT", L"", ES_AUTOHSCROLL | ES_NUMBER | tab, WS_EX_CLIENTEDGE, x, y, 48, 24, IDC_BAL_EDIT + i);
            make(L"STATIC", L"", 0, 0, x + 56, y + 4, w, 20, IDC_BAL_HINT + i);
        };
        int y = 198;
        for (int i = 0; i < 4; ++i, y += 32) {  // damage, damage taken, stagger, speed: enemies and bosses side by side
            make(L"STATIC", widen(kBalanceFields[i].label).c_str(), 0, 0, 12, y + 4, kEnemyX - 20, 20, -1);
            box(i, kEnemyX, y, 180);
            box(kBalBossHits + i, kBossX, y, 172);
        }
        for (const int i : {static_cast<int>(kBalMore), static_cast<int>(kBalPause)}) {
            make(L"STATIC", widen(kBalanceFields[i].label).c_str(), 0, 0, 12, y + 4, kEnemyX - 20, 20, -1);
            box(i, kEnemyX, y, 400);
            y += 32;
        }
        y += 32;  // (13.998: the row of the supplies, which have a tab of their own now)
        make(L"BUTTON", widen(balance_team_label()).c_str(), BS_AUTOCHECKBOX | tab, 0, 12, y + 4, kW, 22, IDC_BAL_TEAM);
        make(L"BUTTON", widen(balance_reset_button()).c_str(), BS_PUSHBUTTON | tab, 0, 124, y + 40, 220, 30, IDC_BAL_RESET);
        g_page_new = kPageBalBosses;  // (13.63)
        make(L"STATIC", L"How tough", 0, 0, kEnemyX, 176, 200, 20, -1);
        make(L"STATIC", L"How hard he or she hits", 0, 0, kBossX, 176, 200, 20, -1);
        for (int b = 0; b < kBalanceBosses; ++b) {
            const int i = kBalEachBoss + 2 * b, by = 198 + 32 * b;
            make(L"STATIC", widen(kBalanceFields[i].label).c_str(), 0, 0, 12, by + 4, kEnemyX - 20, 20, -1);
            box(i, kEnemyX, by, 180);
            box(i + 1, kBossX, by, 172);
        }
        make(L"STATIC", widen(balance_bosses_note()).c_str(), 0, 0, 12, 198 + 32 * kBalanceBosses + 6, kW, 40, -1);
        make(L"BUTTON", widen(balance_reset_button()).c_str(), BS_PUSHBUTTON | tab, 0, 124, y + 40, 220, 30, IDC_BAL_RESET2);
        g_page_new = kPageBalDlcs;  // (13.107)
        make(L"STATIC", L"How tough", 0, 0, kEnemyX, 176, 200, 20, -1);
        make(L"STATIC", L"How hard they hit", 0, 0, kBossX, 176, 200, 20, -1);
        for (int b = 0; b < kBalanceDlcs; ++b) {
            const int i = kBalEachDlc + 2 * b, by = 198 + 32 * b;
            make(L"STATIC", widen(kBalanceFields[i].label).c_str(), 0, 0, 12, by + 4, kEnemyX - 20, 20, -1);
            box(i, kEnemyX, by, 180);
            box(i + 1, kBossX, by, 172);
        }
        make(L"STATIC", widen(balance_dlcs_note()).c_str(), 0, 0, 12, 198 + 32 * kBalanceDlcs + 6, kW, 40, -1);
        make(L"BUTTON", widen(balance_reset_button()).c_str(), BS_PUSHBUTTON | tab, 0, 124, y + 40, 220, 30, IDC_BAL_RESET4);
        g_page_new = kPageBalSupplies;  // (13.998)
        make(L"STATIC", L"Supplies you find", 0, 0, 12, 176, 300, 20, -1);
        make(L"STATIC", L"Players and Molded", 0, 0, 372, 176, 300, 20, -1);
        int sy = 198;
        for (const int i : {static_cast<int>(kBalAmmo), static_cast<int>(kBalHandgun), static_cast<int>(kBalShotgun), static_cast<int>(kBalMagnum), static_cast<int>(kBalMachineGun), static_cast<int>(kBalGrenades),
                            static_cast<int>(kBalHeal), static_cast<int>(kBalCraft)}) {
            make(L"STATIC", widen(kBalanceFields[i].label).c_str(), 0, 0, 12, sy + 4, 140, 20, -1);
            box(i, 154, sy, 152);
            sy += 32;
        }
        sy = 198;
        for (const int i : {static_cast<int>(kBalBleed), static_cast<int>(kBalReviveTime), static_cast<int>(kBalReviveHealth), static_cast<int>(kBalFriendly), static_cast<int>(kBalGrab)}) {
            make(L"STATIC", widen(kBalanceFields[i].label).c_str(), 0, 0, 372, sy + 4, 166, 20, -1);
            box(i, 540, sy, ui_layout::kClientW - 12 - 596);
            sy += 32;
        }
        make(L"BUTTON", widen(balance_both_label()).c_str(), BS_AUTOCHECKBOX | tab, 0, 372, sy + 4, ui_layout::kClientW - 12 - 372, 22, IDC_BAL_BOTH);
        make(L"BUTTON", widen(balance_reset_button()).c_str(), BS_PUSHBUTTON | tab, 0, 124, y + 40, 220, 30, IDC_BAL_RESET3);
        g_page_new = kPageBalBoth;
        make(L"BUTTON", L"Back", BS_PUSHBUTTON | tab, 0, 12, y + 40, 100, 30, IDC_BAL_BACK);
    }
    // THE BIORAND 7 PAGE (the red menu in the top right; 13.55: it works): what to do, "Add seed ZIP...", "Remove seed", and which seed is in (on_seed_add).
    g_page_new = 3;
    g.br_head = make(L"STATIC", widen(seed_page_heading()).c_str(), 0, 0, 12, 18, ui_layout::kClientW - 24, 32, IDC_BR_HEAD);
    make(L"STATIC", widen(seed_page_text()).c_str(), 0, 0, 12, 54, ui_layout::kClientW - 24, 36, IDC_BR_TEXT);
    // (13.66) the page as three steps
    make(L"BUTTON", widen(seed_site_button()).c_str(), BS_PUSHBUTTON | tab, 0, 12, 100, 230, 30, IDC_BR_SITE);
    make(L"STATIC", widen(seed_site_note()).c_str(), 0, 0, 254, 98, ui_layout::kClientW - 266, 34, IDC_BR_NOTE);
    make(L"BUTTON", widen(seed_add_button()).c_str(), BS_PUSHBUTTON | tab, 0, 12, 140, 230, 30, IDC_BR_ADD);
    make(L"STATIC", widen(seed_add_note()).c_str(), 0, 0, 254, 147, ui_layout::kClientW - 266, 18, IDC_BR_NOTE);
    make(L"STATIC", L"", SS_NOPREFIX | SS_ENDELLIPSIS, 0, 254, 177, ui_layout::kClientW - 266 - 108, 18, IDC_BR_FOUND);
    make(L"BUTTON", L"Use it", BS_PUSHBUTTON | tab, 0, ui_layout::kClientW - 12 - 100, 172, 100, 26, IDC_BR_USE);
    make(L"STATIC", widen(seed_others_note()).c_str(), 0, 0, 12, 204, ui_layout::kClientW - 24, 34, IDC_BR_NOTE);
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 12, 250, ui_layout::kClientW - 24 - 172, 24, IDC_BR_ACT);
    make(L"BUTTON", L"", BS_PUSHBUTTON | tab, 0, ui_layout::kClientW - 12 - 164, 248, 164, 28, IDC_BR_ACT_BTN);
    for (int i = 0; i < 3; ++i) make(L"STATIC", L"", SS_OWNERDRAW, 0, 12, 280 + 26 * i, ui_layout::kClientW - 24 - 172, 22, IDC_BR_HOST + i);
    make(L"STATIC", L"", SS_NOPREFIX, 0, 12, 368, ui_layout::kClientW - 24, 120, IDC_BR_STATUS);
    make(L"BUTTON", widen(seed_remove_button()).c_str(), BS_PUSHBUTTON | WS_DISABLED | tab, 0, 12, 496, 140, 30, IDC_BR_REMOVE);
    g_yoff = ui_layout::kTopBand;
    g_page_new = 1;

    // (13.108) what the new window has besides
    for (const auto& n : {std::pair<int, const wchar_t*>{IDC_NAV_CHAR, L"Character"}, {IDC_NAV_BAL, L"Balancing"}, {IDC_NAV_RULES, L"Rules"}, {IDC_NAV_SAVES, L"Saves"}, {IDC_WIN_MIN, L"Minimise"}, {IDC_WIN_MAX, L"Maximise"}, {IDC_WIN_CLOSE, L"Close"}})
        make(L"BUTTON", n.second, BS_OWNERDRAW | (n.first < IDC_WIN_MIN ? tab : 0), 0, 0, 0, 10, 10, n.first);
    for (int i = 0; i < 4; ++i) make(L"BUTTON", L"", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CHIP + i);
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 0, 0, 10, 10, IDC_STATE);
    make(L"LISTBOX", L"", LBS_NOINTEGRALHEIGHT | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | WS_VSCROLL | tab, 0, 0, 0, 10, 10, IDC_CHAR_LIST);
    SendDlgItemMessageW(g.hwnd, IDC_CHAR_LIST, LB_SETITEMHEIGHT, 0, S(26));
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 0, 0, 10, 10, IDC_CHAR_PIC);  // (13.111)
    make(L"BUTTON", L"Add your own pictures...", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CHAR_DIR);
    make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | tab, 0, 0, 0, 10, 200, IDC_CHAR_WHO);  // (13.199)
    voice_make_page();  // (13.207)

    // (13.129) the rank card
    make(L"BUTTON", L"Rank card", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_NAV_CARD);
    make(L"BUTTON", L"Badges", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB1);
    make(L"BUTTON", L"Together", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB6);  // (13.149)
    make(L"BUTTON", L"Versus", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB7);
    make(L"BUTTON", L"Steam", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB8);
    make(L"BUTTON", L"Show RE8's", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_STEAM_GAME);
    for (int i = 0; i < kSteamButtons; ++i) make(L"BUTTON", (L"Steam achievement " + std::to_wstring(i + 1)).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_STEAM + i);
    make(L"BUTTON", L"RE8", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB5);  // (13.142)
    make(L"BUTTON", L"Cassette", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB2);
    for (const int id : {IDC_CARD_TOP, IDC_TAPE_BIG, IDC_THEIR}) make(L"STATIC", L"", SS_OWNERDRAW, 0, 0, 0, 10, 10, id);
    for (int i = 0; i < static_cast<int>(badges().size()); ++i) make(L"BUTTON", widen(badges()[static_cast<size_t>(i)].name).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_BADGE + i);
    static const wchar_t* const kParts[] = {L"Plastic", L"Label", L"Stripe", L"Reels", L"Label line"};
    for (int row = 0; row < 5; ++row) {
        make(L"STATIC", kParts[row], 0, 0, 0, 0, 10, 10, IDC_SWATCH_LBL + row);
        if (row == 4) break;
        for (int i = 0; i < 6; ++i) make(L"BUTTON", (std::wstring(kParts[row]) + L" colour " + std::to_wstring(i + 1)).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_SWATCH + row * 6 + i);
        make(L"BUTTON", L"More...", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_SWATCH_MORE + row);
    }
    make(L"EDIT", L"", ES_AUTOHSCROLL | tab, 0, 0, 0, 10, 10, IDC_TAPE_LINE);
    SendDlgItemMessageW(g.hwnd, IDC_TAPE_LINE, EM_LIMITTEXT, kTapeLineMax, 0);
    make(L"STATIC", L"", 0, 0, 0, 0, 10, 10, IDC_TAPE_HEAD);
    make(L"STATIC", L"", 0, 0, 0, 0, 10, 10, IDC_CARD_HINT);
    make(L"STATIC", L"It counts only while this window is open.", 0, 0, 0, 0, 10, 10, IDC_CARD_NOTE);
    for (int i = 0; i < static_cast<int>(kTapesMax); ++i) make(L"BUTTON", (L"Saved tape " + std::to_wstring(i + 1)).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE + i);
    make(L"BUTTON", L"Use this tape", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_USE);
    make(L"BUTTON", L"Save as a new tape", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_SAVE);
    make(L"BUTTON", L"Delete", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_DEL);
    make(L"BUTTON", L"Show the other players' pictures and colours", BS_AUTOCHECKBOX | tab, 0, 0, 0, 10, 10, IDC_OTHER_TAPES);
    make(L"BUTTON", L"Pictures", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB4);  // (13.132)
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 0, 0, 10, 10, IDC_TAPE_BIG3);
    make(L"STATIC", L"", 0, 0, 0, 0, 10, 10, IDC_PIC_NOTE);
    make(L"BUTTON", L"Use this tape", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_USE3);
    make(L"BUTTON", L"Save as a new tape", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_SAVE3);
    for (int i = 0; i <= static_cast<int>(pictures().size()); ++i) make(L"BUTTON", (L"Picture: " + (i ? widen(pictures()[static_cast<size_t>(i - 1)].name) : std::wstring(L"none"))).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_PIC + i);
    make(L"BUTTON", L"Extras", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_CARD_TAB3);  // (13.131)
    make(L"STATIC", L"", SS_OWNERDRAW, 0, 0, 0, 10, 10, IDC_TAPE_BIG2);
    make(L"STATIC", L"", 0, 0, 0, 0, 10, 10, IDC_EXTRA_NOTE);
    make(L"STATIC", L"Finishes", 0, 0, 0, 0, 10, 10, IDC_FINISH_HEAD);
    make(L"STATIC", L"Stickers, three at most: click one or pull it onto the cassette. The mouse wheel turns it; pull it off to remove it.", 0, 0, 0, 0, 10, 10, IDC_STICKER_HEAD);
    for (const int id : {IDC_TAPE_BIG, IDC_TAPE_BIG2}) install_big_tape(GetDlgItem(g.hwnd, id));  // (13.147)
    for (int i = 0; i < static_cast<int>(finishes().size()); ++i) make(L"BUTTON", (L"Finish: " + widen(finishes()[static_cast<size_t>(i)].name)).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_FINISH + i);
    for (int i = 1; i < static_cast<int>(stickers().size()); ++i) make(L"BUTTON", (L"Sticker: " + widen(stickers()[static_cast<size_t>(i)].name)).c_str(), BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_STICKER + i);
    make(L"BUTTON", L"Use this tape", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_USE2);
    make(L"BUTTON", L"Save as a new tape", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_TAPE_SAVE2);
    make(L"BUTTON", L"Back to Play", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_THEIR_BACK);
    make(L"BUTTON", L"More achievements", BS_OWNERDRAW | tab, 0, 0, 0, 10, 10, IDC_THEIR_MORE);  // (13.149)

    EnumChildWindows(g.hwnd, set_font_proc, 0);
    if (g.font_title) {
        SendMessageW(g.re8_head, WM_SETFONT, reinterpret_cast<WPARAM>(g.font_title), TRUE);
        SendMessageW(g.br_head, WM_SETFONT, reinterpret_cast<WPARAM>(g.font_title), TRUE);
        SendMessageW(g.bal_head, WM_SETFONT, reinterpret_cast<WPARAM>(g.font_title), TRUE);
        SendMessageW(g.set_head, WM_SETFONT, reinterpret_cast<WPARAM>(g.font_title), TRUE);
    }

    // (12.31) what moves or stretches when the window is made bigger (the numbers above already include kExtraW, so these are the controls that reach the
    // right edge): wider ones grow, buttons at the edge move, the log grows both ways. Everything else stays where it was made.
    for (const int id : {IDC_CONN_NOTE, IDC_STEAM_ID, IDC_NAME, IDC_LOG_LAST, IDC_SAVES_NOTE, IDC_LOC_LAYOUT, IDC_STORY, IDC_ST_HOOK, IDC_ST_PEER, IDC_ST_LOCAL, IDC_ST_REMOTE, IDC_ST_PKTS, IDC_ST_SAVE,
                         IDC_UPD_ST, IDC_DEATH_MODE, IDC_DEATH_NOTE, IDC_STRIP_NOTE, IDC_RE8_HEAD, IDC_RE8_TEXT, IDC_RE8_HINT, IDC_RE8_STATUS, IDC_RE8_UPD, IDC_RE8_NOTE, IDC_RE8_NEWS_LBL, IDC_RE8_NEWS, IDC_BR_HEAD, IDC_BR_TEXT, IDC_BR_STATUS, IDC_BR_FOUND, IDC_BR_ACT, IDC_BR_HOST, IDC_ROW_BAR, IDC_UPD_BAR,
                         IDC_BAL_TEXT, IDC_BAL_NOTE, IDC_BAL_SUM})
        anchor_id(id, A_W);
    for (const int id : {IDC_CREDIT, IDC_GIVE_HOST, IDC_LEAVE, IDC_LOBBY4, IDC_INVITE, IDC_STEAM_PICK, IDC_UPD_BTN, IDC_ALPHA_BTN, IDC_SETTINGS, IDC_TAB_BIORAND, IDC_RE8_CHECK, IDC_RE8_BUG, IDC_FUT_VR_LINK, IDC_BR_USE, IDC_BR_ACT_BTN, IDC_ROW_BTN}) anchor_id(id, A_X);
    for (int i = 1; i < 3; ++i) anchor_id(IDC_BR_HOST + i, A_W);  // (13.66)
    anchor_id(IDC_LOG, A_W | A_H);
    (void)header_line;
    place_controls();  // (13.108) where everything is now
}

// (12.31) Shows one page (1 = Resident Evil 7, 2 = Resident Evil 8, 3 = BioRand 7): the controls of the other pages are hidden. update_enabled() hides the half of the connection rows that does not apply, so it runs
// after the controls are shown again.
void show_page(int page, bool refresh) {
    if (page == kPageLog && g.page != kPageLog) g.page_before = g.page;  // where "Hide log" goes back to
    g.log_shown = page == kPageLog;
    SetDlgItemTextW(g.hwnd, IDC_LOG_BTN, g.log_shown ? L"Hide log" : L"Show log");
    g.page = page;
    for (const auto& it : g_items) {
        if (it.page == 0) continue;
        const bool here = it.page == page || (it.page == kPageBalBoth && (page == kPageBalPresets || page == kPageBalAdvanced || page == kPageBalBosses || page == kPageBalSupplies || page == kPageBalDlcs)) || (it.page == kPageCardBoth && (page == kPageCard || page == kPageTape || page == kPageExtras || page == kPagePics || badge_page(page))) || (it.page == kPageBadgesBoth && badge_page(page));  // (13.55, 13.129, 13.142)
        ShowWindow(it.hw, here ? SW_SHOW : SW_HIDE);
    }
    if (page == 2 && g_host_os != HostOs::Linux) {  // the Steam launch option is a Linux / SteamOS step: nothing of it is shown on Windows
        ShowWindow(GetDlgItem(g.hwnd, IDC_RE8_COPY), SW_HIDE);
        ShowWindow(GetDlgItem(g.hwnd, IDC_RE8_NOTE), SW_HIDE);
    }
    if (refresh && (page == 1 || page == kPageChar || page == kPageRules)) {
        update_enabled();
        update_death_ui();
    }
    update_char_who();  // (13.199)
    show_if(IDC_UPD_BAR, false);
    if (page == 1 && !refresh) for (const int id : {IDC_ROW_BAR, IDC_ROW_BTN}) show_if(id, false);
    show_seed_status(g.engine.status());  // (13.66) not every control of the page has something to say now
    update_vr_link();  // (12.41) the page's own controls were all shown above; the VR Reloaded button is only for a ticked VR box
    make_brushes();  // (13.108: Resident Evil 8 has its own colours) (12.31) the line under the tabs and the rings / ticks of the boxes take the shown tab's colour
    InvalidateRect(GetDlgItem(g.hwnd, IDC_TAB_RE7), nullptr, TRUE);
    InvalidateRect(GetDlgItem(g.hwnd, IDC_TAB_RE8), nullptr, TRUE);
    InvalidateRect(GetDlgItem(g.hwnd, IDC_TAB_BIORAND), nullptr, TRUE);
    InvalidateRect(GetDlgItem(g.hwnd, IDC_SETTINGS), nullptr, TRUE);

    RedrawWindow(g.hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

// Full screen: the window loses its title bar and borders and covers the screen it is on; leaving puts back the style and the place it had.
void set_fullscreen(bool on) {
    if (on == g.fullscreen || g.hwnd == nullptr) return;
    if (on) {
        g.saved_style = GetWindowLongPtrW(g.hwnd, GWL_STYLE);
        g.saved_place.length = sizeof(g.saved_place);
        GetWindowPlacement(g.hwnd, &g.saved_place);
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoW(MonitorFromWindow(g.hwnd, MONITOR_DEFAULTTONEAREST), &mi)) return;
        SetWindowLongPtrW(g.hwnd, GWL_STYLE, g.saved_style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW));
        SetWindowPos(g.hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrW(g.hwnd, GWL_STYLE, g.saved_style);
        SetWindowPlacement(g.hwnd, &g.saved_place);
        SetWindowPos(g.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    g.fullscreen = on;
    relayout();
}

constexpr UINT kMsgStartup = WM_APP + 1;

// (13.136) a session that somebody is in: another player is connected, or a game is running with it (not Ethan's friend: nobody else loses anything)
bool session_would_be_missed() {
    if (g_demo || !g.ui_running) return false;
    if (g.local_on) return re7_process_there();
    const Status st = g.engine.status();
    return st.running && g.running_mode == Mode::Network && (st.peer_active || st.lobby_rows.size() > 1 || st.game_hooked);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case kMsgStartup: {
            if (g_demo) return 0;  // (13.108)
            apply_channel(true);  // (10.24) which channel and build this exe is, for the script (its panel and the debug file say it)
            // (13.14) the whole install after an update and for a new launcher however it got here; every other time the files are compared, and replaced when they are old
            fs::path game;
            if (game_dir_ok(game)) keep_mod_current(game, wcsstr(GetCommandLineW(), L"--updated") != nullptr ? KeepWhen::Updated : KeepWhen::Opened);
            if (game_dir_ok(game)) other_mods_ok(game, false);  // (13.999994)
            look_for_seed(false);  // (13.55) a BioRand seed in the game folder
            return 0;
        }
        case WM_CREATE: {
            g.hwnd = hwnd;
            g_host_os = detect_host_os();  // (12.31, 29 Nov) before the controls: the Resident Evil 8 page says which system it installs for
            create_controls();
            load_ini();
            g_other_tapes = GetPrivateProfileIntW(L"re7mp", L"other_tapes", 1, ini_path().c_str()) != 0;  // (13.129)
            CheckDlgButton(hwnd, IDC_OTHER_TAPES, g_other_tapes ? BST_CHECKED : BST_UNCHECKED);
            card_start();
            draft_shown();
            if (!g_demo) autofill_re8_id();  // (12.41) the Resident Evil 8 page's SteamID64 box follows your own id
            update_re8_status();
            DragAcceptFiles(hwnd, TRUE);  // (13.66) a seed ZIP on the BioRand page
            g.controls_ready = true;  // (12.31) from here on WM_SIZE lays the window out
            apply_theme();            // (12.31) the colours (load_ini read the mode), and the title bar
            show_page(1, false);      // hides the Resident Evil 8 tab; update_enabled() runs at the end of this handler
            relayout();
            fs::path existing;
            if (!g_demo && !game_dir_ok(existing)) detect_game(true);
            if (!g_demo && (re8_dir_text().empty() || !looks_like_re8(fs::path(re8_dir_text())))) detect_re8_game(true);  // (12.31, 30 Nov) the same for Resident Evil Village: nothing is said when it is not found (the RE8 page says what to do)
            update_re8_status();
            if (!g_demo) fix_save_dir_for_active_account();
            if (!g_demo && get_text(g.savedir).empty()) detect_save_dir(true);
            if (!g_demo && get_text(g.savedir).empty()) {  // no Steam save folder found: nothing to share, so it starts off
                log_line("Co-op saves cannot be kept separate yet: no Steam save folder was found" + (g_save_dir_why.empty() ? std::string() : " (" + g_save_dir_why + ")") +
                         " (start RE7 once, then open Settings and press Detect).");
            }
            fs::path game;
            if (game_dir_ok(game)) {
                log_line("RE7 folder: " + game.u8string());
                probe_auto_update(game);  // (12.65) the developer probe kept up to date when the ini says it is used
            } else {
                log_line("Your RE7 folder was not found: open Settings, then press Browse.");
            }
            log_line(std::string("Molded Together Launcher v") + kReleaseVersion + " (protocol " +
                     std::to_string(static_cast<int>(kProtocolVersion)) + ")");
            if (!g_alpha.note.empty()) log_line(g_alpha.note);  // (10.24)
            if (g_alpha.on) log_line("Alpha channel: ON (" + exe_name() + ", build " + exe_build() + ", source github.com/" + g_alpha.repo + "). \"Leave the alpha...\" goes back to the normal releases.");
            {  // (10.25) a "coming later" box ticked from last time: said once, so "it did nothing" has its reason in the log
                const std::string fut = future_startup_line(IsDlgButtonChecked(g.hwnd, IDC_FUT_VR) == BST_CHECKED);
                if (!fut.empty()) log_line(fut);
            }
            {
                wchar_t me[MAX_PATH * 2];
                const DWORD len = GetModuleFileNameW(nullptr, me, static_cast<DWORD>(sizeof(me) / sizeof(me[0])));
                cleanup_old_exe(fs::path(std::wstring(me, len)));  // the previous version, left by the last update
                if (wcsstr(GetCommandLineW(), L"--updated") != nullptr) {
                    log_line(std::string("Updated: this is now version ") + kReleaseVersion + ".");
                }
                PostMessageW(hwnd, kMsgStartup, 0, 0);  // 9.45: the script follows the program (see below)
                wchar_t opt[16];
                GetPrivateProfileStringW(L"re7mp", L"include_prerelease", L"0", opt, 16, ini_path().c_str());
                upd.include_prerelease = lstrcmpiW(opt, L"1") == 0;  // for playtesters only: not offered in the window
                GetPrivateProfileStringW(L"re7mp", L"reframework_files", L"all", opt, 16, ini_path().c_str());
                upd.refw_dll_only = lstrcmpiW(opt, L"dll") == 0;     // "dll" = only dinput8.dll, not the whole package
            }
            if (!g_demo && IsDlgButtonChecked(g.hwnd, IDC_UPD_AUTO) == BST_CHECKED) start_update_check();
            if (!g_demo && IsDlgButtonChecked(g.hwnd, IDC_RE8_AUTO) == BST_CHECKED) start_re8_check();  // (12.31, 30 Nov) one small request: the newest Resident Evil 8 co-op release, for the Updates row of its page
            log_line("Tip: Ethan's friend needs no second player and no network. Start it, run RE7, load a save, and your friend should walk up to you; \"Appear as\" is what it looks like.");
            update_enabled();
            if (!g_demo && steam_selected()) start_steam_listening();  // (12.35) so a friend's "Join Game" can reach this window
            SetTimer(hwnd, kTimerId, 200, nullptr);
            load_met_names();  // (13.103)
            g_watch.window.step = "its messages";
            g_watch.start(recordings_dir(), memory_words);
            return 0;
        }
        case kMsgFriends:
            show_friends_menu();
            return 0;
        case WM_DROPFILES:  // (13.66)
            on_seed_drop(reinterpret_cast<HDROP>(wp));
            return 0;
        case kMsgSeedJob:  // (13.55)
            seed_job_done(std::unique_ptr<SeedJob>(reinterpret_cast<SeedJob*>(lp)));
            return 0;
        case kMsgListen:  // (12.35)
            show_listen_result();
            return 0;
        case WM_SIZE:  // (12.31) the window is resizable
            if (wp != SIZE_MINIMIZED) relayout();
            return 0;
        case WM_NCCALCSIZE:  // (13.108) no title bar or frame of the system's: the whole window is ours (it still snaps, has its shadow and its animations)
            if (wp && !g.fullscreen) {
                if (IsZoomed(hwnd)) {  // a maximised window reaches over the screen's edges by the width of its frame
                    auto& r = reinterpret_cast<NCCALCSIZE_PARAMS*>(lp)->rgrc[0];
                    const int pad = GetSystemMetrics(SM_CXPADDEDBORDER), fx = GetSystemMetrics(SM_CXSIZEFRAME) + pad, fy = GetSystemMetrics(SM_CYSIZEFRAME) + pad;
                    r.left += fx, r.right -= fx, r.top += fy, r.bottom -= fy;
                }
                return 0;
            }
            break;
        case WM_NCHITTEST: {
            if (g.fullscreen) break;
            RECT r{};
            GetWindowRect(hwnd, &r);
            const int x = static_cast<short>(LOWORD(lp)), y = static_cast<short>(HIWORD(lp)), e = S(6);
            if (!IsZoomed(hwnd)) {
                const bool l = x < r.left + e, rt = x >= r.right - e, t = y < r.top + e, b = y >= r.bottom - e;
                if (t) return l ? HTTOPLEFT : rt ? HTTOPRIGHT : HTTOP;
                if (b) return l ? HTBOTTOMLEFT : rt ? HTBOTTOMRIGHT : HTBOTTOM;
                if (l) return HTLEFT;
                if (rt) return HTRIGHT;
            }
            return y < r.top + S(shell::kTitleH) ? HTCAPTION : HTCLIENT;
        }
        case WM_NCACTIVATE: return TRUE;  // (nothing of the system's to draw)
        case WM_GETMINMAXINFO: {  // (12.31) not smaller than the laid-out size (with the log at its shortest)
            auto* mm = reinterpret_cast<MINMAXINFO*>(lp);
            RECT r{0, 0, S(shell::kW), S(shell::kH)};
            mm->ptMinTrackSize.x = r.right - r.left;
            mm->ptMinTrackSize.y = r.bottom - r.top;
            return 0;
        }
        case WM_ENTERSIZEMOVE: g_sizing = true; break;  // (13.143)
        case WM_EXITSIZEMOVE:
            g_sizing = false;
            if (g_bd_rough) {
                g_bd_rough = false, g_bd.page = -1;
                RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
            }
            break;
        case WM_ERASEBKGND: {
            if (!g.br_window) break;
            RECT rc{};
            GetClientRect(hwnd, &rc);
            BitBlt(reinterpret_cast<HDC>(wp), 0, 0, rc.right, rc.bottom, backdrop().dc, 0, 0, SRCCOPY);  // (13.108)
            return 1;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            if (!g.br_window || !g.br_edit || !g.br_border) break;
            const LRESULT r = control_colors(msg, reinterpret_cast<HDC>(wp), reinterpret_cast<HWND>(lp));
            if (r) return r;
            break;
        }
        case WM_DRAWITEM: {
            const auto* d = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
            if (d && d->CtlType == ODT_STATIC && d->CtlID == IDC_STATE) {  // (13.108)
                draw_state(d);
                return TRUE;
            }
            if (d && d->CtlType == ODT_STATIC && d->CtlID == IDC_CHAR_PIC) {  // (13.111)
                draw_char_photo(d);
                return TRUE;
            }
            if (d && d->CtlType == ODT_LISTBOX && d->CtlID == IDC_CHAR_LIST) {
                draw_char_row(d);
                return TRUE;
            }
            if (d && d->CtlType == ODT_STATIC && draw_card_item(d)) return TRUE;  // (13.129)
            if (d && d->CtlType == ODT_STATIC) {  // (13.66)
                draw_bar(d);
                return TRUE;
            }
            if (d && d->CtlType == ODT_BUTTON) {
                draw_owner_button(d);
                return TRUE;
            }
            if (d && d->CtlType == ODT_LISTBOX && d->CtlID == IDC_ST_REMOTE) {  // (13.24)
                draw_slot(d);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wp);
            if (voice_command(id, HIWORD(wp))) return 0;  // (13.207)
            if (g_demo && HIWORD(wp) == BN_CLICKED && demo_blocks(id)) {  // (13.108)
                if (id == IDC_COOP_SAVES) {  // (13.114) the list with made-up saves; (13.184) and what its buttons open
                    demo_coop_saves();
                    return 0;
                }
                if (id == IDC_FUT_VR) { update_vr_link(); return 0; }  // (the switch and its link can be looked at; nothing is installed)
                MessageBoxW(hwnd, L"This is only a preview of the new look: this button does nothing here, so that your game, your saves and Steam are left alone.", L"Design preview", MB_ICONINFORMATION);
                return 0;
            }
            if (id >= IDC_BAL_EDIT && id < IDC_BAL_EDIT + kBalanceCount) {  // (13.55) a number is taken when you leave its box (also by going to the game)
                if (HIWORD(wp) != EN_KILLFOCUS || !g.controls_ready) return 0;
                const int i = id - IDC_BAL_EDIT;
                int n = g.balance.v[i];
                const bool changed = balance_parse(i, narrow(get_text(GetDlgItem(hwnd, id))), n) && n != g.balance.v[i];
                g.balance.v[i] = n;
                show_balance();  // (what was typed may be out of range, or nothing)
                if (changed) {
                    apply_balance(false);
                    save_ini();
                }
                return 0;
            }
            if (((id >= IDC_NAV_CARD && id < 1400) || (id >= IDC_CARD_TAB3 && id < IDC_STEAM + 64)) && card_command(id, HIWORD(wp))) return 0;  // (13.129)
            switch (id) {
                case IDC_BROWSE:
                case IDC_DETECT: {  // (13.14) the folder just picked gets this launcher's script too
                    if (g_installing) break;
                    const std::wstring before = get_text(g.gamedir);
                    if (LOWORD(wp) == IDC_BROWSE) browse_game();
                    else detect_game(false);
                    fs::path game;
                    if (get_text(g.gamedir) != before && game_dir_ok(game)) {
                        keep_mod_current(game, KeepWhen::FolderPicked);
                        other_mods_ok(game, false);  // (13.999994)
                    }
                    break;
                }
                case IDC_MODE_LOOP:
                case IDC_MODE_NET:
                case IDC_TR_HOST:
                case IDC_TR_JOIN:
                case IDC_TR_LOCAL:
                case IDC_TR_STEAM: update_enabled(); if (!g_demo && steam_selected()) start_steam_listening(); break;  // (12.35)
                case IDC_LOC_P1:
                case IDC_LOC_P2:
                case IDC_LOC_P3:
                case IDC_LOC_P4:
                case IDC_LOC_COUNT:
                case IDC_LOC_LAYOUT:
                case IDC_LOC_FPS:
                    if (HIWORD(wp) == CBN_SELCHANGE) on_local_choice(LOWORD(wp));
                    break;
                case IDC_LOC_SHARE:
                case IDC_LOC_LIGHT: on_local_choice(LOWORD(wp)); break;  // (13.994)
                case IDC_STEAM_PICK: start_friends_fetch(); break;
                case IDC_ST_REMOTE:  // (13.24) Kick
                    if (HIWORD(wp) == LBN_SELCHANGE) lobby_row_clicked();
                    break;
                case IDC_INVITE:  // (13.24)
                    g_lobby_invite = true;
                    start_friends_fetch();
                    break;
                case IDC_LOBBY4:  // (13.24) a warning the first time it is ticked
                    if (IsDlgButtonChecked(g.hwnd, IDC_LOBBY4) == BST_CHECKED &&
                        MessageBoxW(g.hwnd,
                                    L"The 4-player lobby is EXPERIMENTAL.\n\n"
                                    L"Leave the Steam ID box empty and press Start to open your lobby. Up to 3 friends can join: invite them with "
                                    L"\"Invite friends...\", or they use Join Game on you in their Steam friends list.\n\n"
                                    L"Players 3 and 4 play along, but not everything reaches them yet, and it is tried far less than two players. "
                                    L"If the host leaves, a joiner picked at random becomes the host.\n\nTurn it on?",
                                    widen(ui_theme::app_title()).c_str(), MB_YESNO | MB_ICONWARNING) != IDYES) {
                        CheckDlgButton(g.hwnd, IDC_LOBBY4, BST_UNCHECKED);
                    }
                    save_ini();
                    update_enabled();
                    break;
                case IDC_BOT_TELE:
                    if (g.ui_running) g.engine.teleport_bot_here();
                    break;
                case IDC_PLAYAS:
                    if (HIWORD(wp) == CBN_SELCHANGE) {
                        if (g.playas_friend) {  // 10.5: Ethan's friend mode: this is the friend's look (the engine says so in the log), not your character
                            if (g.ui_running) g.engine.set_bot_character(friend_look_key());
                        } else {
                            if (g_char_who == 0) apply_character(local_selected());  // (13.199: the others' never into the normal game)
                            apply_local_characters(false);
                        }
                        save_ini();
                    }
                    break;
                case IDC_STORY:
                    apply_story_sync(false);
                    save_ini();
                    break;
                case IDC_ENEMY:  // 10.19
                    apply_enemy_sync(false);
                    save_ini();
                    break;
                case IDC_HEALTHBARS:  // 12.4
                    apply_health_bars(false);
                    save_ini();
                    break;
                case IDC_BOSSBAR:  // 12.176
                    apply_boss_bar(false);
                    save_ini();
                    break;
                case IDC_SPEEDRUN:  // (13.9994)
                    apply_speedrun(false);
                    save_ini();
                    break;
                case IDC_LOG_BTN:
                    set_log_shown(!g.log_shown);
                    save_ini();
                    break;
                case IDC_NAME:
                    if (HIWORD(wp) == EN_CHANGE && g.ui_running) g.engine.set_name(narrow(get_text(g.name)));
                    break;
                case IDC_TAB_RE7: show_page(1); break;  // (12.31)
                case IDC_TAB_RE8: show_page(2); break;
                case IDC_SETTINGS: show_page(4); break;  // (13.15)
                case IDC_NAV_CHAR: case IDC_CHIP: show_page(kPageChar); break;  // (13.108)
                case IDC_NAV_RULES: case IDC_CHIP + 1: show_page(kPageRules); break;
                case IDC_NAV_SAVES: case IDC_CHIP + 3: show_page(kPageSaves); break;
                case IDC_WIN_MIN: ShowWindow(hwnd, SW_MINIMIZE); break;
                case IDC_WIN_MAX: if (g.fullscreen) set_fullscreen(false); else ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE); break;
                case IDC_WIN_CLOSE: PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
                case IDC_CHAR_DIR: open_portraits(); break;  // (13.111)
                case IDC_CHAR_WHO:  // (13.199)
                    if (HIWORD(wp) == CBN_SELCHANGE) show_char_who(static_cast<int>(SendMessageW(reinterpret_cast<HWND>(lp), CB_GETCURSEL, 0, 0)));
                    break;
                case IDC_CHAR_LIST:
                    if (HIWORD(wp) == LBN_SELCHANGE) {
                        const LRESULT row = SendMessageW(reinterpret_cast<HWND>(lp), LB_GETCURSEL, 0, 0);
                        if (row >= 0 && row < static_cast<LRESULT>(character_choices().size()) && !character_open_here(character_choices()[static_cast<size_t>(row)].key)) {  // (13.116) the choice stays where it was
                            const auto& c = character_choices()[static_cast<size_t>(row)];
                            SendMessageW(reinterpret_cast<HWND>(lp), LB_SETCURSEL, static_cast<WPARAM>(SendMessageW(g.playas, CB_GETCURSEL, 0, 0)), 0);
                            log_line(std::string(c.label) + " is locked. To unlock: " + c.locked + ".");
                            redraw_photo();
                            break;
                        }
                        redraw_photo();
                        SendMessageW(g.playas, CB_SETCURSEL, static_cast<WPARAM>(SendMessageW(reinterpret_cast<HWND>(lp), LB_GETCURSEL, 0, 0)), 0);
                        SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(IDC_PLAYAS, CBN_SELCHANGE), reinterpret_cast<LPARAM>(g.playas));
                    }
                    break;
                case IDC_SET_BACK: show_page(g.page_before); break;
                case IDC_NAV_BAL: case IDC_CHIP + 2:
                case IDC_BALANCE:  // (13.17)
                case IDC_BAL_TAB_PRESETS: show_page(kPageBalPresets); break;
                case IDC_BAL_TAB_ADV: show_page(kPageBalAdvanced); break;  // (13.55)
                case IDC_BAL_TAB_BOSS: show_page(kPageBalBosses); break;  // (13.63)
                case IDC_BAL_TAB_SUP: show_page(kPageBalSupplies); break;  // (13.998)
                case IDC_BAL_TAB_DLC: show_page(kPageBalDlcs); break;  // (13.107)
                case IDC_BAL_BACK: show_page(1); break;
                case IDC_TAB_BIORAND: show_page(3); look_for_seed(true); break;  // (12.31, 16:33; 13.55: and which seed is in)
                case IDC_RE8_INSTALL: do_re8_install(); break;  // (12.31, 29 Nov) the Resident Evil 8 page
                case IDC_RE8_START: do_re8_start(); break;
                case IDC_RE8_PAGE: open_re8_page(); break;
                case IDC_RE8_COPY: put_on_clipboard(widen(kRe8LaunchOption)); log_line(std::string("Copied the Steam launch option: ") + kRe8LaunchOption); break;
                case IDC_RE8_MYID: copy_my_steam_id64(); break;   // (12.32)
                case IDC_FUT_VR_LINK: open_vr_reloaded_page(); break;  // (12.41)
                case IDC_RE8_FRIEND:
                    if (HIWORD(wp) == EN_KILLFOCUS) {  // kept when you click away, so it is there next time
                        // (12.41) an id typed in by hand is kept; an emptied box goes back to following your own id
                        const std::wstring typed = get_text(GetDlgItem(g.hwnd, IDC_RE8_FRIEND));
                        g_re8_picked = !typed.empty() && typed != widen(g_my_re8_id);
                        if (typed.empty()) autofill_re8_id();
                        save_ini();
                    }
                    break;
                case IDC_RE8_DIR:  // (12.31, 30 Nov) typing or pasting a folder: the Installed and Updates rows look at it at once
                    if (HIWORD(wp) == EN_CHANGE) update_re8_status();
                    else if (HIWORD(wp) == EN_KILLFOCUS) save_ini();
                    break;
                case IDC_RE8_BROWSE: browse_re8_game(); update_re8_status(); save_ini(); break;
                case IDC_RE8_DETECT: detect_re8_game(false); update_re8_status(); save_ini(); break;
                case IDC_RE8_CHECK: start_re8_check(); break;
                case IDC_RE8_BUG: on_re8_bug_button(); break;  // (13.49)
                case IDC_RE8_AUTO: save_ini(); break;
                case IDC_DEATH_MODE:
                case IDC_DEATH_AUTO:
                    if (id == IDC_DEATH_AUTO || HIWORD(wp) == CBN_SELCHANGE) {
                        update_death_ui();
                        apply_death_options(false);
                        save_ini();
                    }
                    break;
                case IDC_BAL_MAIN:  // (13.9994) the same switch, on the main page
                case IDC_BAL_SWITCH:  // (13.23)
                case IDC_BAL_TEAM:
                case IDC_BAL_RESET:
                case IDC_BAL_RESET2:
                case IDC_BAL_RESET3:
                case IDC_BAL_RESET4:
                case IDC_BAL_BOTH:
                case IDC_BAL_PRESET: {  // (13.55) a preset fills every number; "Custom" goes to where they are typed
                    if (id == IDC_BAL_PRESET && HIWORD(wp) != CBN_SELCHANGE) break;
                    if (id == IDC_BAL_MAIN) CheckDlgButton(g.hwnd, IDC_BAL_SWITCH, IsDlgButtonChecked(g.hwnd, IDC_BAL_MAIN));
                    if (id == IDC_BAL_RESET || id == IDC_BAL_RESET2 || id == IDC_BAL_RESET3 || id == IDC_BAL_RESET4) g.balance = balance_with_preset(g.balance, g.balance.preset);
                    bool custom = false;
                    if (id == IDC_BAL_PRESET) {
                        const int sel = static_cast<int>(SendDlgItemMessageW(g.hwnd, IDC_BAL_PRESET, CB_GETCURSEL, 0, 0));
                        const int built_in = static_cast<int>(kBalancePresets.size()), saved = static_cast<int>(balance_saved().size());
                        custom = sel == built_in + saved;
                        if (sel >= 0 && sel < built_in) g.balance = balance_with_preset(g.balance, sel);
                        else if (sel >= built_in && !custom) {  // (13.65) one of your own
                            const BalanceSaved& s = balance_saved()[sel - built_in];
                            g.balance.preset = s.base;
                            g.balance.v = s.v;
                            SetDlgItemTextW(g.hwnd, IDC_BAL_NAME, widen(s.name).c_str());
                        }
                    }
                    show_balance();
                    if (custom) { show_page(kPageBalAdvanced); break; }
                    apply_balance(false);
                    save_ini();
                    break;
                }
                case IDC_BAL_SAVE: {  // (13.65) presets of your own
                    const std::string typed = narrow(get_text(GetDlgItem(g.hwnd, IDC_BAL_NAME)));
                    const std::string why = balance_save_as(typed, balance_from_ui());
                    if (!why.empty()) { MessageBoxW(g.hwnd, widen("Not saved: " + why + ".").c_str(), L"Balancing", MB_OK | MB_ICONINFORMATION); break; }
                    log_line("Balancing: saved as your own preset \"" + balance_saved_name(typed) + "\".");
                    SetDlgItemTextW(g.hwnd, IDC_BAL_NAME, widen(balance_saved_name(typed)).c_str());
                    show_balance();
                    apply_balance(false);
                    save_ini();
                    break;
                }
                case IDC_BAL_DEL: {
                    const int i = balance_saved_find(g.balance.v);
                    if (i < 0) break;
                    const std::string name = balance_saved()[i].name;
                    if (MessageBoxW(g.hwnd, widen("Delete your preset \"" + name + "\"? Its numbers stay set until you pick another one.").c_str(), L"Balancing", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) break;
                    balance_saved().erase(balance_saved().begin() + i);
                    log_line("Balancing: deleted your preset \"" + name + "\".");
                    show_balance();
                    apply_balance(true);
                    save_ini();
                    break;
                }
                case IDC_SAVE_DETECT: detect_save_dir(false); break;
                case IDC_UPD_BTN: on_update_button(); break;
                case IDC_ALPHA_BTN: on_alpha_button(); break;  // (10.24)
                case IDC_COOP_SAVES: on_coop_saves(); break;  // (12.158)
                case IDC_FRIEND_ADDON: on_friend_addon(); break;  // (12.157)
                case IDC_PROBE: on_probe_button(); break;      // (12.54) the developer probe
                case IDC_BUG: on_bug_button(); break;          // (12.118)
                case IDC_DISCORD: ShellExecuteW(g.hwnd, L"open", kDiscordUrl, nullptr, nullptr, SW_SHOWNORMAL); break;  // (12.118)
                case IDC_GIVE_HOST: {  // (12.116) the lobby: the host hands the role on, after asking
                    const Status gs = g.engine.status();
                    if (!gs.can_give_host) break;
                    const std::wstring q = L"Give the host role to " + widen(gs.give_to) + L"?\n\nThe host's game runs every enemy and boss. Best done at the title screen or before loading a save; "
                                           L"during a fight the enemies are handed over to their game.";
                    if (MessageBoxW(g.hwnd, q.c_str(), widen(ui_theme::app_title()).c_str(), MB_YESNO | MB_ICONQUESTION) == IDYES) g.engine.give_host();
                    break;
                }
                case IDC_BR_ADD: on_seed_add(); break;        // (13.55)
                case IDC_BR_SITE: ShellExecuteW(g.hwnd, L"open", widen(kBioRandSite).c_str(), nullptr, nullptr, SW_SHOWNORMAL); break;  // (13.66)
                case IDC_BR_USE: on_seed_found(); break;
                case IDC_BR_ACT_BTN: on_seed_act(g_seed.act); break;
                case IDC_ROW_BTN: on_seed_act(g_seed.row_act); break;
                case IDC_BR_REMOVE: on_seed_remove(); break;  // (13.55)
                case IDC_FUT_VR: on_future_box(FutureFeature::Vr); break;            // (10.25) saved only
                case IDC_OPEN_DATA: {  // where debug.json (the file to send to the developer) lives
                    fs::path game;
                    if (game_dir_ok(game)) {
                        const fs::path data = data_dir_for(game);
                        std::error_code ec;
                        fs::create_directories(data, ec);
                        // 9.30: the script's own files (debug.json, settings.json ...) are in the re7mp folder inside it, once the game has made it
                        fs::path show = data / "re7mp";
                        if (!fs::is_directory(show, ec)) show = data;
                        ShellExecuteW(g.hwnd, L"open", show.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                    } else {
                        { log_line("Pick your RE7 folder first: it is on this page."); show_page(4); }
                    }
                    break;
                }
                case IDC_INSTALL: {
                    fs::path game;
                    if (game_dir_ok(game)) install_script(game, script_in_folder(game));
                    else { log_line("Pick your RE7 folder first: it is on this page."); show_page(4); }
                    break;
                }
                case IDC_START:
                    if (g_lobby_first) start_from_lobby();
                    else if (re7_coming()) log_line("RE7 is starting. The button is \"Stop\" as soon as the mod in the game answers; \"Leave lobby\" ends the session now.");
                    else if (g.ui_running) do_stop();
                    else do_start();
                    break;
                case IDC_LEAVE:  // (13.155)
                    if (g_lobby_first || re7_coming()) do_stop();
                    break;
                case IDC_STEAM_ID:  // (13.155) typed or pasted by hand (not the ini at the start, not a pick)
                    if (HIWORD(wp) == EN_CHANGE && !g.ui_running && GetFocus() == g.steam_id) g_id_typed_at = GetTickCount64();
                    break;
                default: break;
            }
            return 0;
        }
        case WM_TIMER:
            if (wp == kTimerId) {
                refresh_status();
                static int ticks = 0;
                if (++ticks % 5 == 0) poll_steam_join();  // (12.35) about once a second: Steam's callbacks, and a friend's "Join Game" among them
            }
            return 0;
        case WM_CLOSE: {
            if (g_re8_busy) {  // (12.31, 29 Nov) the Resident Evil 8 download or installer is running from this window
                MessageBoxW(hwnd, L"The Resident Evil 8 installer is still running. Please wait for it to finish (or close its window), then close this one.",
                            widen(ui_theme::app_title()).c_str(), MB_ICONINFORMATION);
                return 0;
            }
            bool busy;
            {
                std::lock_guard<std::mutex> lk(upd.mu);
                busy = upd.refw_busy;
            }
            if (busy) {  // closing now would leave REFramework half installed
                MessageBoxW(hwnd, L"REFramework is still being installed. Please wait a few seconds and close again.",
                            L"Molded Together Launcher", MB_ICONINFORMATION);
                return 0;
            }
            if (seed_job_writes()) {  // (13.66) it begins by itself when RE7 closes, which is when people close this window too
                MessageBoxW(hwnd, L"The BioRand seed is still being put in or taken out. Please wait a few seconds and close again.",
                            L"Molded Together Launcher", MB_ICONINFORMATION);
                return 0;
            }
            if (session_would_be_missed() &&  // (13.136) one wrong click ended it for both
                MessageBoxW(hwnd, L"Your co-op session is running. Closing the launcher ends it, for the other player too.\n\nClose it?",
                            L"Molded Together Launcher", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return 0;
            break;
        }
        // (13.136) Windows shuts down or signs out: no question, and it does not wait long. The small files first, then the session's end and its recording; until now all of it was lost.
        case WM_QUERYENDSESSION: return TRUE;
        case WM_ENDSESSION:
            if (wp) {
                if (g_card_news) { card_save(); g_card_news = false; }
                save_ini();
                keep_log();
                g.engine.stop();
                for (auto& e : g.local_engines) e.stop();
                if (g_rec.running && (g_rec.news || !g_rec.written)) keep_recording_now();
                recording_wait();
            }
            return 0;
        case WM_DESTROY:
            voice_end();  // (13.207) before the engine goes, and the microphone is let go
            if (g.br_window) DeleteObject(g.br_window);
            if (g.br_edit) DeleteObject(g.br_edit);
            if (g.br_border) DeleteObject(g.br_border);
            KillTimer(hwnd, kTimerId);
            g.engine.stop();
            for (auto& e : g.local_engines) e.stop();  // (13.91)
            if (g_rec.running && (g_rec.news || !g_rec.written)) keep_recording_now();  // (13.9998)
            recording_wait();
            keep_log();        // (13.103)
            g_watch.stop();    // (the last: until here a close that hangs is seen)
            if (g_card_news) card_save();  // (13.129)
            save_ini();
            g.controls_ready = false;  // (13.60) a balancing box that loses the focus while the window goes must not save again: the tick boxes may be gone and would read as off
            PostQuitMessage(0);
            return 0;
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    SetProcessDPIAware();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    {   // (12.159) the short run as RE7 that tells Steam about copied saves (list_saves_in_steam)
        int n = 0;
        LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n);
        if (a && n >= 5 && lstrcmpW(a[1], L"--list-saves") == 0) {
            std::vector<fs::path> dirs;
            for (int i = 4; i < n; ++i) dirs.emplace_back(a[i]);
            return steam_list_saves(dirs, fs::path(a[2]), static_cast<uint32_t>(wcstoul(a[3], nullptr, 10)));
        }
        const std::wstring del = L"--delete-save=";  // (13.182)
        if (a && n >= 5 && std::wstring(a[1]).rfind(del, 0) == 0) {
            std::vector<fs::path> dirs;
            for (int i = 4; i < n; ++i) dirs.emplace_back(a[i]);
            return steam_list_saves(dirs, fs::path(a[2]), static_cast<uint32_t>(wcstoul(a[3], nullptr, 10)), narrow(std::wstring(a[1]).substr(del.size())));
        }
        if (a) LocalFree(a);
    }
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES};  // (12.158) + the list of saves
    InitCommonControlsEx(&icc);

    g.inst = inst;
    HDC dc = GetDC(nullptr);
    g.dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(nullptr, dc);

    NONCLIENTMETRICSW ncm{};
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    if (GetPrivateProfileIntW(L"re7mp", L"demo", 0, ini_path().c_str()) == 1) {  // (13.109) the preview can be looked at in another display scale: demo_scale=150
        const int scale = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"demo_scale", 0, ini_path().c_str())), 0, 300);
        if (scale >= 100) {
            ncm.lfMessageFont.lfHeight = MulDiv(ncm.lfMessageFont.lfHeight, scale * 96 / 100, g.dpi);
            g.dpi = scale * 96 / 100;
        }
    }
    g.font = CreateFontIndirectW(&ncm.lfMessageFont);
    {   // (12.31) the Resident Evil 8 tab's heading: the same face, half as big again, bold
        LOGFONTW big = ncm.lfMessageFont;
        big.lfHeight = big.lfHeight * 3 / 2;
        big.lfWeight = FW_BOLD;
        g.font_title = CreateFontIndirectW(&big);
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    // (10.13) the program's own icon (app.rc), at the sizes this window and the taskbar ask for; the stock one only if it is not in this build
    wc.hIcon = static_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(kIconResourceId), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    wc.hIconSm = static_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(kIconResourceId), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1));
    wc.lpszClassName = L"RE7MPWindow";
    RegisterClassExW(&wc);

    const DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;  // (12.31) resizable, with a maximize button; the children are not painted over by the window's own background
    g_demo = GetPrivateProfileIntW(L"re7mp", L"demo", 0, ini_path().c_str()) == 1;  // (13.108)
    if (!g_demo) {  // (13.136) a second start of the same launcher shows the first one. After an update, or a restart by hand, the first may still be closing: it is waited for.
        const bool updated = wcsstr(GetCommandLineW(), L"--updated") != nullptr;
        bool alone = g_one_launcher.take(L"launcher", exe_dir());
        for (int i = 0; !alone && i < (updated ? 75 : 25); ++i) {
            HWND first = nullptr;
            const HANDLE home = reinterpret_cast<HANDLE>(static_cast<INT_PTR>(window_home()));
            while (!updated && (first = FindWindowExW(nullptr, first, L"RE7MPWindow", nullptr)) != nullptr) {
                if (GetPropW(first, L"re7mp_home") != home) continue;  // (a launcher in another folder)
                if (IsIconic(first)) ShowWindowAsync(first, SW_RESTORE);
                SetForegroundWindow(GetLastActivePopup(first));
                return 0;
            }
            Sleep(200);
            alone = g_one_launcher.take(L"launcher", exe_dir());
        }
        if (!alone && !updated) {
            MessageBoxW(nullptr, L"The launcher is already running, but its window does not answer. If this stays, end \"Molded Together Launcher\" in the Task Manager.", L"Molded Together Launcher", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
    }
    RECT r{0, 0, S(shell::kOpenW), S(shell::kH)};
    const std::wstring title = L"Molded Together Launcher v" + widen(kReleaseVersion);
    HWND hwnd = CreateWindowExW(0, L"RE7MPWindow", title.c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT,
                                r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 1;
    SetPropW(hwnd, L"re7mp_home", reinterpret_cast<HANDLE>(static_cast<INT_PTR>(window_home())));  // (13.136)
    SetWindowPos(hwnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);  // (13.108) now without the system's frame
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        // (12.31) F11 toggles full screen and Esc leaves it, wherever the focus is (a control that has it would otherwise keep the key)
        if (m.message == WM_KEYDOWN && (m.wParam == VK_F11 || (m.wParam == VK_ESCAPE && g.fullscreen))) {
            set_fullscreen(m.wParam == VK_F11 ? !g.fullscreen : false);
            continue;
        }
        if (!IsDialogMessageW(hwnd, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    return static_cast<int>(m.wParam);
}
