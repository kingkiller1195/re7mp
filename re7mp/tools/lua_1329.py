# (13.29) A held New Game is never just cancelled (the black screen seen in the real game on 21 Dec): it waits, or starts alone.
# The real script text (the lobby code and CFG.mp) under lupa: py -3.12 tools/lua_1329.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nlocal function has(flags, bit)"); lobby_code = src[i:src.index("\nlocal function get_local_pose()", i)]
i = src.index("\nCFG.mp = {"); j = src.index("\nend\n", src.index("\nfunction CFG.mp.report()", i)) + 5; mp_code = src[i:j]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute('''NOW = 0 START, SENT, PEERFILE = nil, {}, nil
DIFFICULTY = { [0] = "Easy", [1] = "Normal", [2] = "Madhouse" } FLAG_READY, FLAG_SEES, FLAG_GO, FLAG_NOPOSE = 1, 8, 16, 32
FILES = { PEERS_IN_FILE = "re7mp_peers_in.json", TEAM_OUT_FILE = "team_out", TEAM_IN_FILE = "team_in" } WROTE, TEAMFILE, TAGS = {}, nil, {}
FILES.bwrite = function(path, t) WROTE[#WROTE + 1] = t end
CFG = { STALE_AFTER = 5, READY_TIMEOUT = 120, COUNTDOWN = 3, GO_LATCH = 2, HOLD_SPEED = 0, HIDE_AFTER_DLC = 1, HIDE_AFTER_NEW_GAME = 1, FORWARD = { 0, 0, 1 },
  TELEPORT_DISTANCE = 15, SMOOTHING = 14, HIDE_NEAR_DISTANCE = 0.4, POSE_CROUCH = 256, POSE_GUARD = 64, POSE_HEAL = 128, tag = { NEAR_M = 3 },
  run = { mine = function() return false end },
  bridge = { read = function(slot) if slot == "team_file" then return TEAMFILE end return PEERFILE end },
  pstat = { hp = 450, max = 1000, downed = false }, dw = { dead = false },
  opening = { title_now = function() return true end }, story = { my_chapter = function() return 5 end } }
state = { role = "host", remote_changed_at = 0, remote_flags = 0, remote_name = "Ann", auto_hide = false, local_pose = {}, local_pos = { x = 0, y = 0, z = -500 }, show_body = true, hidden_until = 0 }
lobby = { phase = "idle", difficulty = 1, need_clear = false, suppress_until = 0, auto_join = false, auto_start = true, latch_until = 0, started_at = 0, message_until = 0, message = "" }
held = {} say = function() end hide_remote = function() end
RE7 = { can_block = true, start_new_game = function(d) START = d return true end, apply_difficulty = function() return true end }
os = { clock = function() return NOW end }''')
L.execute(lobby_code + "\n_G.update_lobby, _G.start_ready, _G.local_flags, _G.on_local_new_game, _G.cancel_ready = update_lobby, start_ready, local_flags, on_local_new_game, cancel_ready\n" +
          "compute_joints = function() return {} end draw_body = function() end draw_tag = function(pos, label) TAGS[#TAGS + 1] = label end project = function() end\n" + mp_code)
L.execute('''function CFG.hostdiff.send() end
function ann(f) state.remote_flags, state.remote_changed_at = f, NOW end
function peers(list) PEERFILE = { seq = (PEERFILE and PEERFILE.seq or 0) + 1, peers = list } end
function ben(f) return { slot = 3, name = "Ben", seq = NOW * 100, x = 5, y = 0, z = 5, qx = 0, qy = 0, qz = 0, qw = 1, flags = f } end
function step(t) NOW = t state.remote_changed_at = NOW CFG.mp.frame(NOW, 0.05) update_lobby(NOW) end''')
R = 1 + 1 * 2  # ready on Normal
L.execute("PEERFILE = nil CFG.mp.peers = {} DLC = nil RE7.start_dlc = function(n) DLC = n return true end")
def press(t):
    L.execute(f"NOW = {t} state.remote_changed_at = NOW lobby.phase = 'idle' lobby.need_clear = false START = nil HELD = on_local_new_game(1, false)")
# 1. Ann connected but never ready: the old 120 s timeout cancelled and dropped the held request (black screen)
press(1)
ok(L.eval("HELD") is True and L.eval("lobby.hold_kind") == "block", "New Game pressed with Ann connected: the game's request is held")
L.execute("for t = 2, 130 do NOW = t ann(0) update_lobby(NOW) end")
ok(L.eval("lobby.phase") == "waiting" and L.eval("START") is None, "after 2 minutes: still waiting (not cancelled, nothing dropped)")
ok("Start alone" in L.eval("lobby.message"), "and it says how to start alone")
L.execute("state.auto_hide = true HID = nil hide_remote = function(s, why) HID = why end CFG.ready_alone(nil)")
ok(L.eval("HID") == "new game starting alone", "the others are hidden for the opening, as for a start together")
ok(L.eval("START") == 1 and L.eval("lobby.phase") == "idle", "Start alone: the held New Game is started, on Normal")
ok(L.eval("lobby.suppress_until") > L.eval("NOW"), "and our own start is not taken for a new press")
# 2. Ann's game goes quiet while held: starts alone by itself after ALONE_AFTER_S
press(200)
L.execute("for t = 201, 225 do NOW = t update_lobby(NOW) end")
ok(L.eval("START") is None and L.eval("lobby.phase") == "waiting", "Ann silent for 25 s: still waiting")
L.execute("for t = 226, 235 do NOW = t update_lobby(NOW) end")
ok(L.eval("START") == 1, "silent for 30 s: starts alone")
# 3. a held DLC starts the DLC alone
press(300)
L.execute("RE7.dlc_name = 'Ethan Must Die' CFG.ready_alone(nil)")
ok(L.eval("DLC") == "Ethan Must Die" and L.eval("START") is None and L.eval("RE7.dlc_name") is None, "a held DLC: the DLC starts alone")
# 4. not held (panel's I'm ready): the timeout still cancels as before
L.execute(f"NOW = 400 lobby.phase = 'idle' lobby.need_clear = false START = nil start_ready(1, false) for t = 401, 530 do NOW = t ann(0) update_lobby(NOW) end")
ok(L.eval("lobby.phase") == "idle" and L.eval("START") is None, "not held: the 2-minute timeout cancels, as before")
# 5. the normal path is unchanged: both ready, the held game starts together
press(600)
L.execute(f"ann({R + 8}) for t = 601, 606 do NOW = t ann({R + 8}) update_lobby(NOW) end")
ok(L.eval("START") == 1, "both ready: the held New Game starts after the countdown, as before")
sys.exit(bad)
