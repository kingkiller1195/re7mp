# 13.122: endless Nightmare (CFG.endless) in a made-up level: when it goes back, when it must not, and what it puts back. Run: py -3.12 tools/lua_13122_endless.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
a = src.index("CFG.endless = {"); block = src[a:src.index("\nend -- do (CFG.endless)", a) + 25]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
WORLD = '''T = 100 os.clock = function() return T end SAID = {} say = function(t) SAID[#SAID + 1] = t end as_text = function(v) return type(v) == "string" and v or nil end
state, PEER, FRIEND, CH, DOWN = { role = "host" }, false, false, 31, false pstat = { hp = 1000 } peer_present = function() return PEER end draw, imgui = {}, {}
STEP, WAVE, FROZEN, ASKED = "100", 1, false, 0
local function obj(name, parent, on, folder) local o = { name = name, on = on, dr = on, restarts = 0 }
  o.fsm = { call = function(_, m) if m:find("^restart") then o.restarts = o.restarts + 1 end end }
  o.go = { call = function(_, m, v) if m == "get_Name" then return name elseif m == "get_UpdateSelf" then return o.on elseif m == "set_UpdateSelf" then o.on = v elseif m == "get_DrawSelf" then return o.dr elseif m == "set_DrawSelf" then o.dr = v
    elseif m == "get_Folder" then return folder and { call = function() return folder end } elseif m:find("^getComponent") then return o.fsm end end }
  o.xf = { call = function(_, m) if m == "get_GameObject" then return o.go elseif m == "get_Parent" then return parent and parent.xf end end } return o end
ALL = {} for w = 1, 5 do local p = obj((w + 1) .. "00_WaveFolderControl", nil, w < 3) ALL[#ALL + 1] = p for k = 1, 22 do ALL[#ALL + 1] = obj("thing" .. k, p, k % 2 == 0) end end
END = obj("650_EnemyCheck_Activate", nil, false) ALL[#ALL + 1] = END PLAIN = obj("Lamp", nil, false) ALL[#ALL + 1] = PLAIN
MAIN = { get_address = function() return 1 end, call = function(_, m, v) if m:find("^get") then return STEP end ASKED = ASKED + 1 if not FROZEN then STEP = v end end }
MGR = { get_field = function() return WAVE end, set_field = function(_, f, v) if f == "CurrentWaveState" then WAVE = v end end, call = function(_, m) if m:find("^clear") then SIGNED = 0 elseif m:find("^entry") then SIGNED = SIGNED + 1 end end }
SIGNED = 0 VAL = { ["c07_3_Main_Wave1-1End"] = true, ["c07_3_Main_Wave5-2End"] = true, c07_3_Main_Last = true, c07_3_Main_FirstTutorialPhaseEnd = true } local vars = {}
for n in pairs(VAL) do vars[#vars + 1] = { call = function(_, m, v) if m == "get_Name" then return n else VAL[n] = v end end } end
local set = { call = function(_, m, i) return m == "get_Name" and "c07_3_Main_Flag" or m == "getVariableCount" and #vars or vars[(i or 0) + 1] end }
sdk = { typeof = function(t) return t end, get_managed_singleton = function(n) return n == "app.Telemetry" and { get_field = function() return { call = function() return KILLS end } end } or MGR end } KILLS = 0
scene_object = function() return { call = function(_, m, t) if m:find("^findGameObject") then return t == "c07_3_MainFlow" and { call = function() return MAIN end } or END.go end
  local o = {} if t == "via.Transform" then for i, x in ipairs(ALL) do o[i] = x.xf end else for i = 1, 8 do o[i] = { get_field = function(_, f) return f == "spawnInfoTagName" and "t" .. i or { set_field = function() end } end, call = function() return { call = function() return { call = function() return "Wave" .. WAVE end } end } end } end end return o end } end
CFG = { marg = { jobs = {} }, friend = { present = function() return FRIEND end }, stuck = { i_am_down = function() return DOWN end }, busy = {}, opening = { title_now = function() return false end }, story = { my_chapter = function() return CH end },
  mold = { items = function(t) return t end }, carsync = { flag_hub = function() return { call = function(_, m) return m:find("Count") and 1 or set end } end }, srun = { height = function() return 0 end } }
'''
GO = '''E = CFG.endless function go(s) for _ = 1, s * 4 do T = T + 0.25 E.update(T) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end end
function play() for w = 1, 5 do WAVE, STEP = w, tostring(w * 100 + 100) go(2) STEP = tostring(w * 100 + 150) go(1) end for _, o in ipairs(ALL) do o.on = true end END.on = false go(1) END.on = true end'''
def game(on=True):
    L = LuaRuntime(); L.execute(WORLD); L.execute(block); L.execute(GO); L.execute(f"E.on = {'true' if on else 'false'}"); return L
