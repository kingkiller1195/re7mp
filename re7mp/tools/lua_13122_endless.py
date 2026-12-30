# 13.122: endless Nightmare (CFG.endless) in a made-up level: when it goes back, when it must not, and what it puts back. Run: py -3.12 tools/lua_13122_endless.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
a = src.index("CFG.endless = {"); block = src[a:src.index("\nend -- do (CFG.endless)", a) + 25]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
WORLD = '''T = 100 os.clock = function() return T end SAID = {} say = function(t) SAID[#SAID + 1] = t end as_text = function(v) return type(v) == "string" and v or nil end
state, PEER, FRIEND, CH, DOWN = { role = "host" }, false, false, 31, false pstat = { hp = 1000 } peer_present = function() return PEER end draw, imgui = {}, {} OUT = {} net_on = function(k, f) HEAR = f end net_send = function(k, p) OUT[#OUT + 1] = p end
STEP, WAVE, FROZEN, ASKED = "100", 1, false, 0
local function obj(name, parent, on, folder) local o = { name = name, on = on, dr = on, restarts = 0 }
  o.fsm = { call = function(_, m) if m:find("^restart") then o.restarts = o.restarts + 1 end end }
  o.go = { call = function(_, m, v) if m == "get_Name" then return name elseif m == "get_UpdateSelf" then return o.on elseif m == "set_UpdateSelf" then o.on = v elseif m == "get_DrawSelf" then return o.dr elseif m == "set_DrawSelf" then o.dr = v
    elseif m == "get_Folder" then return folder and { call = function() return folder end } elseif m:find("^getComponent") then return o.fsm end end }
  o.xf = { call = function(_, m) if m == "get_GameObject" then return o.go elseif m == "get_Parent" then return parent and parent.xf end end } return o end
ALL = {} for w = 1, 5 do local p = obj((w + 1) .. "00_WaveFolderControl", nil, w < 3) ALL[#ALL + 1] = p for k = 1, 22 do ALL[#ALL + 1] = obj("thing" .. k, p, k % 2 == 0) end end
END = obj("650_EnemyCheck_Activate", nil, false) ALL[#ALL + 1] = END PLAIN = obj("Lamp", nil, false) ALL[#ALL + 1] = PLAIN
MAIN = { get_address = function() return 1 end, call = function(_, m, v) if m:find("^get") then return STEP end ASKED = ASKED + 1 if not FROZEN then STEP = v end end }
MGR = { get_field = function() return WAVE end, set_field = function(_, f, v) if f == "CurrentWaveState" then WAVE = v end end, call = function(_, m, tag, x) if m:find("^clear") then SIGNED, TAGS = 0, {} elseif m:find("^entry") then SIGNED = SIGNED + 1 TAGS[tag] = x.nm end end }
SIGNED = 0 VAL = { ["c07_3_Main_Wave1-1End"] = true, ["c07_3_Main_Wave5-2End"] = true, c07_3_Main_Last = true, c07_3_Main_FirstTutorialPhaseEnd = true } local vars = {}
for n in pairs(VAL) do vars[#vars + 1] = { call = function(_, m, v) if m == "get_Name" then return n else VAL[n] = v end end } end
local set = { call = function(_, m, i) return m == "get_Name" and "c07_3_Main_Flag" or m == "getVariableCount" and #vars or vars[(i or 0) + 1] end }
sdk = { typeof = function(t) return t end, get_managed_singleton = function(n) if n == "app.BattleRankManager" then return { call = function() return RANK end } end return n == "app.Telemetry" and { get_field = function() return { call = function() return KILLS end } end } or MGR end } KILLS = 0
RANK = { rate = 1.2, speed = 1, get_field = function(o, f) if f:find("Speed") then return o[f] or 1 end return o.rate end, set_field = function(o, f, v) if f:find("Speed") then o[f] = v else o.rate = v end end }
local function info(n, alive) local o = { name = n, alive = alive, h = { MaxHealth = 1000, Health = 1000 } } o.h.get_field = function(h, f) return h[f] end o.h.set_field = function(h, f, v) h[f] = v end
  local body = { get_address = function() return n end, call = function(_, m) if m == "get_Name" then return n elseif m == "get_UpdateSelf" then return true end return { get_field = function() return o.h end } end }
  o.get_address = function() return n end o.get_field = function(_, f) if f == "IsAlive" then return o.alive end return f == "EnemyInstance" and body or nil end o.set_field = function() end return o end
FAT, SLOW = info("Em4200", false), info("Em4000", false) SLOW.nm, FAT.nm = 1, 2 TAGS = {}
scene_object = function() return { call = function(_, m, t) if m:find("^findGameObject") then return t == "c07_3_MainFlow" and { call = function() return MAIN end } or END.go end
  local o = {} if t == "via.Transform" then for i, x in ipairs(ALL) do o[i] = x.xf end elseif t == "app.EnemySpawnInfo" then error("the whole level is not searched for this") else for i = 1, 8 do o[i] = { get_field = function(_, f) return f == "spawnInfoTagName" and "t" .. i or i == 1 and SLOW or i == 2 and FAT or { nm = i, get_address = function() return i end, get_field = function() end, set_field = function() end } end, call = function() return { call = function(_, m) if m == "get_Name" then return (i % 2 == 1 and "SlowE" or "FatE") .. (i + 1) // 2 end return { call = function() return "Wave" .. WAVE end } end } end } end end return o end } end
NEAR = function(a, b) return math.abs(a - b) < 0.01 end CFG = { bal = {}, marg = { jobs = {} }, friend = { present = function() return FRIEND end }, stuck = { i_am_down = function() return DOWN end }, busy = {}, opening = { title_now = function() return false end }, story = { my_chapter = function() return CH end },
  mold = { items = function(t) return t end, molded = function(n) return n:find("^Em4") ~= nil end }, carsync = { flag_hub = function() return { call = function(_, m) return m:find("Count") and 1 or set end } end }, srun = { height = function() return 0 end } }
'''
GO = '''E = CFG.endless function go(s) for _ = 1, s * 4 do T = T + 0.25 E.update(T) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end end
function play() for w = 1, 5 do WAVE, STEP = w, tostring(w * 100 + 100) go(2) STEP = tostring(w * 100 + 150) go(1) end for _, o in ipairs(ALL) do o.on = true end END.on = false go(1) END.on = true end'''
def game(on=True):
    L = LuaRuntime(); L.execute(WORLD); L.execute(block); L.execute(GO); L.execute("LADY = E.SPECIAL[6] E.SPECIAL[6] = nil"); L.execute(f"E.on = {'true' if on else 'false'}"); return L
