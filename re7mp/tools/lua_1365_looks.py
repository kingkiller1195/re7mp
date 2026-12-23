# The wounds of both players' hits and the narrow gap walked from its other end (13.65), against a small stand-in of the game: py -3.12 tools/lua_1365_looks.py (needs lupa).
# The functions are cut out of lua/re7mp.lua.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i + 1)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# ---- the wounds: two games, his body stands and is turned differently in each
GAME = r'''
NOW = 100 os = { clock = function() return NOW end } SENT, PAINTS, HOOKS = {}, {}, {} HERE = true
function V(x, y, z) return { x = x, y = y, z = z } end Vector3f = { new = V }
function obj(o) A = (A or 0) + 1 local a = A * 16 OBJ = OBJ or {} OBJ[a] = o o.get_address = function() return a end o.a = a o.get_field = function(s, k) return s.f and s.f[k] end return o end
function list(t) return { call = function(_, m, i) if m == "get_Count" then return #t end return t[i + 1] end } end
ST = obj({}) ORDER = obj({ f = { Stamp = ST, UniqueId = 50 } })
sdk = { PreHookResult = {}, typeof = function(t) return t end, to_int64 = function(v) return v end, to_float = function(v) return v end, to_valuetype = function(v) return v end, to_managed_object = function(a) return OBJ[a] end,
  get_managed_singleton = function(t) assert(t == "app.RecordOrderContainer") return { get_field = function(_, k) return k == "ScarOrderList" and { get_field = function() return list({ ORDER }) end } or nil end } end,
  find_type_definition = function(t) return { get_method = function(_, m) return { t = t, m = m, call = function(_, this, id, ty) assert(this == nil and m == "getOrder" and ty == 1) return id == 50 and ORDER or nil end } end } end,
  hook = function(m, f) HOOKS[m.t] = f end }
function net_send(k, p) assert(k == 9 and #p <= 180, #p) SENT[#SENT + 1] = p end function peer_present() return HERE end
YAW = 0 BASE = V(0, 0, 0)
function body(name) local xf, sc, go
  local function joint(n, x, y, z) return { call = function(_, m) if m == "get_Name" then return n end local c, s = math.cos(YAW), math.sin(YAW)
     if m == "get_Position" then return V(BASE.x + c * x + s * z, BASE.y + y, BASE.z - s * x + c * z) end return { x = 0, y = math.sin(YAW / 2), z = 0, w = math.cos(YAW / 2) } end } end
  JOINTS = { joint("Hip", 0, 1, 0), joint("Chest", 0, 1.4, 0), joint("L_UpperArm", 0.2, 1.4, 0) }
  xf = { call = function(_, m, n) if m == "get_GameObject" then return go elseif m == "get_Parent" then return nil elseif m == "get_Position" then return BASE elseif m == "get_Joints" then return JOINTS end
     for _, j in ipairs(JOINTS) do if j:call("get_Name") == n then return j end end end }
  sc = obj({ f = {}, call = function(_, m, ...) if m == "get_GameObject" then return go elseif m == "get_Enabled" then return true end assert(m == CFG.scars.SIG) paint(...) end })
  go = obj({ call = function(_, m) if m == "get_Transform" then return xf end return PAINTER ~= false and sc or nil end }) SC = sc return { name = name, go = go } end
CFG = { marg = { jobs = {} }, mold = { items = function(t) return t end } } enemy = { hit = { MSG = 9 } }
'''
def new(name, yaw, x):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(GAME)
    L.execute(cut("CFG.scars = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (10.21) KILLS BOTH WAYS"))
    L.execute('''function paint(ty, p, d, st, an, dirv) if CFG.scars.mine then assert(st == ST and dirv == true and ty == 1) PAINTS[#PAINTS + 1] = { p = p, d = d, an = an } end
       HOOKS["app.StampController"]({ 0, SC.a, ty, p, d, st.a, an, 1 }) end
       function tick(s) for _ = 1, s * 20 do NOW = NOW + 0.05 CFG.scars.update(NOW) end end function jobs() for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end''')
    L.execute(f"YAW, BASE = {yaw}, V({x}, 0, 0) R = body('{name}') enemy.roots = {{ R }} CFG.scars.update(NOW)"); return L
