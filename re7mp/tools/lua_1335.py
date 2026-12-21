# (13.35) Prop moves that hold: the receiver holds the other player's prop (KeyFramed lock, as the game's breakables), glides it, puts each body at its own offset and lets it go
# where the other player's came to rest; the sender sends the resting place once more. The real CFG.phys block under lupa, in a fake game: py -3.12 tools/lua_1335.py
import math, pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nCFG.phys = {")
phys_code = src[i:src.index("\n-- (12.5) THE SHADOW PUZZLE SYNC", i)]
bad = 0

def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute(r'''NOW = 100 PEER = true SENT = {} LOG = {} PROPS = {} HANDLERS = {}
os = { clock = function() return NOW end }
function log(s) LOG[#LOG + 1] = s end
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
sdk = { find_type_definition = function() return {} end, typeof = function(n) return n end }
tracer = { crumb = function() end, rbody_suspect = nil }
CFG = { guard = { why = function() return nil end }, flow = { mine_ch = 3 }, busy = { busy = false }, mold = { items = function(a) return a end } }
state = { local_pos = { x = 10, y = 0, z = 10 } }
player_object = function() return nil end
peer_present = function() return PEER end
as_text = function(v) return tostring(v) end
say = function() end
net_send = function(k, t) SENT[#SENT + 1] = { k = k, t = t } end
net_on = function(k, h) HANDLERS[k] = h end
local function obj(m, addr) return { m = m, addr = addr, call = function(self, name, ...) local f = self.m[name] if not f then error("no method " .. name) end return f(...) end,
    get_address = function(self) return self.addr end } end
local function qrot(q, v) -- the same turn, written again here
    local tx, ty, tz = 2 * (q.y * v.z - q.z * v.y), 2 * (q.z * v.x - q.x * v.z), 2 * (q.x * v.y - q.y * v.x)
    return { x = v.x + q.w * tx + (q.y * tz - q.z * ty), y = v.y + q.w * ty + (q.z * tx - q.x * tz), z = v.z + q.w * tz + (q.x * ty - q.y * tx) }
end
function make_prop(name, x, y, z, o)
    o = o or {}
    local pr = { name = name, pos = { x = x, y = y, z = z }, rot = { w = 1, x = 0, y = 0, z = 0 }, locks = {}, nb = o.nb or 1, lockcount = o.lockcount, boff = o.boff or { { x = 0, y = 0.25, z = 0 } },
        bpos = {}, brot = {}, sets = 0 }
    if pr.lockcount == nil then pr.lockcount = pr.nb end
    for k = 0, pr.nb - 1 do local b = pr.boff[k + 1] pr.bpos[k] = { x = x + b.x, y = y + b.y, z = z + b.z } pr.brot[k] = { w = 1, x = 0, y = 0, z = 0 } end
    if o.lock0 then pr.locks[0] = o.lock0 end
    local tr = obj({ get_Position = function() return Vector3f.new(pr.pos.x, pr.pos.y, pr.pos.z) end,
        set_Position = function(v) pr.pos = { x = v.x, y = v.y, z = v.z } pr.sets = pr.sets + 1 end,
        get_Rotation = function() return Quaternion.new(pr.rot.w, pr.rot.x, pr.rot.y, pr.rot.z) end,
        set_Rotation = function(q) pr.rot = { w = q.w, x = q.x, y = q.y, z = q.z } end }, name .. "tr")
    local rbs = obj({ get_NumRigidBodies = function() return pr.nb end,
        getPosition = function(k) local b = pr.bpos[k] return Vector3f.new(b.x, b.y, b.z) end,
        getRotation = function(k) local b = pr.brot[k] return Quaternion.new(b.w, b.x, b.y, b.z) end,
        ["setPosition(System.Int32, via.vec3)"] = function(k, v) pr.bpos[k] = { x = v.x, y = v.y, z = v.z } end,
        ["setRotation(System.Int32, via.Quaternion)"] = function(k, q) pr.brot[k] = { w = q.w, x = q.x, y = q.y, z = q.z } end,
        ["setLinearVelocity(System.Int32, via.vec3)"] = function() end, ["setAngularVelocity(System.Int32, via.vec3)"] = function() end,
        ["resetTransform()"] = function() log(name .. " reset") end,
        getLockStatesCount = function() return pr.lockcount end,
        getLockStates = function(k) return pr.locks[k] or 5 end,
        setLockStates = function(k, v) pr.locks[k] = v log(name .. " lock " .. k .. "=" .. v) end }, name .. "rbs")
    local go = obj({ get_Name = function() return name end, get_Transform = function() return tr end,
        ["getComponent(System.Type)"] = function(t) if t == "via.dynamics.RigidBodySet" then return rbs end return nil end }, name .. "go")
    pr.c = obj({ get_GameObject = function() return go end, disable = function() log(name .. " disable") end, enable = function() log(name .. " enable") end }, name)
    PROPS[name] = pr
    return pr
end
function scene_object() return obj({ ["findComponents(System.Type)"] = function() local l = {} for _, pr in pairs(PROPS) do l[#l + 1] = pr.c end return l end }) end
function live(secs) local stop = NOW + secs while NOW < stop - 1e-9 do NOW = NOW + 1 / 60 CFG.phys.update(NOW) end end
function msg(text) HANDLERS[29](text) end
function count(prefix) local n = 0 for _, s in ipairs(LOG) do if s:find(prefix, 1, true) == 1 then n = n + 1 end end return n end
function sent29() local l = {} for _, m in ipairs(SENT) do if m.k == 29 then l[#l + 1] = m.t end end return l end
function fresh() -- a new game: the block again, nothing known
    PROPS, LOG, SENT, HANDLERS, NOW, PEER = {}, {}, {}, {}, 100, true
    state.local_pos = { x = 5, y = 0, z = 5 } -- (looked at: within 12 m; not mine: over 2.5 m away)
end''')
def fresh():
    L.execute("fresh()")
    L.execute(phys_code)
def near(a, b, tol=0.005): return abs(a - b) < tol
N = lambda k: L.eval(f"CFG.phys.n.{k}")
P = lambda name: L.eval(f"PROPS['{name}']")
s45 = math.sqrt(0.5)

# 1. the other player's push: held, glided, each body at its offset, let go where it came to rest, still there 1 s later
fresh()
L.execute("make_prop('box_A', 1, 0, 0)")
L.execute("live(2)")
ok(L.eval("CFG.phys.status").startswith("1 props known"), "the prop is known: " + L.eval("CFG.phys.status"))
L.execute(f"msg('box_A@1.0,0.0,0.0|2.000|0.000|0.000|{s45:.4f}|{s45:.4f}|0.0000|0.0000|3')")
L.execute("live(0.1)")
p = P("box_A")
ok(p.locks[0] == 2 and N("held") == 1, "the first place heard: the body is held (lock state 2, KeyFramed)")
ok(1.2 < p.pos.x < 1.9, "it glides there, not jumps: %.2f after 0.1 s of 0.25" % p.pos.x)
L.execute("live(0.25)")
ok(near(p.pos.x, 2) and near(p.pos.y, 0), "it arrived: %.3f %.3f" % (p.pos.x, p.pos.y))
b = p.bpos[0]
ok(near(b.x, 2) and near(b.y, 0) and near(b.z, 0.25), "the body is at its own offset, turned with the object (0.25 m up, turned 90 degrees about x: 0 0 0.25): %.3f %.3f %.3f" % (b.x, b.y, b.z))
before = p.sets
L.execute("live(0.3)")
ok(p.sets == before, "held and arrived: nothing is written while it waits (%d writes)" % (p.sets - before))
L.execute("live(0.4)")
ok(N("settled") == 1 and p.locks[0] == 5, "no new place for 0.9 s: let go, the old lock (5) is back: settled %d, lock %s" % (N("settled"), p.locks[0]))
ok(L.eval("count('box_A disable')") >= 1 and L.eval("count('box_A enable')") >= 1, "let go inside the body off / on of 12.19")
L.execute("live(1.1)")
ok(N("stayed") == 1 and N("drifted") == 0 and N("replaced") == 0, "1 s later it is still there: stayed")
ok(len(L.eval("sent29()")) == 0, "the other player's prop is never sent back")

# 2. this game's physics moves it after it was let go: held and put back, then left (I am at it / twice already)
L.execute(f"msg('box_A@1.0,0.0,0.0|3.000|0.000|0.000|1.0000|0.0000|0.0000|0.0000|3')")
L.execute("live(1.2)")
ok(N("settled") == 2 and near(p.pos.x, 3), "a second push: let go at 3.0")
L.execute("PROPS.box_A.pos = { x = 3, y = -1.0, z = 0 }")  # it fell
L.execute("live(1.0)")
ok(N("replaced") == 1 and p.locks[0] == 2, "fell 1 m after it was let go: held again and put back")
L.execute("live(0.5)")
ok(near(p.pos.y, 0) and p.locks[0] == 5 and N("settled") == 3, "put back at its place and let go again after 0.6 s: y %.2f" % p.pos.y)
L.execute("live(1.2)")
ok(N("stayed") == 2, "and it stayed")
L.execute(f"msg('box_A@1.0,0.0,0.0|4.000|0.000|0.000|1.0000|0.0000|0.0000|0.0000|3')")
L.execute("live(1.2)")
L.execute("state.local_pos = { x = 4.5, y = 0, z = 0 } PROPS.box_A.pos = { x = 4.3, y = 0, z = 0.5 }")  # I walk up and it is knocked (by me)
L.execute("live(1.1)")
ok(N("drifted") == 1 and N("replaced") == 1, "moved while I am at it: left there (drifted), not put back")

# 3. a prop with no lock states is put in place every update instead; one the game switched off (lock 0) is not locked
fresh()
L.execute("make_prop('can_B', 1, 0, 0, { lockcount = 0 }) make_prop('lid_C', 5, 0, 0, { lock0 = 0 })")
L.execute("live(2)")
L.execute("msg('can_B@1.0,0.0,0.0|1.500|0.000|0.000|1.0000|0.0000|0.0000|0.0000|3') msg('lid_C@5.0,0.0,0.0|5.500|0.000|0.000|1.0000|0.0000|0.0000|0.0000|3')")
L.execute("live(0.4)")
c, d = P("can_B"), P("lid_C")
ok(N("not_held") == 2 and N("held") == 0 and L.eval("count('can_B lock')") == 0 and L.eval("count('lid_C lock')") == 0, "no lock states / a switched-off body: not locked")
before = c.sets
L.execute("live(0.2)")
ok(c.sets - before >= 10, "not held: put in place every update until it is let go (%d writes in 0.2 s)" % (c.sets - before))
ok(d.locks[0] == 0, "the switched-off body keeps the game's lock (0)")

# 4. the other player leaves while a prop is held: let go at once
fresh()
L.execute("make_prop('box_A', 1, 0, 0)")
L.execute("live(2)")
L.execute("msg('box_A@1.0,0.0,0.0|2.000|0.000|0.000|1.0000|0.0000|0.0000|0.0000|3')")
L.execute("live(0.3)")
ok(P("box_A").locks[0] == 2, "held")
L.execute("PEER = false")
L.execute("live(0.1)")
ok(P("box_A").locks[0] == 5 and N("let_go_early") == 1, "the other player left: let go, lock back")

# 5. two bodies: each at its own offset
fresh()
L.execute("make_prop('cart_D', 1, 0, 0, { nb = 2, boff = { { x = 0, y = 0.25, z = 0 }, { x = 0.5, y = 0, z = 0 } } })")
L.execute("live(2)")
L.execute(f"msg('cart_D@1.0,0.0,0.0|2.000|0.000|0.000|{s45:.4f}|0.0000|{s45:.4f}|0.0000|3')")
L.execute("live(0.4)")
e = P("cart_D")
b0, b1 = e.bpos[0], e.bpos[1]
ok(near(b0.x, 2) and near(b0.y, 0.25) and near(b1.x, 2) and near(b1.z, -0.5) and e.locks[0] == 2 and e.locks[1] == 2,
   "two bodies, turned 90 degrees about y: (2, 0.25, 0) and (2, 0, -0.5), both held: %.2f %.2f %.2f / %.2f %.2f %.2f" % (b0.x, b0.y, b0.z, b1.x, b1.y, b1.z))

# 6. the sender: every 5 cm once the prop is mine, and the resting place (and a turn) once more
fresh()
L.execute("make_prop('tire_B', 1, 0, 0) state.local_pos = { x = 1.5, y = 0, z = 0 }")
L.execute("live(2)")
L.execute("PROPS.tire_B.pos = { x = 1.3, y = 0, z = 0 }")
L.execute("live(0.2)")
m = list(L.eval("sent29()").values())
ok(len(m) == 1 and "|1.300|" in m[0], "pushed 0.3 m while I stand at it: sent: " + str(m))
L.execute("PROPS.tire_B.pos = { x = 1.38, y = 0, z = 0 }")
L.execute("live(0.3)")
m = list(L.eval("sent29()").values())
ok(len(m) == 2 and "|1.380|" in m[1], "mine: 8 cm more is sent (12.19 waited for 15 cm): " + str(m[-1:]))
L.execute("PROPS.tire_B.pos = { x = 1.41, y = 0, z = 0 }")
L.execute("live(0.3)")
ok(len(L.eval("sent29()")) == 2, "3 cm more: not sent while it might still move")
L.execute("live(0.4)")
m = list(L.eval("sent29()").values())
ok(len(m) == 3 and "|1.410|" in m[2] and N("rest_sent") == 1, "still for 0.4 s: the resting place is sent once: " + str(m[-1:]))
L.execute("live(1.0)")
ok(len(L.eval("sent29()")) == 3, "and not again while it lies still")
L.execute("PROPS.tire_B.rot = { w = 0.9962, x = 0, y = 0.0872, z = 0 }")  # turned 10 degrees where it lies
L.execute("live(0.7)")
m = list(L.eval("sent29()").values())
ok(len(m) == 4 and N("rest_sent") == 2 and "|0.9962|0.0000|0.0872|" in m[3], "turned in place: the turn is sent once: " + str(m[-1:]))
print("all good" if not bad else f"{bad} FAILED")
