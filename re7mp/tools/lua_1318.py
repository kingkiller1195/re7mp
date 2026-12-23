# (13.18) the healing bottle and its splash on the other body. The real script text with fake game objects: py -3.12 tools/lua_1318.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(head):
    i = src.index("\n" + head) + 1
    return src[i:src.index("\nend\n", i) + 5]
L = LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''
clock = 100 os.clock = function() return clock end
tracer = { crumb = function() end } sdk = { typeof = function(t) return t end } state = { pose = {} } LOADED = {} JOBS = {}
W = { n = { scans = 0, not_a_weapon = 0, skipped_named = 0 }, SKIP = {}, PICKED_UP = { "_Get", "DetailSearch", "Bullet" }, REMEDIES = { "antisepticsolution" }, tally = function() end, REMEDY = "antisepticsolution", MAX_OBJECTS = 100, MAX_DEPTH = 2, alive = function() return true end }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
function tr(p, q, joints) return { p = p, q = q, call = function(s, m, v) if m == "get_Position" then return s.p elseif m == "get_Rotation" then return s.q elseif m == "set_Position" then s.p = v elseif m == "set_Rotation" then s.q = v
  elseif m == "getJointByName" then return joints and joints[v] end end } end
id = { w = 1, x = 0, y = 0, z = 0 }
CFG = { wmesh = W, wpn = { go_name = function(g) return g.name end }, mprobe = { text = function(t) return t end, try = function(c, names) return c[names[1]] end }, busy = { busy = false }, marg = { jobs = JOBS },
  mbank = { read_at = 100, overlay_is = function() return false end }, gmot = { rec = {} }, load = { holder = function(k, p) LOADED[#LOADED + 1] = p return {} end },
  body = { go = {}, xf = tr({ x = 1, y = 0, z = 2 }, id, { R_Wep = tr({ x = 1, y = 1, z = 2 }, id) }) }, snd = { fx_folder = function() return {} end } }
function CFG.snd.fx_part(path, name) local t = tr({}, id) return { path = path, act = 0, fx = { call = function(s, m, v) PARTS[name] = v end }, go = { call = function(_, m) if m == "get_Valid" then return true end return t end }, t = t } end PARTS = {}
function obj(name, mesh, drawn) return { name = name, call = function(_, m, t) if m == "get_Draw" then return drawn elseif t == "app.Item" then return {} elseif t == "app.Weapon" then return name:find("^sm%d+_%w+_Item$") and {} or nil elseif t == "via.render.Mesh" then return { getMesh = mesh .. ".mesh", get_Material = mesh .. ".mdf2" }
  elseif m == "get_Transform" then return { call = function(_, k) if k == "get_ParentJoint" then return "R_Wep" end end } end end } end
function hands(...) local l = { ... } local function node(i) return l[i] and { call = function(_, m) if m == "get_GameObject" then return l[i] elseif m == "get_Next" then return node(i + 1) end end } end
  PLAYER = { call = function() return { call = function(_, m) if m == "get_Child" then return node(1) end end } end } end
function player_object() return PLAYER end
B = CFG.body
''')
def local_fn(head): return fn("local function " + head).replace("local function", "function", 1)
L.execute(local_fn("stem(p, ext)") + local_fn("drawn(go)"))
i = src.index("\nW.HEAL_CLIPS = ") + 1; L.execute(src[i:src.index("\n", i)])
i = src.index("\nW.splash = {") + 1; L.execute(src[i:src.index("\n-- which heal", i)])
for h in ("held_kind(go, item)", "eval(go, name)", "i_heal(now)", "scan_local()", "they_heal(now)", "splash_tick(now)"): L.execute(fn("function W." + h))
L.execute('''gun = obj("wp1210_Handgun_Item", "Weapon/wp1210/wp1210", true) bottle = obj("sm1852_AntisepticSolutionMedium_Item", "Props/sm1852_AntisepticSolutionMedium/sm1852_AntisepticSolutionMedium", true) puzzle = obj("sm2080_CardKey01A_DetailSearchItem", "Props/sm2080/sm2080", true)
hands(bottle) a = W.scan_local() hands(puzzle) b = W.scan_local() hands(gun, bottle) c = W.scan_local() CFG.mbank.act = { bank = 0, motion = 2790 } d = W.scan_local()''')
g = L.globals(); W = g.W; S = W.splash
ok(g.a is not None and g.a.mesh.startswith("Props/sm1852") and g.a.joint == "R_Wep", "the bottle in my hand is told, with its joint")
ok(g.b is None, "a puzzle object is still not")
ok(g.c.name.startswith("wp1210") and g.d.name.startswith("sm1852"), "a gun that is still drawn: the bottle wins while I heal, only then")
def run(): L.execute("local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end")
L.execute("W.splash_tick(100)"); run()
ok(S.n.made == 3 and all(v == 2 for v in g.PARTS.values()) and len(g.LOADED) == 4, "made beforehand, silent, the bottles' models loaded")
L.execute('CFG.gmot.rec.act_key = "1/0/2790/0/x3" W.splash_tick(101)'); run()
ok(g.PARTS["re7mp_heal_arm"] == 1 and g.PARTS["re7mp_heal_bottle"] == 1 and g.PARTS["re7mp_heal_arm_one"] == 2, "their arms begin the heal: both effects start")
ok(abs(S.parts.bottle.t.p.y - 1.125) < 1e-9 and S.parts.arm.t.p.x == 1 and S.parts.arm.t.p.y == 0, "one at the hand, one at the body's root")
L.execute('local h = math.sqrt(0.5) W.copy = { parented = true, key = "Props/sm1852_AntisepticSolutionMedium", xf = tr({ x = 5, y = 1, z = 0 }, { w = h, x = 0, y = 0, z = h }) } W.splash_tick(102)')
ok(abs(S.parts.bottle.t.p.x - 4.875) < 1e-6 and abs(S.parts.bottle.t.p.y - 1.001) < 1e-6, "a tilted bottle pours from its mouth")
L.execute('CFG.gmot.rec.act_key = nil W.splash_tick(103)'); run()
ok(g.PARTS["re7mp_heal_arm"] == 3 and S.n.stopped == 1 and S.on is None, "the heal is over: the liquid runs out")
L.execute('CFG.busy.busy = true W.splash_tick(104) CFG.busy.busy = false CFG.busy.ended_at = 105 W.splash_tick(120)'); run()
ok(S.n.made == 6, "after a load they are made again")
sys.exit(1 if bad else 0)
