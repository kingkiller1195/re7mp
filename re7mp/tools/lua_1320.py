# (13.20) the story's Retry for both, the joiner's hits on the Molded, hiding from Marguerite. The real script text with fake game objects: py -3.12 tools/lua_1320.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(head):
    i = src.index("\n" + head) + 1
    e, one = src.index("\nend\n", i) + 5, src.index("\n", i)
    return src[i:one] if src[i:one].endswith(" end") else src[i:e]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''clock = 100 os.clock = function() return clock end SENT = {} net_send = function(k, t) SENT[#SENT + 1] = t end say = function() end net_on = function() end
function sent() local t = table.concat(SENT, ";") SENT = {} return t end
tracer = { crumb = function() end } state = { role = "client" } peer_present = function() return true end pstat = {} death = { suppress_until = 0 } '''

# --- retry
L = LuaRuntime(); L.execute(BASE + '''HOOK = {} hook_method = function(t, m, pre, post) HOOK[m] = { pre = pre, post = post } return true end
KILLS = 0 RE7 = { kill_local_player = function() KILLS = KILLS + 1 return true end }
sdk = { find_type_definition = function() return {} end, get_managed_singleton = function() return { call = function(_, m) JUMPS = (JUMPS or 0) + 1 end } end }
CFG = { busy = { busy = false }, dw = { restart_asked = function() ASKED = true end } }''')
i = src.index("\nCFG.retry = {"); L.execute(src[i:src.index("\nnet_on(CFG.retry.MSG", i)])
L.execute(fn("function CFG.retry.update(now)")); L.execute("R = CFG.retry R.update(100)"); g = L.globals()
ok(g.R.hooked3 is True and L.eval("HOOK.loadFileAutoRequest ~= nil"), "the story's own load call is watched")
L.execute("HOOK.loadFileAutoRequest.pre()"); ok(g.sent() == "", "a load that is not the pause menu's Retry (Continue, a tape, the title) is not told")
L.execute("HOOK.updateStepRestart.pre() HOOK.loadFileAutoRequest.pre() HOOK.updateStepRestart.post()"); ok(g.sent() == "save", "the pause menu's Retry is told, once")
L.execute("R.mine_at = nil R.on_message('save', 100)"); ok(g.KILLS == 1 and g.JUMPS is None and g.ASKED, "the other game: game over, not the other episodes' restart call")
L.execute("R.over_at = 100 R.on_message('save', 101)"); ok(g.KILLS == 1, "a game over that is up already is not made twice")
L.execute("R.over_at = nil CFG.busy.busy = true R.on_message('save', 102) CFG.busy.busy = false R.update(103)"); ok(g.KILLS == 2, "heard during a load: done after it")
L.execute("R.on_message('go', 104)"); ok(g.JUMPS == 1 and g.KILLS == 2, "the other episodes' Retry works as before")

# --- the joiner's side of a hit
L = LuaRuntime(); L.execute(BASE + "enemy = {} CFG = {} HIT = { MSG = 9, R = { hp = {}, hpmax = {}, wrote = {}, sent_at = {}, recent = {}, n = { sent = 0 }, ATTACK_WIN_S = 1.5 } }")
L.execute(fn("function HIT.hp_read("))
L.execute('''HP = 3000 dc = { get_field = function() return { get_field = function(_, f) return f == "Health" and HP or 3000 end } end }
d = { xf = { call = function() return { x = 1, y = 2, z = 3 } end } } N = "Em4000_ab"
function look(hp) HP = hp HIT.hp_read(N, dc, d, clock, false) return sent() end look(3000)''')
g = L.globals()
ok(g.look(2700) == "", "health lost with no hit of mine is not told")
L.execute("HIT.R.part = { [N] = { part = 4, side = 0, at = 99.9 } }"); ok(g.look(2300).startswith("r|Em4000_ab|400|") , "a hit noted on a Molded is told, whatever the weapon")
clip = src[src.index('local an = a and slot == 1'):]; clip = clip[clip.index("if (") + 3:clip.index(" and enemy.hit and")]
f = L.eval("function(an) return " + clip + " and true or false end")
ok(all(f(x) for x in ("pl0000_MeleeAttackL", "pl0000_Knife_Pose_Attack", "pl0000_ChainSaw_PoseAttack_Start")) and not f("pl0000_Knife_Pose_End") and not f(""), "the stab and the chainsaw count as attacks")

# --- the host's side
L = LuaRuntime(); L.execute(BASE + '''CFG = { ids = { family = function(n) return n:sub(1, 6):lower() end }, pool = { EYES = {} } } enemy = { read_grab = function() return GRAB end }
HIT = { paused = {}, R = { n = {} }, FLOOR_FAMS = {}, quiet_why = function() end } read_health = function() return HP end enemy_is_dead = function() return false end
player_object = function() CALLS = (CALLS or 0) + 1 error("a damage call") end
hi = { get_field = function() return HP end, set_field = function(_, _, v) HP = v end } function E(n) return { name = n, dmg_comp = { get_field = function() return hi end } } end''')
L.execute(fn("function HIT.apply(")); L.execute('''GRAB = "Bite_EM:Judge" HP = 1700
a = HIT.apply(E("Em4000_ab"), 35, true) h1 = HP b = HIT.apply(E("Em4000_ab"), 5000, true) h2 = HP HP = 1700 c = HIT.apply(E("Em3000"), 35, true) e = HIT.apply(E("Em4000_ab"), 35) h3 = HP''')
g = L.globals()
ok(g.a and g.h1 == 1665, "a Molded that has hold of the host takes the joiner's damage")
ok(g.b and g.h2 == 1 and g.CALLS is None, "and is left at 1, with no damage call, by a killing one")
ok(not g.c and not g.e and g.h3 == 1700, "Jack in a grab, and a made-up hit, are refused as before")

# --- Marguerite
L = LuaRuntime(); L.execute(BASE + "A = { FEEL_M = 1.8, RUN_MPS = 2.8, HEAR_M = 6, SEE_M = 12, n = {} } CFG = { EYE_HEIGHT = 1.6 } enemy = { hit = { wall_between = function() return WALL end } } P = { x = 0, y = 0, z = 0 } Q = { x = 1.5, y = 1, z = 0 }")
L.execute("A.eye = { blocked = function() return nil end } CFG.ids = CFG.ids or { family = function() end }"); L.execute(fn("function A.notices(")); n = L.eval("function(w, s, low) WALL = w return (A.notices({}, P, Q, s, low)) end")
ok(n(True, 0, True) is False, "crouched behind cover 1.5 m from her: not noticed")
ok(n(False, 0, True) and n(None, 0, True) and n(True, 0, False) and n(True, 4, True), "in the open, cover not known, standing, or running: noticed as before")
sys.exit(bad)
