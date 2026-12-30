# 13.150 and 13.151, guest house: who Mia's knife run is for, when her opening crawl is refused, the walk to a scene's start spot, the scene that is never shared. Run: py -3.12 tools/lua_13150_guesthouse.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

L = LuaRuntime(); L.execute("STEP = 600 CFG = { solo = { c01_step = function() return STEP end }, retry = {} } H = { THROW = {} }")
L.execute(cut("H.KNIFE_RUN_S = 60", "function H.throw_kind(tag)"))
run = lambda told, now, name="Em2000": (L.execute(f"H.THROW.told = {told}"), L.eval(f"H.knife_run('{name}', {now})"))[1]
ok(not run("nil", 100) and not run("{ S = 90 }", 100), "before the hold on the floor the usual rules decide")
ok(run("{ S = 80, M = 90 }", 106), "up from the floor: she runs for the host")
ok(not run("{ M = 90, F = 107 }", 108) and run("{ F = 20, M = 90 }", 100), "over once she has him for the knife; an earlier fight's does not count")
ok(not run("{ M = 90 }", 151) and not run("{ M = 90 }", 100, "Em3000"), "a minute at most, and only Mia")
L.execute("CFG.retry.over_at = 95"); ok(not run("{ M = 90 }", 100), "a Retry in between: begins anew"); L.execute("CFG.retry.over_at = nil STEP = 800"); ok(not run("{ M = 90 }", 100), "not in the axe fight")

L = LuaRuntime(); L.execute('''HOOK = nil sdk = { PreHookResult = { CALL_ORIGINAL = 0, SKIP_ORIGINAL = 1 }, to_ptr = function(v) return v end, hook = function(_, f) HOOK = f end,
 find_type_definition = function() return { get_method = function() return 1 end } end, to_managed_object = function(n) return { get_type_definition = function() return { get_full_name = function() return "app.Em2000.Action." .. n end } end } end }
 state = { role = "joiner" } H = { THROW = {}, bump = function() end }''')
L.execute(cut("function H.no_crawl()", "function H.mind_start(go, k)") + " H.no_crawl()")
def asked(a, mind="nil", knife="nil", role="joiner"): L.execute(f"H.THROW.mind, H.THROW.knife, state.role = {mind}, {knife}, '{role}'"); return L.eval(f"HOOK({{ 0, 0, '{a}' }})") == 0
C = "Chapter1Battle1Crawl"
ok(asked(C) and asked(C, "{ k = 'M' }", "true"), "the crawl is hers at the beginning, and on the way to the hold on the floor")
ok(not asked(C, "{ k = 'F' }") and not asked(C, "nil", "true") and not asked("Chapter1Battle1ThrowStairs", "nil", "true"), "not in the knife scene, and never after it")
ok(asked("Chapter1Battle2Walk", "nil", "true") and asked(C, "nil", "true", "host"), "everything else stays hers; the host's Mia is left alone")

def walk():
    L = LuaRuntime(); L.execute('''NOW, X, Z, P, WARPS, OUT, SAID = 0, -3.03, 0.62, 2, 0, 0, {} state = {} CFG = { marg = { jobs = {} } } U = { n = {}, event = function(t) SAID[#SAID + 1] = t end } sdk = { typeof = function(t) return t end }
 C = { get_field = function(_, n) if n == "Process" then return P elseif n == "EventStartPos" then return { x = -2.35, z = 0.37 } end return nil end, call = function(_, m) if m == "warpCoord" then WARPS = WARPS + 1 else OUT = OUT + 1 end end }
 G = { get_address = function() return 1 end, call = function() return C end } player_object = function() return G end give = { player_pose = function() return X, 0, Z end }''')
    L.execute(cut("U.WALK_S, U.WALK_AGAIN_S", "local function player_parts()"))
    L.execute("function go(till, vx) while NOW < till do NOW = NOW + 0.05 X = X + vx * 0.05 U.walk_in(NOW) for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end end"); return L
