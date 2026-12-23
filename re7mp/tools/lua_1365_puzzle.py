# Shadow puzzles and Lucas's second TV (13.65), against a small stand-in of the game: py -3.12 tools/lua_1365_puzzle.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
new = lambda: lupa.LuaRuntime(unpack_returned_tuples=True)

# 1. my place while the puzzle's camera is 18 m under the room (the attic, places of the 23 Dec report)
def puzzle():
    L = new(); L.execute('''NOW, CUT = 100, false os = { clock = function() return NOW end } OBJ = { x = 10.7, y = 8.0, z = 9.9 }
    local t = { call = function(_, m) assert(m == "get_Position") return OBJ end } local go = { call = function() return t end }
    sdk = { get_managed_singleton = function() return { get_field = function() return go end } end }
    CFG = { EYE_HEIGHT = 1.6, low = { mine_feet = 1.55 }, guard = { cutscene = function() return CUT end }, body = { note = function() NOTES = (NOTES or 0) + 1 end } }''')
    L.execute(cut("CFG.puzcam = {", "-- The camera is the player's eyes"))
    L.execute('''function at(x, y, z, q, s) for _ = 1, (s or 0.04) / 0.04 do NOW = NOW + 0.04 P, Q = CFG.puzcam.place({ x = x, y = y, z = z }, q) end return P.x, P.y, P.z, Q end''')
    return L
L = puzzle(); at = L.globals().at
ok(at(10.7, 9.55, 9.9, "door") == (10.7, 9.55, 9.9, "door"), "walking: the camera is my place")
x, y, z, q = at(9.9, -10.5, 9.5, "shadow"); ok((x, round(y, 2), z, q) == (10.7, 9.55, 9.9, "door"), "the puzzle: my place stays at the stand, facing as before")
x, y, z, q = at(9.9, -10.5, 9.5, "shadow", 60); ok(round(y, 2) == 9.55 and L.eval("CFG.puzcam.away and CFG.puzcam.n == 1 and NOTES == 1"), "a minute of it: still, told once")
ok(at(10.7, 9.55, 9.9, "door")[1] == 9.55 and not L.eval("CFG.puzcam.away"), "over: the camera again")
at(9.9, -10.5, 9.5, "shadow"); ok(L.eval("CFG.puzcam.away and CFG.puzcam.n == 2"), "a second try counts again")
L = puzzle(); at = L.globals().at; at(10.7, 9.55, 9.9, "a"); L.execute("CUT = true"); ok(at(9.9, -10.5, 9.5, "b", 10)[1] == -10.5, "a cutscene's camera is left alone")
L.execute("CUT = false"); ok(at(9.9, -10.5, 9.5, "b")[1] > 9, "...and looked at again when the scene is over")
L = puzzle(); at = L.globals().at; at(10.7, 9.55, 9.9, "a"); L.execute("OBJ = { x = 30, y = -5, z = 2 }"); ok(at(30, -3.4, 2, "b", 5)[1] == -3.4, "a teleport or a load: the camera")
L = puzzle(); at = L.globals().at; L.execute("OBJ = nil"); at(0, 0, 0, "a"); ok(at(40, -30, 0, "b", 5)[1] == -30, "no player object: the camera")

# 2. the TV beside the D-series head
def tv(st):
    L = new(); L.execute('''NOW, FLAG, GUARD, TP, LINES = 0, false, nil, 0, {} GS = { n = {}, m = {}, FLAG_S = 8, flag_at = -100, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, note = function(t) LINES[#LINES + 1] = t end, state = function(f) return f.st end,
        put = function(f, s) f.st = s f.puts = (f.puts or 0) + 1 return true end, tv_tick = function() end, mend_tick = function() end, full = function(f, n) return n end } state = { local_pos = { x = 0, z = 0 }, render_pos = { x = 90, z = 0 } }
    tracer = { crumb = function() end } CFG = { gsync = GS, guard = { why = function() return GUARD end }, tp = { go = function() TP = TP + 1 end }, jackdo = { flag = function(n) return n == "c03_objective_MonitorEventEndInBackYard" and FLAG end } }''')
    L.execute(cut("GS.RUN_ON = {", "\n}\n") + "\n}")
    L.execute(cut("function GS.ran_out(", "-- the player's parts under the TV chair")); L.execute(cut("function GS.run_on(name)", "-- (13.54) a trigger of mine")); L.execute(cut("function GS.flag_tick(now)", "\nend\n") + "\nend")
    L.execute('''R = { name = "sm1468_TV02A_Event", st = "%s", since = 0 } R.fsm = { st = R.st, call = function(s, m, v) s.st = v s.puts = (s.puts or 0) + 1 end } GS.m.k = R U = GS.run_on(R.name)
    function told(a, b) return GS.told_step(U, a, b) end
    function heard(age) GS.serve_run("k", R, { { from = "newstate6D3CD45A", to = "TV_Movie", at = NOW - (age or 0) } }, NOW, U) return R.fsm.st end
    function tick(s) for _ = 1, s do NOW = NOW + 1 GS.flag_tick(NOW) end return R.fsm.st end''' % st); return L
L = tv("TV_Pic"); g = L.globals()
ok(g.told("newstate6D3CD45A", "TV_Movie") and not g.told("TV_Pic", "newstate6D3CD45A") and not g.told("TV_Movie", "TV_Off"), "told once, when the video starts")
ok(g.heard() == "TV_Movie" and L.eval("TP") == 0, "it plays here too, 90 m away, and nobody is moved")
L.execute("FLAG = true"); ok(g.tick(30) == "TV_Movie", "the flag of the other player's end does not cut mine short")
for st in ("newstate6D3CD45A", "TV_Movie", "newstateF0494732", "TV_Off_End"): ok(tv(st).globals().heard() == st, f"{st}: watching or watched, left alone")
ok(tv("TV_Off").globals().heard() == "TV_Movie", "the TV was still dark here: plays")
L = tv("TV_Off"); ok(L.globals().heard(200) == "TV_Off", "heard long ago: no video out of nowhere"); L.execute("FLAG = true"); ok(L.globals().tick(12) == "TV_Off_End" and L.eval("R.fsm.puts") == 1, "...it counts as watched, once")
ok(tv("TV_Pic").globals().tick(60) == "TV_Pic", "nobody has watched it (or after a Retry): it waits")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
