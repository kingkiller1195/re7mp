# Checks of build 13.54 (the dinner chair, the ship's safe) against a small stand-in of the game: py -3.12 tools/lua_1354_chair.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. the dinner chair: two games, each with its own scene
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''SENT = {} NOW = 100 os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t:match("chair|(%a+)|") end function say() end
    CFG = { gsync = { MSG = 40, state = function(f) return f.st end } }
    SETS = 0 local set = { call = function(_, f, n) f.st = n SETS = SETS + 1 end }
    sdk = { to_managed_object = function(o) return o end, hook = function(m, f) HOOK = f end, find_type_definition = function(t) return { get_method = function() return set end } end }
    function sit(id) SCENE = { P = { st = "Loop" }, S = { st = "Loop" } } function SCENE:get_address() return id end
        function SCENE:get_type_definition() return { get_field = function() return { get_data = function() return "MoveToEscape" end } end } end
        function SCENE:get_field(f) return f == "PlayerJackFsm" and self.P or self.S end end
    function tick(n) for _ = 1, n do NOW = NOW + 0.05 if SCENE then HOOK({ 0, SCENE }) end end end''')
    L.execute(cut("CFG.chair = { on", "\n-- (12.65, 6 Dec, the owner: \"I think the item box")); return L
def carry(a, b):
    m = [a.eval(f"SENT[{i}]") for i in range(1, a.eval("#SENT") + 1)]; a.execute("SENT = {}")
    for x in m: b.eval("CFG.chair.heard")(x)
    return m
one, two = game(), game()
st = lambda L: (L.eval("SCENE.P.st"), L.eval("SCENE.S.st"))
for L in (one, two): L.execute("sit(1) tick(40)")
ok(carry(one, two) == ["in"] and carry(two, one) == ["in"] and one.eval("#SENT") == 0, "both sit down: told once, no answer")
ok(st(one)[0] == "Loop" and st(two)[0] == "Loop", "nobody gets up by itself")
one.execute("SCENE.P.st, SCENE.S.st = 'MoveToEscape', 'MoveToEscape' tick(3)"); ok(carry(one, two) == ["out"], "one gets up: told once"); two.execute("tick(2)")
ok(st(two) == ("MoveToEscape", "MoveToEscape") and two.eval("SETS") == 2, "the other gets up too, player and chair, once"); two.execute("tick(100)"); ok(two.eval("SETS") == 2, "and only once")
one.execute("SCENE.P.st = 'Escape' tick(10)"); carry(two, one); one.execute("tick(10)"); ok(one.eval("SETS") == 0 and one.eval("#SENT") == 0, "no echo")
# the other one still in the dinner
one, two = game(), game(); one.execute("sit(1) tick(40) SCENE.P.st = 'MoveToEscape' tick(2)"); carry(one, two); two.execute("tick(400)"); ok(two.eval("SETS") == 0, "the other's dinner still plays: nothing is set")
two.execute("sit(1) tick(5)"); ok(st(two)[0] == "Loop", "it sits down first"); two.execute("tick(20)"); ok(st(two)[0] == "MoveToEscape", "then gets up")
# after a load
one, two = game(), game(); one.execute("sit(1) tick(40) SCENE.P.st = 'MoveToEscape' tick(2)"); carry(one, two); two.execute("CFG.chair.forget() sit(2) tick(1)")
ok(carry(two, one) == ["in"] and carry(one, two) == ["out"], "a late one asks and is answered"); one.execute("CFG.chair.forget()"); two.execute("CFG.chair.forget() sit(3) tick(5)"); carry(two, one)
ok(one.eval("#SENT") == 0, "after a load of the first one: no old answer"); two.execute("tick(200)"); ok(st(two)[0] == "Loop", "and the chair waits for the button")
# the meal script
H = two.eval("function(s, r, cur) return CFG.chair.hold(s, r, cur, NOW) end"); T = two.table_from
end = lambda ago: two.execute(f"S = {{ from = 'State01', to = 'StateEnd', at = NOW - {ago}, d = 127 }}") or two.eval("S")
ok(H(end(0), T({"since": 0}), "State01") is True, "their end is not set on mine while I sit"); two.execute("tick(2)"); ok(st(two)[0] == "MoveToEscape", "an older build's end gets me up as well")
ok(H(end(26), T({"since": 0}), "State01") is False, "not held for ever"); two.execute("CFG.chair.forget() SCENE = nil tick(200)")
ok(H(end(1), T({"since": 0}), "State01") is True and H(end(9), T({"since": 0}), "State01") is False, "no chair scene here at all: 8 s, then as before")
two.execute("S = { from = 'State00', to = 'State01', at = NOW, d = 1005 }")
ok(H(two.eval("S"), T({"since": two.eval("NOW") - 60}), "State00") is True and H(two.eval("S"), T({"since": two.eval("NOW") - 100.2}), "State00") is False, "their dinner ended: mine is not cut short, and not held when even")
two.execute("SCENE = nil HOOK({ 0, setmetatable({}, { __index = function() error('gone') end }) })"); ok(two.eval("CFG.chair.n.errors") == 1, "an error is caught and counted")
# 2. the ship's safe: the solve of the three paintings, and its door
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''NOW = 100 os.clock = function() return NOW end state, tracer, sdk = {}, { crumb = function() end }, { typeof = function() end } GS = { n = {}, FOLLOW_S = 4, SCENE_WAIT_S = 60, note = function() end }
    CFG = { gsync = GS, puzzle = { art_busy = function() return BUSY end } }
    function GS.state(f) return f.st and (f.st:gsub("[^%w_]", "")) end function GS.put(f, n) f.st = n PUT = (PUT or 0) + 1 return true end''')
