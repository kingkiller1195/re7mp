# 13.99997: a Molded the host's game puts away because the host walked off is brought back while the joiner is by it. py -3.12 tools/lua_1399997_near.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new(name):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''state = { local_pos = { x = 0, y = 0, z = 0 }, remote = { pos = { x = 3, y = 0, z = 0 } } } S = { want = {}, lines = {}, note = function(t) NOTE = t end }
BODY = { call = function(_, m) if m == "get_Name" then return "%s" end return { call = function() return { x = 1, y = 0, z = 0 } end } end }
P = { EnemyInstance = BODY, IsSpawned = true, IsAlive = true, suspendType = 0 } CFG = { mold = { points = { { id = "p1", s = { get_field = function(_, f) return P[f] end } } } }, molded = { apart = function() return APART == true end, is_bug = function(n) return n:find("^Em5") ~= nil end } }''' % name)
    a = src.index("S.near = { M = 10"); L.execute(src[a:src.index("\nfunction S.update(now)", a)])
    L.execute("T0 = 0 function look() T0 = T0 + 1 S.near.look(T0) end look() P.EnemyInstance, P.suspendType = nil, 1"); return L
back = lambda L: L.eval("S.want.p1 ~= nil")
L = new("Em4000"); L.execute("state.local_pos.x = 60 look()"); ok(back(L) and "Molded" in L.eval("NOTE"), "the host is 59 m away, the joiner 2 m: brought back")
L = new("Em4100"); L.execute("look()"); ok(not back(L), "the host is close: the game put it away on purpose, it stays away")
L.execute("state.local_pos.x = 60 look()"); ok(back(L), "the host walks off just after: brought back")
L = new("Em4000"); L.execute("state.local_pos.x = 60 state.remote.pos.x = 40 look()"); ok(not back(L), "the joiner is far away too: left")
L = new("Em4000"); L.execute("state.local_pos.x = 60 P.IsAlive = false look()"); ok(not back(L), "a dead one stays dead")
L = new("Em4000"); L.execute("state.local_pos.x = 60 for _ = 1, 9 do look() S.want = {} end"); ok(L.eval("S.near.n.resumed") == 4, "4 times a minute at most")
L = new("Em5400"); L.execute("look()"); ok(back(L), "an insect as before, wherever the host is")
L = new("Em5400"); L.execute("APART = true look()"); ok(not back(L), "far apart: insects are the joiner's own")
L = new("Em4000"); L.execute("APART = true state.local_pos.x = 60 look()"); ok(back(L), "far apart: a Molded all the same (seen in two copies)")
L = new("Em4000"); L.execute("S.near.seen = {} P.EnemyInstance, P.suspendType, APART = BODY, 0, true state.local_pos.x = 60 look() P.EnemyInstance, P.suspendType = nil, 1 look()"); ok(back(L), "and one that came out while we were apart")
L = new("Em4000"); L.execute("state.local_pos.x = 60 P.suspendType = 2 look() look()"); ok(not back(L) and L.eval("S.near.n.fell") == 1, "one that fell out of an unloaded room: left, noted once")
L = new("Em3000"); L.execute("state.local_pos.x = 60 look()"); ok(not back(L), "Jack is not touched")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