L = game(); L.execute("go(8)"); ok(L.eval("#E.snap") == 116 and L.eval("(E.text(T))") == "ENDLESS", "the tutorial: the waves' objects are looked at, the lamp is not one of them")
L.execute("play()"); ok(L.eval("E.round()") == 5 and L.eval("E.n.signed") == 16 and L.eval("ASKED") == 0, "rounds 1 to 5 are the game's own: only 2 and 5 are signed up anew, without their Jack (13.155)")
L.execute("go(0.25)"); ok(L.eval("not END.on and ALL[3].on and not ALL[2].on and ALL[2].restarts == 1 and PLAIN.on"), "the way back: every object as it stood, its script started again")
ok(L.eval("not VAL['c07_3_Main_Wave5-2End'] and not VAL.c07_3_Main_Last and VAL.c07_3_Main_FirstTutorialPhaseEnd"), "the waves' flags are off, the tutorial's stays on")
L.execute("go(2)"); ok(L.eval("STEP") == "200" and L.eval("WAVE") == 1 and L.eval("(E.text(T))") == "ROUND 6" and L.eval("SIGNED") == 8, "round 6: step 200, wave 1, its spawn points signed up")
L.execute("go(10) n0 = E.n.signed go(5)"); ok(L.eval("E.n.signed == n0") and L.eval("E.n.again") == 0, "signed up once for each visit")
L.execute("play() go(2)"); ok(L.eval("(E.text(T))") == "ROUND 11" and L.eval("E.n.signed") == 64 and L.eval("E.n.loops") == 2, "a second time round: round 11, every wave of it signed up")
L.execute("E.on = false WAVE, STEP = 2, '300' go(2)"); ok(L.eval("E.n.signed") == 72, "the box taken away in the middle: this pass still has its enemies")
L.execute("play() go(3)"); ok(L.eval("E.n.loops") == 2 and L.eval("STEP") == "650", "... and ends as always")
L.execute("CH = 28 go(1)"); ok(L.eval("E.passes == 0 and E.snap == nil and E.main == nil"), "leaving the level forgets the run")
for what, code, loops in (("a second player: ends as always", "PEER = true", 0), ("Ethan's friend is no second player", "PEER, FRIEND = true, true", 1), ("who joined the last time but is alone now goes on", "state.role = 'join'", 1), ("the second player was here and is gone: goes on (they are taken to the round when they come back)", "PEER = true go(1) PEER = false", 1), ("I am down", "DOWN = true", 0), ("no health", "pstat.hp = 0", 0)):
    L = game(); L.execute("go(8) " + code + " play() go(3)"); ok(L.eval("E.n.loops") == loops and L.eval("E.last_error") is None, what)
