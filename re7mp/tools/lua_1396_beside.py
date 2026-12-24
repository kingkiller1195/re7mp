# Checks of 13.96 (greenhouse Marguerite's body beside her own place): py -3.12 tools/lua_1396_beside.py (needs lupa). Stand-ins only: nothing of this was run in a game
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True); E = L.eval
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute("""LOG = {} CFG = { mtree = { note = function(t) LOG[#LOG + 1] = t end }, eanim = { motion_of = function() return nil end } }
CFG.gpart = { qrot = function(q, v) local w, x, y, z = q[1], q[2], q[3], q[4] local tx, ty, tz = 2 * (y * v[3] - z * v[2]), 2 * (z * v[1] - x * v[3]), 2 * (x * v[2] - y * v[1])
  return { v[1] + w * tx + y * tz - z * ty, v[2] + w * ty + z * tx - x * tz, v[3] + w * tz + x * ty - y * tx } end }
sdk = { typeof = function() return nil end }
P, OFF, PIN = { x = 0, y = 0, z = 0 }, { x = 0, y = 0, z = 0 }, nil
ROT = { w = math.cos(0.6), x = 0, y = math.sin(0.6), z = 0 }
function V(x, y, z) return { x = x, y = y, z = z } end
function hip() if PIN then return PIN end local r = CFG.gpart.qrot({ ROT.w, ROT.x, ROT.y, ROT.z }, { 0.3, 1, 0.2 }) return V(P.x + r[1] + OFF.x, P.y + r[2] + OFF.y, P.z + r[3] + OFF.z) end
ONE = { w = 1, x = 0, y = 0, z = 0 }
rootj = { call = function(_, m) if m == "get_LocalPosition" then return V(0.3, 0, 0.2) elseif m == "get_LocalRotation" then return ONE end end }
hipj = { call = function(_, m) if m == "get_LocalPosition" then return V(0, 1, 0) elseif m == "get_LocalRotation" then return ONE elseif m == "get_Parent" then return rootj elseif m == "get_Position" then return hip() end end }
xf = { call = function(_, m) if m == "get_Position" then return P elseif m == "get_Rotation" then return ROT elseif m:find("getJointByName") then return hipj end end }
d = { xf = xf, go = { call = function() return nil end } } NOW = 0
function run(secs, hx) local n = math.floor(secs * 60 + 0.5) for _ = 1, n do NOW = NOW + 1 / 60 HX = hx local a, b, c = CFG.mtree.unbeside("Em3600", d, NOW) P = V(hx + a, b, c) end end
function miss() local h, r = hip(), CFG.gpart.qrot({ ROT.w, ROT.x, ROT.y, ROT.z }, { 0.3, 1, 0.2 }) return math.sqrt((h.x - HX - r[1]) ^ 2 + (h.y - r[2]) ^ 2 + (h.z - r[3]) ^ 2) end""")
L.execute(cut("CFG.mtree.B = { ON_M", "-- JOINER, just before she is put on the host's place"))
n = lambda k: E("CFG.mtree.B.n." + k)
L.execute("run(1, 0) run(1, 12)")
ok(n("times") == 0 and E("miss()") < 0.01, "nothing wrong: nothing done, a jump of the host's changes nothing")
L.execute("OFF = V(6, 1, -5) run(1, 12)")
ok(n("times") == 1 and E("miss()") < 0.01, "7.9 m beside: she stands on the host's place again")
L.execute("run(0.1, 28)"); ok(E("miss()") < 0.01, "the host's jumps 16 m: she goes along, still right")
L.execute("OFF = V(-3, 0, 9) run(1, 28)"); ok(E("miss()") < 0.01, "another offset: followed")
L.execute("OFF = V(0, 0, 0) run(1, 28)"); ok(E("miss()") < 0.01 and E("d.beside.on == nil"), "the offset has gone: the repair ends")
L.execute("PIN = V(20, 1, 0) run(3, 28)"); ok(n("gave_up") >= 1 and E("math.abs(P.x - 28) < 0.01 and d.beside.rest ~= nil"), "a body that does not come along: given up, her place is the host's")
L.execute("PIN = nil run(8, 28)"); ok(E("miss()") < 0.01, "and she is right once it is free")
for i in range(1, E("#LOG") + 1): print("     ", E("LOG[%d]" % i))
print("ALL OK" if not bad else "%d FAILED" % bad)
raise SystemExit(bad)
