# 13.154: an unlock of the last try is not done after a shared retry. Run: py -3.12 tools/lua_13154_doors.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def world():
    L = LuaRuntime(); L.execute('''LOCKED, OPENED = true, 0 CFG = { dw = {}, door = { doors = {}, pending_unlock = {}, unlock_check = {}, ours = {}, n = { other_chapter = 0, pending_unlock_done = 0 }, note = function() end, chapter = function() return 5 end,
     get = function() return LOCKED end, try = function() LOCKED = false OPENED = OPENED + 1 end } }''')
    L.execute(cut("function CFG.door.old_try()", "-- (12.31i, 30 Nov night: \"the first door should not be synced")); return L
L = world(); L.execute("CFG.door.pending_unlock.x = 5 CFG.door.doors.x = { d = 1 } CFG.door.apply_pending(1)"); ok(L.eval("OPENED") == 1, "heard while an ordinary load ran: done after it, as before")
L = world(); L.execute("CFG.dw.restarting = {} CFG.door.pending_unlock.x = 5 CFG.door.unlock_check.y = {} CFG.door.doors.x = { d = 1 } CFG.door.apply_pending(1) CFG.dw.restarting = nil CFG.door.apply_pending(2)")
ok(L.eval("OPENED == 0 and LOCKED and next(CFG.door.unlock_check) == nil and CFG.door.n.old_try == 1"), "heard before or during a shared retry: forgotten, the door stays locked")
b = cut("function CFG.dw.restart_tick(now)", "if D.heal_at and now"); ok(b.index("CFG.door.old_try") < b.index("D.restarting, D.n_restarts = nil"), "forgotten while the retry still stands")
L = LuaRuntime(); L.execute("function step(L, now, dt) " + cut("L.stood, L.near_at = (now", "local need = away") + " end")
L.execute("a = {} for t = 1, 40 do step(a, t, 1) end x = a.stood for t = 100, 130 do step(a, t, 1) end"); ok(L.eval("x == 40 and a.stood == 31"), "two walks past a door do not add up to a minute")
L.execute("b = {} for t = 1, 61 do step(b, t, 1) end"); ok(L.eval("b.stood") == 61, "a minute at it is still a minute")
raise SystemExit(1 if bad else 0)