L = game(False); L.execute("go(8) play() go(3)"); ok(L.eval("E.n.looks") == 0 and L.eval("E.n.loops") == 0 and L.eval("E.text(T)") is None, "off: nothing is done or drawn")
L = game(False); L.execute("go(8) STEP = '300' E.on = true go(3) play() go(3)"); ok(L.eval("E.n.loops") == 0 and L.eval("select(2, E.text(T))") is not None, "switched on in the middle of a run: not endless, and it says so")
L = game(); L.execute("go(8) play() FROZEN = true go(40)"); ok(L.eval("ASKED") == 3 and L.eval("E.snap == nil"), "the main script does not move: asked three times, then left alone")
L = game(); L.execute("go(8) STEP = '300' go(1) STEP = '100' go(8)"); ok(L.eval("E.n.runs") == 2, "a new run in the same level is looked at anew")
L = game(); L.execute("go(8) play() STEP, WAVE = '700', 6 go(3)"); ok(L.eval("E.n.loops") == 1 and L.eval("STEP") == "200", "SEEN 29 Dec: the game is at the results before the look: still taken back")
L = game(); L.execute("go(8) play() END.on = false STEP = '700' go(3)"); ok(L.eval("E.n.loops") == 0 and L.eval("(E.text(T))") == "ROUND 5", "the results of a death (nothing says the wave is over): left alone, the round stays on the screen")
L = game(); L.execute("go(8) KILLS = 7 E.spent = E.spent + 300 play() go(3) KILLS = 9 go(1)"); ok(L.eval("E.n.loops == 1 and E.scores()[1][2] == 9 and E.scores()[1][3] == 0 and E.scores()[1][4] == 300"), "the scoreboard goes on over a way back")
L.execute("DOWN = true go(2) DOWN = false go(1) pstat.hp = 0 go(3)"); ok(L.eval("E.scores()[1][3]") == 2, "a down is counted once, a death too")
L.execute("pstat.hp = 1000 go(20) CFG.retry = { over_at = T } go(2)"); ok(L.eval("E.scores()[1][3]") == 3, "held to the end by a Molded: the game over counts though the health never read 0")
L.execute("CH = 28 go(1) pstat.hp = 1000"); ok(L.eval("E.scores()[1][2] == 0 and E.scores()[1][3] == 0 and E.scores()[1][4] == 0"), "the next run begins at 0")
L = game(); L.execute("DRAWN = 0 draw = { filled_rect = function() DRAWN = DRAWN + 1 end, text = function(t) assert(type(t) == 'string') DRAWN = DRAWN + 1 end } go(8) E.draw(T)"); ok(L.eval("DRAWN") == 10, "it is drawn")
def at(passes): # just before the end of a pass
    L = game(); L.execute(f"go(8) play() E.passes = {passes - 1}"); return L
