# (13.59) What the other player is seen holding, and the lock's own tool in my hand. The real script text with a strict stand-in of the game: py -3.12 tools/lua_1359_items.py (needs lupa)
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
def fn(head): return cut("\nfunction " + head, "\nend\n") + "end\n"
def local_fn(head): return cut("\nlocal function " + head, "\nend\n").replace("local function", "function", 1) + "end\n"
L = LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''
clock = 100 os.clock = function() return clock end tracer = { crumb = function() end, crumb_idle = function() end } sdk = { typeof = function(t) return t end }
-- an object answers only what its type has: anything else is an error, as in the game
ADDR = 0
function obj(m, f) ADDR = ADDR + 1 local a = ADDR local o = { m = m, f = f or {} }
  function o.get_address() return a end
  function o.get_field(_, k) if o.f[k] == nil and not (o.has or {})[k] then error("no field " .. k) end return o.f[k] end
  function o.set_field(_, k, v) o.f[k] = v end
  function o.call(_, k, ...) local v = m[k:match("^[%w_]+")] if v == nil then error("no method " .. k) end if type(v) == "function" then return v(...) end return v end
  return o end
function go(name, comps, t) t = t or {} local g g = obj({ get_Name = name, get_Draw = function() return t.drawn end, get_DrawSelf = function() return t.drawn end, set_DrawSelf = function(v) t.drawn = v end,
    getComponent = function(c) return comps[c] end, get_Transform = function() return g.xf end })
  local kids = t.kids or {}
  local function node(l, i) local k = l[i] if not k then return nil end k.xf.m.get_Next = function() return node(l, i + 1) end return k.xf end
  g.xf = obj({ get_Child = function() return node(kids, 1) end, get_Next = function() return nil end, get_GameObject = function() return g end, get_LocalPosition = { x = -0.08, y = -0.04, z = 0.0 },
    get_LocalRotation = { w = 1.0, x = 0.0, y = 0.0, z = 0.0 }, get_ParentJoint = "R_Wep", get_Position = { x = 0.0, y = 0.0, z = 0.0 }, get_Parent = function() return nil end }) return g end
function item(name, mesh, drawn, weapon, noitem) -- a thing that hangs under the player: with or without the game's app.Weapon
  return go(name, { ["app.Item"] = not noitem and obj({ get_weapon = function() return weapon and {} or nil end }) or nil, ["app.Weapon"] = weapon and {} or nil,
    ["via.render.Mesh"] = mesh and { getMesh = mesh .. ".mesh", get_Material = mesh .. ".mdf2" } or nil }, { drawn = drawn }) end
function player_object() return ME end
function hands(...) ME = go("Pl0000", {}, { kids = { ... } }) end
CFG = { wpn = { go_name = function(g) return g:call("get_Name") end }, mprobe = { text = function(t) return t end, try = function(c, names) return c[names[1]] end }, mbank = { read_at = 100, overlay_is = function() return false end },
  body = {} }