H, J = new("Em3000", 0, 5), new("Em3000", 1.5707963, 5.5)
ok(H.eval("HOOKS['app.StampController'] ~= nil and HOOKS['app.EPVExpertCharacterBlood'] ~= nil"), "the painter and the hits are watched")
H.execute("paint(1, V(5.02, 1.41, 0.1), V(0, 0, -1), ST, 1.57) tick(0.2)"); m = H.eval("SENT[1]")
ok(H.eval("#SENT") == 1 and m.startswith("m|Em3000|5.0|0.0|0.0|50,Chest,"), f"a wound is told, held to the nearest bone: {m}")
J.globals().M = m[2:]; J.execute("CFG.scars.heard(M)"); ok(J.eval("#PAINTS") == 0, "not painted from the script's frame"); J.execute("jobs()")
p = J.eval("PAINTS[1]"); ok(J.eval("#PAINTS") == 1 and abs(p.p.x - 5.6) < .01 and abs(p.p.y - 1.41) < .01 and abs(p.p.z + .02) < .01, "painted once, in the same place of a body turned the other way")
ok(abs(p.d.x + 1) < .02 and abs(p.d.z) < .02 and abs(p.an - 1.57) < .001, "from the same side, at the same angle"); J.execute("tick(1)"); ok(J.eval("#SENT") == 0, "and not told back")
H.execute("for _ = 1, 5 do paint(1, V(5.02, 1.41, 0.1), V(0, 0, -1), ST, 0) end tick(1)"); ok(H.eval("#SENT") == 3 and H.eval("CFG.scars.n.told") == 6, "a blast goes in few messages, none of them cut off")
H.execute("paint(0, V(5, 1, 0), V(0, 0, 1), ST, 0) tick(1)"); ok(H.eval("#SENT") == 3, "blood on a blade is not a wound")
H.execute("HERE = false paint(1, V(5, 1, 0), V(0, 0, 1), ST, 0) tick(1)"); ok(H.eval("#SENT") == 3, "alone: nothing is sent")
J.execute("CFG.scars.heard(M) NOW = NOW + 5 jobs()"); ok(J.eval("#PAINTS") == 1 and J.eval("CFG.scars.n.late") == 1, "not after a load")
J.execute("PAINTER = false CFG.scars.heard(M) jobs() enemy.roots = {} CFG.scars.heard(M) CFG.scars.heard('Em3000|x') jobs()")
ok(J.eval("#PAINTS") == 1 and J.eval("CFG.scars.n.no_painter") == 1 and J.eval("CFG.scars.n.no_enemy") == 1 and J.eval("CFG.scars.n.errors") == 0, "no painter, no such enemy, a broken message: left alone")

# ---- the narrow gap
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('CFG = { jack = { BANK = 30, n = {} }, gmot = { n = setmetatable({}, { __index = function() return 0 end }), shown = 0, missing = {}, BLEND = 8, note = function() end } } state = { speed = 1 } LOG = {} tracer = { crumb = function() end }')
L.execute(cut("function CFG.jack.mirrored(", "function CFG.jack.want(")); L.execute(cut("function CFG.gmot.play(", "function CFG.gmot.hand_back("))
L.execute('''CFG.jack.join_tick = function() end layer = { m = false, call = function(s, k, v) if k == "set_MirrorSymmetry" then s.m = v end end }
CFG.gmot.set_type = function() end CFG.gmot.build_layer = function() return layer end CFG.gmot.change = function(l, b, id) if id == 1 then l.m = true end return true end T = 0
function walk(clip, id, path) T = T + 0.1 local r = { clip = clip, path = path or "Animation/Props/NarrowArea/motlist/NarrowArea.motlist" }
  local w = (clip == 3 or clip == 4) and CFG.jack.sidestep(r, id, "x", T) or { key = "k" .. id, bank = 30, id = id, how = "scripted move", mirror = CFG.jack.mirrored(r) } CFG.gmot.play({ m = layer }, w, T) return layer.m, w.id end''')
walk = L.globals().walk
L.execute("CFG.jack.narrow_back = false"); ok([walk(c, i) for c, i in ((0, 0), (2, 10), (3, 11), (4, 12), (5, 13))] == [(False, i) for i in (0, 10, 11, 12, 13)], "from the front: every clip as it is, forward 11, back 12")
L.execute("CFG.jack.narrow_back = true"); ok([walk(c, i) for c, i in ((1, 1), (2, 10), (3, 11), (4, 12), (6, 14))] == [(True, i) for i in (1, 10, 11, 12, 14)], "from the back: all of them mirrored")
ok(walk(7, 7, "Animation/Props/LowCeilingArea/x.motlist")[0] is False, "the next move is not mirrored any more")
h = cut("function CFG.jack.on_msg(", "\nend\n"); ok("clip == 0 or clip == 1) then J.narrow_back = clip == 1" in h and "J.remote, J.narrow_back = nil, nil" in h, "the start they play says which end; over with the move")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
