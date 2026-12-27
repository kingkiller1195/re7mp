# 13.999991: where a dropped item is laid, and when a fallen Molded's body goes. py -3.12 tools/lua_13999991_general.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# a room of boxes { x0, x1, y0, y1, z0, z1 }; a ray is looked at every 5 mm
def room(boxes):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute("BOX = {" + ",".join("{%s}" % ",".join(map(str, b)) for b in boxes) + '''} give = {} CFG = { aim = { eye = { blocked = function(a, b)
        local d = math.sqrt((a.x-b.x)^2 + (a.y-b.y)^2 + (a.z-b.z)^2) local n = math.max(1, math.ceil(d / 0.005))
        for i = 0, n do local k = i / n local x, y, z = a.x+(b.x-a.x)*k, a.y+(b.y-a.y)*k, a.z+(b.z-a.z)*k for _, q in ipairs(BOX) do if x >= q[1] and x <= q[2] and y >= q[3] and y <= q[4] and z >= q[5] and z <= q[6] then return true end end end return false end } } }''')
    L.execute(cut("give.DROP_M = 1.5", "\nfunction give.drop_far("))
    return L.eval("{ give.drop_spot(0, 0, 0, 0, 1) }")
floor = (-9, 9, -1, 0, -9, 9)
p = room([floor]); ok(p and abs(p[3] - 1.5) < 0.01 and abs(p[2] - 0.03) < 0.03, "open floor: 1.5 m ahead, on the floor")
p = room([floor, (-2, 2, 0, 0.8, 0.6, 3)]); ok(p and 0.78 < p[2] < 0.88, "in front of a table: on it, not under it")
p = room([floor, (-9, 9, 0, 3, 0.7, 2)]); ok(p and p[3] < 0.7 and abs(p[1]) > 0.5, "nose to a long wall: beside the player, before the wall")
p = room([floor, (-9, 9, 0, 3, 0.4, 2)]); ok(p[1] is None, "hard against it: nothing to be seen, the old way decides")
p = room([floor, (-0.5, 0.5, 0, 3, 0.7, 2)]); ok(p and abs(p[1]) > 0.5, "a post in front: beside it")
# the body
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''sdk = { typeof = function(t) return t end } A = { b = 10, m = 3503, f = 0, last = 310 } LAY = { call = function(_, k) return ({ get_EndFrame = A.last, get_MotionBankID = A.b, get_MotionID = A.m, get_Frame = A.f })[k] end }
MOT = { call = function() return LAY end } GO = { call = function() return MOT end } CFG = { deadhide = {}, mold = { falls = function(n) return n == "Em4000_x" and "4000" or nil end } } it = { at = 0, go = GO, fell = false, rec = { name = "Em4000_x" } }''')
L.execute(cut("function CFG.deadhide.fall_over(", "\nfunction CFG.deadhide.falling("))
ev = lambda t: L.eval("CFG.deadhide.fall_over(it, %s)" % t)
L.execute("A.f = 120"); ok(ev(2.5) is False, "it still falls: it stays")
L.execute("A.f = 310"); ok(ev(5.2) is False and ev(5.5) is True and L.eval("it.fell") is True, "the fall has played out: gone 0.2 s later")
L.execute("it = { at = 0, go = GO, rec = { name = 'Em4000_x' } } A.m = 1000"); ok(ev(5) is False and ev(6) is False, "one that stands (no fall's clip): left to the old rule")
L.execute("it = { at = 0, go = GO, rec = { name = 'Em5400_x' } } A.m = 3503"); ok(ev(5) is False and ev(6) is False, "an insect: not touched")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