L = at(2); L.execute("go(2) FAT.alive, SLOW.alive = true, true go(1)")
ok(L.eval("(E.text(T))") == "ROUND 11" and L.eval("select(2, E.text(T))") == "BOSS ROUND: FAT MOLDED" and L.eval("STEP") == "200", "round 11 is the fat Molded's, wave 1")
ok(L.eval("TAGS.t1 == 2 and TAGS.t3 == 4 and TAGS.t2 == 2"), "the slow ones' tags are answered by the fat ones")
ok(L.eval("NEAR(FAT.h.Health, 1490) and NEAR(FAT.h.MaxHealth, 1490) and NEAR(SLOW.h.Health, 1240) and NEAR(RANK.rate, 1.2 * 1.27)"), "more health, the boss's most of all, and harder hits")
L.execute("FAT.h.Health, FAT.h.MaxHealth = 1000, 1000 go(1)"); ok(L.eval("NEAR(FAT.h.Health, 1490)"), "a boss whose point still had the mark of the visit before is raised all the same")
L.execute("FAT.alive = false go(1) FAT.h.Health = FAT.h.MaxHealth FAT.alive = true go(1)"); ok(L.eval("NEAR(FAT.h.Health, 1490)"), "a body used again is not raised twice")
L.execute("FAT.alive = false go(1) FAT.h.Health, FAT.h.MaxHealth = 1000, 1000 FAT.alive = true go(1)"); ok(L.eval("NEAR(FAT.h.Health, 1490)"), "... and one that came out as new is raised")
L.execute("SLOW.h.Health = 620 WAVE, STEP = 2, '300' go(2)"); ok(L.eval("(E.text(T))") == "ROUND 12" and L.eval("STEP") == "300" and L.eval("TAGS.t1") == 1 and L.eval("SLOW.h.Health == 620 and NEAR(RANK.rate, 1.2 * 1.14)"), "round 12 is wave 2 by itself; who is still there keeps its health")
L.execute("FAT.alive = false go(1) FAT.alive = true FAT.h.Health = FAT.h.MaxHealth go(1)"); ok(L.eval("NEAR(FAT.h.Health, 1280)"), "a fat one in an ordinary round is a Molded like the others")
L = at(3); L.execute("go(1) WAVE = 2 go(2)"); ok(L.eval("(E.text(T))") == "ROUND 16" and L.eval("STEP") == "300" and L.eval("E.signed") == 2, "round 16 is Jack's, wave 2")
L.execute("STEP = '350' go(40) n = E.n.loops STEP, WAVE = '400', 3 go(1) WAVE = 2 go(1)"); ok(L.eval("(E.text(T))") == "ROUND 17" and L.eval("STEP") == "300" and L.eval("E.n.loops == n + 1 and E.special == nil"), "after it back to wave 2, round 17")
L.execute("STEP, WAVE = '400', 3 go(3)"); ok(L.eval("(E.text(T))") == "ROUND 18" and L.eval("STEP") == "400", "... which goes on to wave 3 by itself")
L = at(4); L.execute("go(1) WAVE = 5 go(2)"); ok(L.eval("(E.text(T))") == "ROUND 21" and L.eval("STEP") == "600", "round 21 is the scissors Jack's, wave 5")
L.execute("END.on = false STEP = '650' go(9) END.on = true STEP, WAVE = '700', 6 go(1) WAVE = 2 go(1)"); ok(L.eval("(E.text(T))") == "ROUND 22" and L.eval("STEP") == "300", "after it wave 2, round 22")
L = at(1); L.execute("go(2)"); ok(L.eval("(E.text(T))") == "ROUND 6" and L.eval("E.special == nil and NEAR(RANK.rate, 1.2 * 1.02)"), "an ordinary round 6")
L.execute("SLOW.alive = true go(1)")
L = at(7); L.execute("go(2)"); ok(L.eval("(E.text(T))") == "ROUND 36" and L.eval("NEAR(select(2, E.level(36)), 2.5)"), "round 36: the fat ones again, tougher")
ok(L.eval("NEAR(SLOW.h.Health, 1000) and E.level(5) == 1 and NEAR(E.level(6), 1.04) and E.level(30) == 2 and E.level(99) == 2 and select(3, E.level(99)) == 1.5 and select(2, E.level(17)) == 1"), "how it rises, and where it stops")
ok(all(L.eval(f"select(2, E.level({b})) > E.level({b + 1}) and select(3, E.level({b})) > select(3, E.level({b + 1}))") for b in (11, 16, 21, 36, 61)), "a boss round is always above the next one")
L = at(2); L.execute("go(2) CH = 28 go(1)"); ok(L.eval("RANK.rate") == 1.2, "leaving in a boss round puts the hits back")
L = at(3); L.execute("go(1) WAVE = 2 go(2) E.on = false STEP, WAVE = '400', 3 go(2)"); ok(L.eval("STEP") == "400" and L.eval("(E.text(T))") == "ROUND 18", "the box taken away in Jack's round: the waves go on by themselves")
L = at(2); L.execute("CFG.bal.now = {} go(2)"); ok(L.eval("RANK.rate") == 1.2 and L.eval("E.special ~= nil"), "with the balancing on its number is left to it")
L = at(1); L.execute("E.SPECIAL[6] = LADY go(6)"); ok(L.eval("(E.text(T))") == "ROUND 6" and L.eval("E.M.W.bad == true and E.n.errors == 0 and E.n.signed > 0 and STEP == '200'"), "Marguerite cannot be brought in here: the round goes on without her")
L.execute("WAVE, STEP = 2, '300' go(2)"); ok(L.eval("E.M.W == nil and E.special == nil") and L.eval("(E.text(T))") == "ROUND 7", "... and is over like any other")
L = at(5); L.execute("go(6)"); ok(L.eval("(E.text(T))") == "ROUND 26" and L.eval("RANK.AnimationSpeedRateForMove == nil and NEAR(select(2, E.level(26)) * 15000, 100000) and select(3, E.level(26)) == 2.3"), "round 26: 100000 health, harder; the Molded are no faster")
L = at(5); L.execute("go(6) CH = 28 go(1)"); ok(L.eval("RANK.rate == 1.2"), "leaving in it puts the hits back")
import re
nj = [(a, b) for a, b in re.findall(r'\{ "(\^Jack_[^"]+)", "(FatE\d\d)" \}', src)]
ok(len(nj) == 4 and all(re.match(a, n) for (a, _), n in zip(nj, ("Jack_RollerE01", "Jack_RollerE02", "Jack_ScissorsE01", "Jack_ScissorsE02"))), "13.155: all four Jack points of the level are answered by a fat Molded outside his rounds")
raise SystemExit(1 if bad else 0)
# (13.137) TWO GAMES: the host leads, the joiner goes along
def two(h="", j=""):
    A, B = game(), game(False)
    for L, r in ((A, "host"), (B, "join")):
        L.execute(f"PEER = true state.role = '{r}' CLEANED = 0 CFG.sflags = {{ forget_after_load = function() CLEANED = CLEANED + 1 end }} CFG.flow = {{ peer = {{ [1] = {{ num = 650 }} }} }} CFG.match, CFG.waves = {{}}, {{}}")
    A.execute(h); B.execute(j); return A, B
