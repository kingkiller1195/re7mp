# 13.83: the insect cabinet is read from its own machine and opened by it. py -3.12 tools/lua_1383_cabinet.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
i = src.index("P.CAB_OPEN = {"); code = src[i:src.index("\nfunction P.hold(now)", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("""P = { n = {}, MUTE_S = 3, events = {} } CFG = { marg = { jobs = {} } } st, flag = "InsectOn", false
function cc() end function gfield() return flag end function P.event(t) P.events[#P.events + 1] = t end
function P.parent_name(c) return c.par end function P.rest_state() return st end
fsm = { call = function(_, _, to) st = to end } function comp_of_type() return fsm end
go = { call = function(s) return s end }
r = { kind = "d", c = { par = "sm1668_InsectLocker01A_OpenClose" }, go = go, field = "NowDrawerOpen" } r2 = { kind = "d", c = { par = "sm1581_Locker01A_Drawer" }, go = go, field = "NowDrawerOpen" }""")
L.execute(code)
run = "for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {}"
ok(L.eval("P.read(r) == false"), "insects on it: shut")
ok(L.eval("P.cab_apply(r, true) == false") and L.eval("#CFG.marg.jobs") == 0, "waits while the insects are on it here")
L.execute('st = "InsectOff"'); ok(L.eval("P.read(r) == false and P.cab_apply(r, false) == true") and L.eval("#CFG.marg.jobs") == 0, "never shut again")
ok(L.eval("P.cab_apply(r, true)"), "opened"); L.execute(run)
ok(L.eval('st == "Gimmick_Open_start" and P.read(r) == true and P.n.cabinets == 1'), "by its own machine")
L.execute('st = ""'); ok(L.eval("P.read(r) == nil"), "machine not read: not known")
ok(L.eval("P.read(r2) == false and P.is_cab(r2) == false"), "every other drawer keeps its switch")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