L = game(); L.execute("go(8)"); ok(L.eval("#E.snap") == 116 and L.eval("(E.text(T))") == "ENDLESS", "the tutorial: the waves' objects are looked at, the lamp is not one of them")
L.execute("play()"); ok(L.eval("E.round()") == 5 and L.eval("E.n.signed") == 0 and L.eval("ASKED") == 0, "rounds 1 to 5 are the game's own: nothing is touched")
L.execute("go(0.25)"); ok(L.eval("not END.on and ALL[3].on and not ALL[2].on and ALL[2].restarts == 1 and PLAIN.on"), "the way back: every object as it stood, its script started again")
ok(L.eval("not VAL['c07_3_Main_Wave5-2End'] and not VAL.c07_3_Main_Last and VAL.c07_3_Main_FirstTutorialPhaseEnd"), "the waves' flags are off, the tutorial's stays on")
L.execute("go(2)"); ok(L.eval("STEP") == "200" and L.eval("WAVE") == 1 and L.eval("(E.text(T))") == "ROUND 6" and L.eval("SIGNED") == 8, "round 6: step 200, wave 1, its spawn points signed up")
L.execute("go(10) n0 = E.n.signed go(5)"); ok(L.eval("E.n.signed == n0") and L.eval("E.n.again") == 0, "signed up once for each visit")
L.execute("play() go(2)"); ok(L.eval("(E.text(T))") == "ROUND 11" and L.eval("E.n.signed") == 48 and L.eval("E.n.loops") == 2, "a second time round: round 11, every wave of it signed up")
L.execute("E.on = false WAVE, STEP = 2, '300' go(2)"); ok(L.eval("E.n.signed") == 56, "the box taken away in the middle: this pass still has its enemies")
L.execute("play() go(3)"); ok(L.eval("E.n.loops") == 2 and L.eval("STEP") == "650", "... and ends as always")
L.execute("CH = 28 go(1)"); ok(L.eval("E.passes == 0 and E.snap == nil and E.main == nil"), "leaving the level forgets the run")
for what, code, loops in (("a second player: ends as always", "PEER = true", 0), ("Ethan's friend is no second player", "PEER, FRIEND = true, true", 1), ("who joined the last time but is alone now goes on", "state.role = 'join'", 1), ("the second player was here and is gone for a moment", "PEER = true go(1) PEER = false", 0), ("I am down", "DOWN = true", 0), ("no health", "pstat.hp = 0", 0)):
    L = game(); L.execute("go(8) " + code + " play() go(3)"); ok(L.eval("E.n.loops") == loops and L.eval("E.last_error") is None, what)
L = game(False); L.execute("go(8) play() go(3)"); ok(L.eval("E.n.looks") == 0 and L.eval("E.n.loops") == 0 and L.eval("E.text(T)") is None, "off: nothing is done or drawn")
L = game(False); L.execute("go(8) STEP = '300' E.on = true go(3) play() go(3)"); ok(L.eval("E.n.loops") == 0 and L.eval("select(2, E.text(T))") is not None, "switched on in the middle of a run: not endless, and it says so")
L = game(); L.execute("go(8) play() FROZEN = true go(40)"); ok(L.eval("ASKED") == 3 and L.eval("E.snap == nil"), "the main script does not move: asked three times, then left alone")
L = game(); L.execute("go(8) STEP = '300' go(1) STEP = '100' go(8)"); ok(L.eval("E.n.runs") == 2, "a new run in the same level is looked at anew")
L = game(); L.execute("go(8) play() STEP, WAVE = '700', 6 go(3)"); ok(L.eval("E.n.loops") == 1 and L.eval("STEP") == "200", "SEEN 29 Dec: the game is at the results before the look: still taken back")
L = game(); L.execute("go(8) play() END.on = false STEP = '700' go(3)"); ok(L.eval("E.n.loops") == 0 and L.eval("(E.text(T))") == "ROUND 5", "the results of a death (nothing says the wave is over): left alone, the round stays on the screen")
L = game(); L.execute("go(8) KILLS = 7 E.spent = E.spent + 300 play() go(3) KILLS = 9 go(1)"); ok(L.eval("E.n.loops == 1 and E.scores()[1][2] == 9 and E.scores()[1][3] == 0 and E.scores()[1][4] == 300"), "the scoreboard goes on over a way back")
L.execute("DOWN = true go(2) DOWN = false go(1) pstat.hp = 0 go(3)"); ok(L.eval("E.scores()[1][3]") == 2, "a down is counted once, a death too")
L.execute("CH = 28 go(1) pstat.hp = 1000"); ok(L.eval("E.scores()[1][2] == 0 and E.scores()[1][3] == 0 and E.scores()[1][4] == 0"), "the next run begins at 0")
L = game(); L.execute("DRAWN = 0 draw = { filled_rect = function() DRAWN = DRAWN + 1 end, text = function(t) assert(type(t) == 'string') DRAWN = DRAWN + 1 end } go(8) E.draw(T)"); ok(L.eval("DRAWN") == 10, "it is drawn")
raise SystemExit(1 if bad else 0)