L = walk(); L.execute("go(1.0, 0.6) P = 6 go(9, 0)"); ok(L.eval("WARPS") == 0, "a walk that arrives is left alone")
L = walk(); L.execute("go(1.2, -0.2)"); ok(L.eval("WARPS") == 1, "away from the spot (0.2 m/s, as in the reports): put there within 1.2 s")
L = walk(); L.execute("X = -12 go(6, 1.2)"); ok(L.eval("WARPS") == 0, "a long way, and he gets closer: left alone")
L = walk(); L.execute("go(2.9, 0)"); a = L.eval("WARPS"); L.execute("go(3.4, 0)"); ok(a == 0 and L.eval("WARPS") == 1, "standing still: after 3 s")
L = walk(); L.execute("go(20, 0)"); ok(L.eval("WARPS") == 4 and L.eval("OUT") == 1, "the warp does not help: let out of the scene once, not locked for good")

# 13.151, the knocking: the stop is played at the real door, in both games, until the bathroom's 5 s are over
L = LuaRuntime(); L.execute('''NOW, X, Z, STOPS, SENT, DOORS = 0, 0, 0, {}, {}, { { -0.4, -1.1 }, { -13.6, 2.0 } } os = { clock = function() return NOW end } sdk = { typeof = function(t) return t end }
 CFG = { mold = { items = function(v) return v end }, npcwalk = { MSG = 40 } } function peer_present() return true end function net_send(_, t) SENT[#SENT + 1] = t end
 function door(x, z) local g = { call = function(_, m) if m == "get_Name" then return "sm0001_WoodDoor01A_Dynamic" end return { call = function() return { x = x, y = 0, z = z } end } end }
  return { call = function(_, m, id) if m == "get_GameObject" then return g end STOPS[#STOPS + 1] = x .. "/" .. id end } end
 function scene_object() return { call = function() local o = {} for _, d in ipairs(DOORS) do o[#o + 1] = door(d[1], d[2]) end return o end } end
 H = { step = 600, due = {}, n = {}, KN = { FROM = 400, TILL = 700, want = {} }, bump = function(k) H.n[k] = (H.n[k] or 0) + 1 end, note = function() end, throw_feet = function() return X, 0, Z end }
 function go(t) while NOW < t do NOW = NOW + 0.1 for i = #H.due, 1, -1 do if NOW >= H.due[i].at then table.remove(H.due, i).fn() end end end end''')
L.execute(cut('H.KNOCK = { DOOR', "-- THE KNOCKING STARTS AND ENDS IN BOTH GAMES (13.9999") + cut("function H.kn_heard(word)", "function H.knocking(now)"))
L.execute("H.knock_quiet(table.unpack(H.KNOCK.AFTER)) go(5.2)"); a = L.eval("#STOPS"); L.execute("go(12)")
ok(a == 2 and L.eval("#STOPS") == 4 and L.eval("STOPS[4]") == "-13.6/1923275494", "after the end the stop goes on past the bathroom's 5 s, at the door before the steps and no other")
L.execute("X, Z = -8, 0.3 H.knock_at_door()"); a = L.eval("#SENT"); L.execute("X, Z = -11.4, 0.6 H.knock_at_door() H.knock_at_door() go(20)")
ok(a == 0 and L.eval("#SENT") == 1 and L.eval("SENT[1]") == "KnockL|step|door||" and L.eval("#STOPS") == 7, "I am at the door: quiet here, and told once")
L.execute("H.kn_heard('door') go(30)"); ok(L.eval("#STOPS") == 10 and L.eval("H.KN.want.door") is None, "they are at the door: quiet here too")
L.execute("H.step = 700 H.knock_quiet(0) go(31)"); ok(L.eval("#STOPS") == 10, "not outside its part of the story")
L.execute("H.step, DOORS = 600, {} H.knock_quiet(0) go(32)"); ok(L.eval("H.n.knock_no_door") == 1, "no door loaded: said, nothing breaks")

n = src.count("S.NEVER[")
ok('CFG.story.NEVER = { c01e00_01 = true }' in src and n == 2, "Mia in her cell moves nobody: neither told nor followed")
raise SystemExit(1 if bad else 0)