L.execute(cut("GS.RUN_ON = {", "-- (13.11) my own lock screen") + cut("function GS.ran_out(", "-- the player's parts under the TV chair") + cut("function GS.run_on(name)", "-- (12.154, the owner: \"marguerite first"))
L.execute('''F = { st = "new state 98306933" } R = { fsm = F, name = "sm2272_PicturePuzzle01A_Puzzle" } U = GS.run_on(R.name) LIST = { { from = "newstate98306933", to = "newstateB8D4E41A", at = NOW } }
    function serve() return GS.serve_run("x", R, LIST, NOW, U) end
    local go = { call = function(_, m) return m == "get_Name" and "sm2272_PicturePuzzle01A_Puzzle" or F end, get_address = function() return 7 end }
    local pt = { call = function() return go end } local box = { call = function(_, m) return m == "get_Name" and "sm2270_FuseBox04A_Open" end }
    local bt = { call = function(_, m) return m == "get_Parent" and pt or box end } local dt = { call = function() return bt end } local dg = { call = function() return dt end } DOOR = { call = function() return dg end }''')
ok(L.eval("GS.told_step(U, 'newstate98306933', 'newstateB8D4E41A')") and L.eval("GS.told_step(U, 'newstate98306933', 'newstateD8777B8D')"), "the solve is told, also when its first step was too short to be seen")
ok(L.eval("GS.safe_shut(DOOR)") is True, "the door waits while the paintings are not solved here")
L.execute("NOW = 102 serve()"); ok(L.eval("PUT") is None, "mine gets 6 s to solve it by the shared turns"); L.execute("NOW, BUSY = 107, true serve()"); ok(L.eval("PUT") is None, "not while a painting turns or is held")
L.execute("BUSY = false serve()"); ok(L.eval("F.st") == "new state B8D4E41A" and L.eval("#LIST") == 0, "then the game's own first step is set, once")
L.execute("F.st = 'new state 4C72E8D6'"); ok(L.eval("GS.safe_shut(DOOR)") is True, "solved: a moment for it to swing open"); L.execute("NOW = 109"); ok(L.eval("GS.safe_shut(DOOR)") is False, "then the door opens too")
L.execute("R.ran_on, PUT = nil, nil LIST = { { from = 'newstate98306933', to = 'newstateB8D4E41A', at = NOW - 20 } } serve()"); ok(L.eval("PUT") is None and L.eval("#LIST") == 0, "solved here already: left alone")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