''')
L.execute(cut("CFG.wmesh = {", "\n}\n") + "}\nW = CFG.wmesh")
L.execute(local_fn("stem(p, ext)") + local_fn("drawn(go)") + cut("\nW.HEAL_CLIPS = ", "\nfunction W.i_heal"))
L.execute(cut("\nW.tallies = {", "\nfunction W.tally"))
for h in ("W.tally(what, name)", "W.held_kind(go, item)", "W.eval(go, name)", "W.i_heal(now)", "W.scan_local()"): L.execute(fn(h))
L.execute(cut("\nfunction W.their_weapon()", "\nfunction W.tick(now)"))
g = L.globals()
def held(expr):
    L.execute("hands(" + expr + ") r = W.scan_local()"); return g.r and g.r.name
P = '"Props/x/x"'
ok(held(f'item("sm1927_Stimulant_Item", {P}, true, true)') == "sm1927_Stimulant_Item", "the steroids (the game: Stimulant) are told")
ok(held(f'item("sm1928_Depressant_Item", {P}, true, true)') and held(f'item("sm2130_Timebomb_Item", {P}, true, true)') and held('item("ChainCutter", "Weapon/wp1100_chaincutter/wp1100_chaincutter", true, true)'),
   "the stabiliser, the time bomb and the bolt cutters by the same rule")
ok(held(f'item("sm1927_Stimulant_Item", {P}, false, true)') is None, "not drawn: not told")
ok(held(f'item("sm1787_DiamondDoorKey01A_Get", {P}, true, false)') is None and held(f'item("sm2241_EthanLeg_DetailSearchItem", {P}, true, false)') is None
   and held(f'item("wp1011_HandgunBullet_Get", {P}, true, false)') is None, "a key, a leg or a box of bullets just picked up is not in the hand")
ok(g.W.tallies.left_out["wp1011_HandgunBullet_Get"] == 1, "what was left out is counted by name for the report")
ok(held('item("wp0070_CircularSaw_Item", "Weapon/wp0070/wp0070", true, false, true)') == "wp0070_CircularSaw_Item", "a wpNNNN object that cannot be asked is shown as before")
ok(held('item("wp1210_Handgun_Item", "Weapon/wp1210/wp1210", true, true), ' + f'item("sm1927_Stimulant_Item", {P}, true, true)') == "wp1210_Handgun_Item", "a gun drawn, no injection: the gun")
L.execute('CFG.mbank.act = { bank = 0, motion = 1, name = "pl0000_Hands_Injection" }')
ok(held('item("wp1210_Handgun_Item", "Weapon/wp1210/wp1210", true, true), ' + f'item("sm1927_Stimulant_Item", {P}, true, true)') == "sm1927_Stimulant_Item", "while the injection plays the syringe comes before the gun")
# the tools of scripted moves
L.execute('REMOTE = nil CFG.jack = { alive = function() return true end } function theirs(l) CFG.jack.remote = l and { path = "Animation/SetModel/" .. l .. "/motlist/" .. l .. ".motlist" } t, m = W.their_weapon() end theirs()')
ok(g.t is None and g.m is False, "nothing told, no move: nothing in their hand")
L.execute('theirs("sm9274")')
def close(a, b): return all(abs(x - y) < 1e-3 for x, y in zip(a, b))
ok("sm2186" in g.t.key and g.m is True and close((g.t.px, g.t.py, g.t.pz), (-0.035, -0.055, -0.081)), "the corrosive bottle where the game holds it")
# the turn y, x, z of (150, 60, 90) as a matrix, by hand
import math
def rot(q, v):
    w, x, y, z = q; a = (y * v[2] - z * v[1] + w * v[0], z * v[0] - x * v[2] + w * v[1], x * v[1] - y * v[0] + w * v[2]); return (v[0] + 2 * (y * a[2] - z * a[1]), v[1] + 2 * (z * a[0] - x * a[2]), v[2] + 2 * (x * a[1] - y * a[0]))
def rx(v, d): c, s = math.cos(math.radians(d)), math.sin(math.radians(d)); return (v[0], c * v[1] - s * v[2], s * v[1] + c * v[2])
def ry(v, d): c, s = math.cos(math.radians(d)), math.sin(math.radians(d)); return (c * v[0] + s * v[2], v[1], -s * v[0] + c * v[2])
def rz(v, d): c, s = math.cos(math.radians(d)), math.sin(math.radians(d)); return (c * v[0] - s * v[1], s * v[0] + c * v[1], v[2])
q = (g.t.qw, g.t.qx, g.t.qy, g.t.qz)
ok(all(close(rot(q, v), ry(rx(rz(v, 90), 150), 60)) for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1))), "and turned as the game turns it (z, then x, then y)")
L.execute('theirs("sm0316")'); ok("wp1100" in g.t.key and g.t.px == 0 and abs(g.t.qw - 1) < 1e-9, "the cutters at the joint itself")
L.execute('theirs("sm1790")'); ok("sm1816" in g.t.key, "the straw doll over the stove")
L.execute('theirs("sm2139")'); ok(g.t.joint == "R_Hand" and "wp1190" in g.t.key, "the knife on the tape")
L.execute('theirs() W.got = { key = W.CUTTERS.key, grip = W.CUTTERS.grip } theirs()'); ok(g.t is None, "cutters told by the cut, after it: not shown")
L.execute('W.got = { key = W.CUTTERS.key, grip = "-0.106 -0.020 0.033 1.0000 0.0000 0.0000 0.0000 R_Wep" } theirs()'); ok(g.t is not None, "cutters really held: shown")
# the lock's own tool in my hand
L.execute('A = { WALK_VISITS = 60, WALK_DEPTH = 6, WALK_SIBLINGS = 30, MAX_PARTS = 3, n = { events = 0, parts_pointed = 0, errors = 0 }, retargeted = {}, NOTES = {}, ready = function() return true end, note = function(t) A.NOTES[#A.NOTES + 1] = t end }')
L.execute(local_fn("cc(o, ...)") if "\nlocal function cc(o, ...)" in src else "")
L.execute(cut("A.HAND_JOINTS = ", "\nfunction A.hide_tools") + fn("A.hide_tools()") + fn("A.retarget(c, key, near)"))
L.execute('''A.there = function() return true end A.go = go("VrDummyPlayer", {}) hands()
CUT, PEN = go("ChainCutter", {}, { drawn = true }), go("sm1762_Pen_GimmickDraw", {}, { drawn = true }) CLOWN = go("sm1685_TattooDoll", {})
function part(joint, player, target, root) return go("part", { ["app.GameEventAction"] = obj({ get_isTargetPlayer = player }, { RootJointName = joint, TargetObjTemp = target, RootObjTemp = root }) }) end
lock = go("sm0316_CutChain01A_ChainCut", {}, { kids = { part("", true, ME, nil), part("R_Wep", false, CUT, ME), part("L_Hand", false, PEN, CLOWN) } })
n = A.retarget(obj({ get_GameObject = lock }), "chain") A.hide_tools() before = CUT:call("get_DrawSelf") A.event.started = true A.hide_tools() A.hide_tools()''')
ok(g.n == 1 and len(g.A.retargeted) == 1, "one player part is pointed at the stand-in, as before")
ok(L.eval("before") is True and L.eval('CUT:call("get_DrawSelf")') is False and L.eval("#A.NOTES") == 2, "the lock's cutters are hidden from my hand once the move plays, said once")
ok(L.eval('PEN:call("get_DrawSelf")') is True, "a pen in the clown's hand is left alone")
sys.exit(1 if bad else 0)
