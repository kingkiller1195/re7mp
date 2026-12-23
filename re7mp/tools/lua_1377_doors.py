# (13.77) a drawer, locker or safe whose flag says open while its door stays shut, run from the real script text: py -3.12 tools/lua_1377_doors.py
import os, sys, lupa
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute("""NOW = 10 os.clock = function() return NOW end tracer = { crumb = function() end } SAID = {} CFG = { marg = { jobs = {} } }
    P = { checks = {}, tracked = {}, n = { checks_ok = 0, rethrown = 0 }, CHECK_S = 2.5, CHECK_TRIES = 3, MUTE_S = 3, hold = function() end, event = function(t) SAID[#SAID + 1] = t end, read = function() return FLAG end }
    function cc(o, m, ...) local a = { ... } local k, v = pcall(function() return o:call(m, table.unpack(a)) end) if k then return v end end function txt(v) return v or "" end
    LOGIC, MOTION, FLAG, WORKS = "StateCheck_ClosePause", "Gimmick_Open_PauseStart", true, 0
    local function m(n) return { call = function(_, f, v) if f:find("^getCurrent") then if n == "L" then return LOGIC end return MOTION end assert(f == "setCurrentState(System.String)", f) SET = n .. ":" .. v
        if WORKS == n then MOTION = "Gimmick_Open_PauseEnd" end end } end
    FSM, MF = m("L"), m("M") function comp_of_type(_, tn) if tn == "via.fsm.Fsm" then return FSM end return MF end
    local pg = {} local pt = { call = function() return pg end } local tr = { call = function() return pt end }
    r = { name = "sm2270", go = { call = function() return tr end }, c = { call = function(_, f, v) assert(f:find("^SetSwitch")) FLAG = v if WORKS == "S" and v then MOTION = "Gimmick_Open_PauseEnd" end end } } P.tracked.d = r
    function run(n) for _ = 1, n do NOW = NOW + 1 P.run_checks(NOW) for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end end function open() P.checks.d = { want = true, t = NOW, tries = 0 } end""")
    L.execute(cut("function P.rest_state(r)", "\n-- (13.67, 23 Dec, the owner: \"verify the fridge").replace("local function", "function") + cut("function P.run_checks(now)", "\n-----")); return L
L = game(); L.execute("open() WORKS = 'S' run(6)"); ok(L.eval("MOTION") == "Gimmick_Open_PauseEnd" and L.eval("P.n.rethrown") == 1 and L.eval("P.checks.d") is None, "the flag is open and the door shut: the switch is thrown again, once")
L = game(); L.execute("open() WORKS = 'L' run(12)"); ok(L.eval("SET") == "L:Open_Play" and L.eval("P.checks.d") is None and L.eval("P.n.rethrown") == 2, "that did not help: the door's own moving step")
L = game(); L.execute("open() WORKS = 'M' run(14)"); ok(L.eval("SET") == "M:Gimmick_Open_PauseEnd" and L.eval("P.n.rethrown") == 3 and L.eval("P.checks.d") is None, "nor that: the animation is rested open")
L = game(); L.execute("LOGIC, MOTION = 'StateCheck_Open', 'Gimmick_Open' open() run(6)"); ok(L.eval("P.n.rethrown") == 0 and L.eval("P.n.checks_ok") == 1, "a door that swung is left alone")
L = game(); L.execute("LOGIC = 'StateCheck_Open' open() WORKS = 'S' run(6)"); ok(L.eval("P.n.rethrown") == 1, "the level's machine says open, the animation is shut: the animation counts")
L = game(); L.execute("MF = nil open() run(3)"); ok(L.eval("P.n.rethrown") == 1, "no animation machine: the level's machine is asked")
L = game(); L.execute("FLAG = false open() run(6)"); ok(L.eval("P.n.rethrown") == 0 and L.eval("P.checks.d") is None, "shut again by somebody meanwhile: not forced open")
L = game(); L.execute("LOGIC, MOTION, FLAG = 'StateCheck_Close', 'Gimmick_Close', false P.checks.d = { want = false, t = NOW, tries = 0 } run(4)"); ok(L.eval("P.n.rethrown") == 0, "a drawer that was shut is left alone")
print("FAILED" if bad else "all fine"); sys.exit(bad)
