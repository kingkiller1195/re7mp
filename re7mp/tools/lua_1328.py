# (13.28) 4-player lobby step 3, piece A: the host's new-game ready check waits for players 3 and 4 (their pose flags in re7mp_peers_in.json).
# The real script text (the lobby code and CFG.mp) under lupa: py -3.12 tools/lua_1328.py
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
L.execute(lobby_code + "\n_G.update_lobby, _G.start_ready, _G.local_flags = update_lobby, start_ready, local_flags\n" +
          "compute_joints = function() return {} end draw_body = function() end draw_tag = function(pos, label) TAGS[#TAGS + 1] = label end project = function() end\n" + mp_code)
L.execute('''function CFG.hostdiff.send() end
function ann(f) state.remote_flags, state.remote_changed_at = f, NOW end
function peers(list) PEERFILE = { seq = (PEERFILE and PEERFILE.seq or 0) + 1, peers = list } end
function ben(f) return { slot = 3, name = "Ben", seq = NOW * 100, x = 5, y = 0, z = 5, qx = 0, qy = 0, qz = 0, qw = 1, flags = f } end
function step(t) NOW = t state.remote_changed_at = NOW CFG.mp.frame(NOW, 0.05) update_lobby(NOW) end''')
R = 1 + 1 * 2  # ready on Normal
# 1. host + Ann + Ben; host and Ann ready, Ben not
L.execute(f"peers({{ ben(0) }}) NOW = 1 state.remote_changed_at = 1 CFG.mp.frame(1, 0.05) start_ready(1, false) ann({R + 8}) step(2)")
ok(L.eval("lobby.phase") == "waiting" and "Ben (P3)" in L.eval("lobby.message"), "Ben not ready: the host waits, and says for whom")
ok(L.eval("local_flags(NOW)") % 16 // 8 == 0, "the host does not say 'I see you are ready' (Ann would count down alone)")
L.execute(f"peers({{ ben({R}) }}) step(3)")
ok(L.eval("CFG.mp.waiting_for(NOW)") is None, "Ben ready: nobody waited for")
ok(L.eval("lobby.phase") == "go", "the countdown starts")
ok(L.eval("local_flags(NOW)") % 16 // 8 == 1, "and the host says it sees them ready")
L.execute(f"step(7)"); ok(L.eval("START") == 1, "the new game starts on Normal")
# 2. Ben drops out of the list (a load, gone): not waited for
L.execute(f"lobby.phase = 'idle' lobby.need_clear = false START = nil peers({{ ben(0) }}) step(10) start_ready(1, false) step(11)")
ok(L.eval("lobby.phase") == "waiting", "Ben back in the list, not ready: waiting again")
L.execute(f"peers({{}}) step(12)"); ok(L.eval("lobby.phase") == "go", "Ben drops out of the list: the others go")
# 3. a joiner never waits for players 3 and 4 (the host does it for everyone)
L.execute(f"state.role = 'join' lobby.phase = 'idle' lobby.need_clear = false peers({{ ben(0) }}) step(20) start_ready(1, false) ann({R + 8}) step(21)")
ok(L.eval("lobby.phase") == "go", "a joiner goes on the host's word, Ben or not")
# 4. two players: no peers file at all, as before
L.execute(f"state.role = 'host' lobby.phase = 'idle' lobby.need_clear = false PEERFILE = nil CFG.mp.peers = {{}} step(30) start_ready(1, false) ann({R + 8}) step(31)")
ok(L.eval("lobby.phase") == "go" and L.eval("CFG.mp.waiting_for(NOW)") is None, "two players: unchanged")
# 5. (piece B) the team state: written only while players 3 and 4 are there; their tags show health / downed
L.execute("WROTE = {} PEERFILE = nil CFG.mp.peers = {} for t = 40, 42, 0.05 do NOW = t CFG.mp.frame(t, 0.05) end")
ok(L.eval("#WROTE") == 0, "two players: no team state written")
L.execute("peers({ ben(0) }) for t = 43, 44, 0.05 do NOW = t CFG.mp.frame(t, 0.05) end")
ok(L.eval("#WROTE") >= 2 and L.eval("WROTE[#WROTE].hp") == 450 and L.eval("WROTE[#WROTE].down") == 0, "a lobby of 3: my health goes out twice a second")
L.execute("CFG.pstat.downed = true for t = 44.05, 44.6, 0.05 do NOW = t CFG.mp.frame(t, 0.05) end")
ok(L.eval("WROTE[#WROTE].down") == 1, "and that I am down")
L.execute('TEAMFILE = { seq = 1, team = { { slot = 3, name = "Ben", hp = 1, max = 1000, down = 1, dead = 0 } } } TAGS = {} for t = 44.65, 45, 0.05 do NOW = t peers({ ben(0) }) TAGS = {} CFG.mp.frame(t, 0.05) end')
ok(any("Ben (P3) [downed]" == t for t in L.eval("TAGS").values()), "Ben is down: his tag says [downed]")
L.execute('TEAMFILE = { seq = 2, team = { { slot = 3, name = "Ben", hp = 450, max = 1000, down = 0, dead = 0 } } } for t = 45.05, 45.4, 0.05 do NOW = t peers({ ben(0) }) TAGS = {} CFG.mp.frame(t, 0.05) end')
ok(any("Ben (P3) [45%]" == t for t in L.eval("TAGS").values()), "back up at 450 of 1000: [45%]")
sys.exit(bad)
