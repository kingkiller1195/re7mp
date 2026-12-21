# (13.19) the note that starts the call, Marguerite's turn, the insects' death, the host's clip on the copies, the Molded limbs. The real script text with fake game objects: py -3.12 tools/lua_1319.py
import math, pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(head):
    i = src.index("\n" + head) + 1
    e, one = src.index("\nend\n", i) + 5, src.index("\n", i)
    return src[i:one] if src[i:one].endswith(" end") else src[i:e]
L = LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''
clock = 100 os.clock = function() return clock end
NOTES = {} tracer = { crumb = function() end } sdk = { typeof = function(t) return t end } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } state = { role = "client" }
CFG = { marg = { jobs = {} }, eanim = { EMPTY = 4294967295 }, door = { get = function(o, m) return o[m] end, try = function(o, m, v) o[m:gsub("set_", "get_")] = v end } }
enemy = { base = function(n) return n:match("^[^_]+") end, read_grab = function(e) return e.go.grab end }
function run() local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end
GS = { SCENE_WAIT_S = 60, FOLLOW_S = 3, n = {}, note = function(t) NOTES[#NOTES + 1] = t end, state = function(f) return f.st end }
CFG.mtree = { n = {}, note = function() end } T = CFG.mtree
CFG.molded = { n = {}, note = function(t) NOTES[#NOTES + 1] = t end, dying = {}, corpses = {}, copies = {}, brain = function(c, on) c.brain_on = on end } M = CFG.molded
''')
i = src.index("\nGS.RUN_ON = {"); L.execute(src[i:src.index("\n}\n", i) + 3])
for h in ("GS.ran_out(", "GS.told_step(", "GS.run_on(", "GS.serve_run("): L.execute(fn("function " + h))
L.execute('''
NM = "700_sm0113_CallingPhone_PhoneMessage_200_OldHouse2F_FFS" U = GS.run_on(NM)
function step(mine, from, to) local f = { st = mine } f.call = function(s, _, v) s.st = v end
  if not GS.told_step(U, from, to) then return "not told" end GS.serve_run("x/" .. NM, { fsm = f, name = NM }, { { from = from, to = to, at = 90 } }, 100, U) return f.st end''')
s = L.globals().step
ok(s("State00", "State00", "State01") == "State01", "they read the note: my call's script goes on as if I had")
ok(s("State01", "State01", "AdvancedEnd") == "State02", "their phone rings: mine is made to ring")
ok(s("StateEnd", "State00", "State01") == "StateEnd" and s("State01", "State00", "State01") == "State01", "mine already further: left alone")
ok(s("State00", "FlagCheck", "Heard") == "not told", "a save where the call was already heard does not make it ring")
L.execute(fn("function CFG.mtree.turn("))
L.execute('''UP = nil mc = { call = function(_, m, v) UP = v end } h = math.sqrt(0.5) d = { go = { call = function() return mc end }, xf = { call = function() return ROT end } }
CFG.mtree.turn(d, { x = h, y = 0, z = 0, w = h }, 100) ROT = { x = 0, y = 0, z = 0, w = 1 } CFG.mtree.turn(d, { x = h, y = 0, z = 0, w = h }, 100.02)''')
g = L.globals()
ok(abs(g.UP.z - 1) < 1e-6 and abs(g.UP.y) < 1e-6, "Marguerite on a wall: her movement part gets the wall's up")
ok(g.T.n.turned_back == 1 and g.T.turned_worst == 90, "and a body my game stood upright again is counted, with the angle")
for h in ("CFG.molded.die(", "CFG.molded.dying_tick(", "CFG.molded.hold_clip("): L.execute(fn("function " + h))
L.execute('''
function bug(act) local b = { did = {}, act = act } b.ac = { call = function(_, m) b.did[#b.did + 1] = m end }
  b.cac = { call = function() return { get_type_definition = function() return { get_full_name = function() return b.act end } end } end }
  b.go = { call = function(_, m, t) if m == "get_Valid" then return true end return b.ac end } return b end
function dies(act) local b = bug(act) M.dying = {} M.die("Em5400_a", b, 100) run() for k = 1, 4 do M.dying_tick(100 + k * 0.35) run() end return b, table.concat(b.did, " ") end
b1, d1 = dies("app.Em5400.Action.Dead") b2, d2 = dies("app.Em5400.Action.Idle")''')
ok(g.b1.brain_on is True and g.d1 == "", "a dead insect gets its own actions back; its own burst is enough")
ok(g.d2 == "requestDeadAction finishWingEffect setDeadParts requestDisperseEffect", "one that will not: asked again, then the burst is made, once")
L.execute('''function clip(name, lb, lm, grab) local c = { name = name, bank = 20, mid = 200, layer = { get_MotionBankID = lb, get_MotionID = lm }, go = { grab = grab, call = function() return { get_Enabled = true } end }, cac = { get_Enabled = true } }
  M.hold_clip(c, 100) return c end
c1 = clip("Em5400_a", 10, 1000) c2 = clip("Em4000_a", 0, 4294967295) c3 = clip("Em4000_a", 30, 5, "bite") c4 = clip("Em4000_a", 20, 200)''')
ok(g.c1.bank is None and g.c1.cac.get_Enabled is False, "the sitting clip on a flying insect: taken off, its own actions off again")
ok(g.c2.bank is None and g.M.n.molded_empty_layer == 1, "a Molded in a T-pose gets the host's clip again")
ok(g.c3.bank == 20 and g.c4.bank == 20, "one that holds somebody, or plays the right clip, is left alone")
# limbs
L.execute('''L = { SYNC_MASK = 31, SYNC_PARTS = { 0, 1, 2, 3, 4 }, PART_NAMES = { [0] = "Head", [1] = "LeftArm", [2] = "RightArm", [3] = "LeftLeg", [4] = "RightLeg" }, mesh_info = {}, n = {}, elements = function(c) return c end }
function bit_of(p) return 1 << p end
function unit(t, off, on) return { get_field = function(_, f) return ({ lostPartsType = t, offPartsNo = off, onPartsNo = on })[f] end } end
ctl = { tn = "app.Em4000ActionController", obj = { get_field = function() return { get_field = function() return { unit(0, { 1 }, { 6 }), unit(1, { 3 }, { 8 }), unit(2, { 2 }, { 7 }), unit(3, { 4 }, { 10 }), unit(4, { 5 }, { 9 }), unit(6, {}, {}) } end } end } }''')
L.execute(fn("local function int_list(").replace("local function", "function", 1))
for h in ("L.set_lost_name(", "L.mesh_units("): L.execute(fn("function " + h))
u = L.eval("L.mesh_units({}, ctl)")
ok([u[p].off[1] for p in range(5)] == [1, 3, 2, 4, 5] and [u[p].on[1] for p in range(5)] == [6, 8, 7, 10, 9], "all five limbs, each with its own mesh parts")
ok(L.eval("L.set_lost_name(ctl)") == "setLostParts(app.Em4000LostPartsUserData.Unit, System.Boolean)" and L.eval('L.set_lost_name({ tn = "app.Em4200ActionController" })') == "setLostParts(app.Em4200LostPartsUserData.Unit)", "the game's own record by its full name")
L.execute('''SENT = {} net_send = function(_, t) SENT[#SENT + 1] = t end note = function() end event = note parts_text = tostring L.MSG, L.recs, L.pending, L.DEAD_LOOK_S, L.DEAD_TELL_S, L.ANNOUNCE_S = 22, {}, {}, 5, 1.2, 10
L.n = setmetatable({}, { __index = function() return 0 end }) L.verify = note L.describe = note L.read_body = function() return MASK, ctl, "x" end dead_body = function() return DEAD end
cand = { name = "Em4000_a", rec = { go = { get_address = function() return 1 end } } }''')
L.execute(fn("function L.look("))
L.execute('MASK, DEAD = 0, false L.look(cand, 100) MASK, DEAD = 1, true L.look(cand, 100.5) MASK = 31 L.look(cand, 101) L.look(cand, 103)')
ok(list(g.SENT.values()) == ["l|Em4000_a|1"], "a head taken by the last shot is told; the body falling apart later is not")
sys.exit(1 if bad else 0)
