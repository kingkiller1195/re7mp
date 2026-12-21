# (13.25) difficulty: the host's. The joiner on the title screen is drawn into the host's new game; a joiner waiting on another difficulty takes the
# host's; the host keeps its own; a DLC start does not draw anyone into a new game. The real script text: py -3.12 tools/lua_1325.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nlocal function has(flags, bit)"); body = src[i:src.index("\nlocal function get_local_pose()", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(role, title=True):
    L = LuaRuntime()
    L.execute(f'''NOW = 0 START, APPLIED, SENT = nil, nil, {{}} TITLE = {str(title).lower()}
DIFFICULTY = {{ [0] = "Easy", [1] = "Normal", [2] = "Madhouse" }} FLAG_READY, FLAG_SEES, FLAG_GO = 1, 8, 16
CFG = {{ STALE_AFTER = 5, READY_TIMEOUT = 120, COUNTDOWN = 3, GO_LATCH = 2, HOLD_SPEED = 0, HIDE_AFTER_DLC = 1, HIDE_AFTER_NEW_GAME = 1, FORWARD = {{ 0, 0, 1 }},
  opening = {{ title_now = function() return TITLE end }}, story = {{ my_chapter = function() return 5 end }} }}
state = {{ role = "{role}", remote_changed_at = 0, remote_flags = 0, remote_name = "Them", auto_hide = false, local_pose = {{}} }}
lobby = {{ phase = "idle", difficulty = 1, need_clear = false, suppress_until = 0, auto_join = false, auto_start = true, latch_until = 0, started_at = 0, message_until = 0, message = "" }}
held = {{}} say = function() end hide_remote = function() end
RE7 = {{ can_block = true, start_new_game = function(d) START = d return true end, apply_difficulty = function(d) APPLIED = d return true end }}
os = {{ clock = function() return NOW end }}''')
    L.execute(body + "\n_G.update_lobby, _G.start_ready, _G.cancel_ready = update_lobby, start_ready, cancel_ready")
    L.execute('''function CFG.hostdiff.send(p) SENT[#SENT + 1] = p end
function them(f) state.remote_flags, state.remote_changed_at = f, NOW end
function step(t) NOW = t state.remote_changed_at = NOW update_lobby(NOW) end
function word(p) CFG.hostdiff.their, CFG.hostdiff.their_at = p, NOW end''')
    return L
READY = lambda d, extra=0: 1 + d * 2 + extra
# 1. the joiner on the title screen: drawn into the host's new game on Madhouse, started after the countdown
J = game("join")
J.execute(f'word("new") them({READY(2)}) step(1)')
ok(J.eval("lobby.phase") == "waiting" and J.eval("lobby.difficulty") == 2 and J.eval("lobby.drawn_in") == True, "on the title screen: drawn in, on the host's difficulty")
J.execute(f"them({READY(2, 8)}) step(2)"); ok(J.eval("lobby.phase") == "go", "both ready: the countdown")
J.execute(f"them({READY(2, 8 + 16)}) step(6)"); ok(J.eval("START") == 2, "the new game starts on Madhouse, auto_start or not")
# auto_start off: drawn in still starts it
J = game("join"); J.execute(f'lobby.auto_start = false word("new") them({READY(0)}) step(1) them({READY(0, 8)}) step(2) step(6)')
ok(J.eval("START") == 0, "drawn in starts the game even with 'start the new game for me' off")
# 2. not on the title screen: not drawn in, told where to go
J = game("join", title=False); J.execute(f'word("new") them({READY(1)}) step(1)')
ok(J.eval("lobby.phase") == "idle" and "main menu" in J.eval("lobby.message"), "in a game: not drawn in; told to go to the main menu")
# 3. a DLC start: nobody is drawn into a new game
J = game("join"); J.execute(f'word("dlc") them({READY(1)}) step(1)')
ok(J.eval("lobby.phase") == "idle" and "DLC" in J.eval("lobby.message"), "the host starts a DLC: not drawn into a new game")
J = game("join"); J.execute(f"them({READY(1)}) step(1)")
ok(J.eval("lobby.phase") == "idle", "no word from the host yet (an older script): not drawn in")
# 4. the joiner pressed New Game first on Easy; the host is ready on Normal: the joiner takes Normal, and its held start is replayed on it
J = game("join"); J.execute("lobby.difficulty = 0 NOW = 1 state.remote_changed_at = 1 start_ready(0, true)")
ok(J.eval("lobby.hold_kind") == "block", "the joiner's own New Game is held")
J.execute(f"them({READY(1)}) step(2)"); ok(J.eval("lobby.difficulty") == 1 and J.eval("lobby.mismatch_diff") is None, "the host's Normal is taken")
J.execute(f"them({READY(1, 8)}) step(3) step(7)"); ok(J.eval("START") == 1, "the held start goes on Normal")
# 5. the host keeps its own
H = game("host"); H.execute("lobby.difficulty = 2 NOW = 1 state.remote_changed_at = 1 start_ready(2, false)")
ok(H.eval("SENT[1]") == "new", "the host says it is a new game")
H.execute(f"them({READY(0)}) step(2)"); ok(H.eval("lobby.difficulty") == 2 and H.eval("lobby.mismatch_diff") is None, "the host keeps Madhouse; no 'must match'")
H.execute("RE7.dlc_name = 'Chapter7' lobby.phase = 'idle' start_ready(2, true)"); ok(H.eval("SENT[2]") == "dlc", "a DLC start is said as one")
# 6. switched off: the old rule
J = game("join"); J.execute(f'CFG.hostdiff.on = false word("new") them({READY(2)}) step(1)')
ok(J.eval("lobby.phase") == "idle", "off: not drawn in")
J.execute(f"lobby.difficulty = 0 start_ready(0, false) them({READY(2)}) step(2)"); ok(J.eval("lobby.mismatch_diff") == 2 and J.eval("lobby.difficulty") == 0, "off: 'they must match', as before")
sys.exit(bad)