def run(A, B, s, cut=False):
    for _ in range(int(s * 4)):
        for L in (A, B): L.execute("go(0.25)")
        for x, y in ((A, B), (B, A)):
            for m in list(x.eval("OUT").values()):
                if not cut: y.globals().HEAR(m)
            x.execute("OUT = {}")
def wave(L, w, step=None): L.execute(f"WAVE, STEP = {w}, '{step or w * 100 + 100}'")
A, B = two(); run(A, B, 8)
ok(B.eval("E.on and E.snap ~= nil") and A.eval("E.mate.ready"), "two: the joiner's run is endless because the host's is, and says it is ready")
for w in range(1, 6): wave(A, w); wave(B, w); run(A, B, 2)
wave(A, 5, 650); wave(B, 5, 650); run(A, B, 1)
B.execute("END.on = true"); run(A, B, 1); ok(B.eval("END.on == false and E.hop == 0 and E.n.held_back >= 1"), "two: the joiner's own end of wave 5 waits for the host's")
A.execute("END.on = true go(0.25)"); ok(A.eval("E.hop == 1 and E.is_apart == true"), "two: the host goes back; from that moment nothing of the story counts")
run(A, B, 0.5); ok(B.eval("E.hop == 1 and E.is_apart == true and E.passes == 1"), "two: the joiner goes along, with the same number")
run(A, B, 9); ok(A.eval("STEP") == "200" and B.eval("STEP") == "200" and B.eval("SIGNED") == 8 and A.eval("E.n.loops") == 1 and B.eval("E.n.loops") == 1, "two: both at step 200, the joiner's spawn points signed up, one way each")
ok(A.eval("not E.is_apart and CLEANED == 1 and CFG.flow.peer[1].num == nil") and B.eval("not E.is_apart and CLEANED == 1 and CFG.flow.peer[1].num == nil"), "two: together again, and what was left of the old round is forgotten on both sides")
ok(A.eval("#E.scores() == 2 and #E.scores()[2] == 4") and B.eval("(E.text(T))") == "ROUND 6", "two: a row for each player")
A, B = two(); A.execute("E.SPECIAL[6] = LADY"); B.execute("E.SPECIAL[6] = LADY"); run(A, B, 8); wave(A, 5, 650); wave(B, 5, 650); run(A, B, 1); A.execute("END.on = true"); run(A, B, 9)
ok(A.eval("E.special.name") == "FAT MOLDED" and B.eval("E.special.name") == "FAT MOLDED", "two: round 6 is the fat Molded, not Marguerite, in both")
A.execute("E.SPECIAL[11].wave = 2")
wave(A, 2); wave(B, 2); run(A, B, 1); A.execute("E.special.wave = 2"); B.execute("E.special.wave = 2"); run(A, B, 1); wave(B, 3); run(A, B, 1); n = B.eval("E.hop"); wave(A, 3); run(A, B, 9)
ok(n == 1 and A.eval("E.hop == 2 and STEP == '300' and E.special == nil") and B.eval("E.hop == 2 and STEP == '300' and E.special == nil"), "two: after a boss in wave 2 the host says 'back to 2', the joiner waits for it")
B.execute("CH = 28 go(1) CH = 31 STEP, WAVE = '100', 1"); run(A, B, 25); ok(B.eval("E.hop == 2 and E.passes == 1 and STEP == '300'"), "two: a joiner who starts the tape again is taken to the round being played")
A.execute("CH = 28 go(1) CH = 31 STEP, WAVE = '100', 1"); run(A, B, 25); ok(B.eval("E.hop == 0 and E.passes == 0 and STEP == '200'"), "two: the host began anew and the joiner did not: the joiner goes to round 1")
A, B = two(); run(A, B, 8); B.execute("E.snap, E.count = nil, -1"); wave(B, 5, 650); wave(A, 5, 650); run(A, B, 2); A.execute("END.on = true"); run(A, B, 3)
ok(A.eval("E.hop == 0 and STEP == '650'"), "two: the joiner is not ready: it ends after round 5 as always")
A, B = two(); run(A, B, 8); wave(B, 5, 650); run(A, B, 1); A.execute("CH = 28"); B.execute("END.on = true"); run(A, B, 14); B.execute("END.on = true"); run(A, B, 1)
ok(B.eval("END.on") is True, "two: the host is gone: the joiner's end is not held for ever")
A, B = two(); run(A, B, 8); wave(A, 5, 650); run(A, B, 1); A.execute("PEER = false E.mate = nil END.on = true"); A.execute("go(3)"); ok(A.eval("E.hop == 1 and STEP == '200'"), "two: the joiner left: the host goes on alone")
for L in (A, B): ok(L.eval("E.last_error") is None, "no error: " + str(L.eval("E.last_error")))
