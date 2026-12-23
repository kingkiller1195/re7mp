# Checks of build 13.54 (the dinner chair, the ship's safe, PC and laptop) against a small stand-in of the game: py -3.12 tools/lua_1354_chair.py (needs lupa). The functions are cut out of the real script.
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
# 3. the ship's PC: a small stand-in of the scene's own machine (Decide -> ..._Click -> the next picture) and of the picture, which follows this game's own flag
def pc():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''SENT = {} NOW = 100 os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t:match("pc|(%w+)|") end function say() end as_text = function(v) return v end
    NEXT = { sit = "img0", img0 = "wait0", wait0 = "input0", img0_Click = "img1", img1 = "wait1", wait1 = "input1", img1_Click = "img2", img2 = "wait2", wait2 = "input2", img2_Click = "img3", img3 = "wait3", wait3 = "input3", igm3_Click = "c04e70_00_pl2000_030" }
    CLICKS = { input0 = "img0_Click", input1 = "img1_Click", input2 = "img2_Click", input3 = "igm3_Click" } PIC = { [0] = "Pic00", "Pic01", "Pic02", "Pic03", "Movie04" } FLAGS, SETS, FREEZE = 0, 0, false
    F = { st = nil } function F:call(m) return m:find("getCurrentState") and PRE .. self.st or nil end function F:add_ref() end function F:release() end
    function enter(n) F.st, F.at = n, NOW if n:find("_Click$") then FLAGS = FLAGS + 1 if FLAGS == 4 then VIDEO = NOW end end end
    P = { call = function() return (VIDEO and NOW - VIDEO > 5 and "EventEnd") or PIC[FLAGS] end }
    local set = { call = function(_, f, n) SETS = SETS + 1 if not FREEZE then assert(n:sub(1, #PRE) == PRE) enter(n:sub(#PRE + 1)) end end }
    sdk = { typeof = function(c) return c end, find_type_definition = function() return { get_method = function() return set end } end }
    function scene_object() return { call = function(_, _, n) return { call = function() return n == "c04e70_00_pl2000" and F or P end } end } end
    CFG = { jack = { s = {} }, marg = { jobs = {} }, gsync = { MSG = 40, state = function(f) return f:call("getCurrentState") end } } PRE = "root."
    function sit() enter("sit") SEAT = true end function decide() if CLICKS[F.st] then enter(CLICKS[F.st]) return true end end
    function tick(n) for _ = 1, n do NOW = NOW + 0.05 local s = CFG.jack.s if SEAT then s.path, s.t = "Animation/Ingame/c04/c04e70_00/motlist/x.motlist", NOW else s.path = nil end
        if F.st and NEXT[F.st] and NOW - F.at > 0.5 then enter(NEXT[F.st]) end CFG.pc.tick(NOW) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end end''')
    L.execute(cut("CFG.pc = { on", "\n-- (12.65, 6 Dec, the owner: \"I think the item box")); return L
def both(a, b, n=1):
    for _ in range(n):
        a.execute("tick(1)"); b.execute("tick(1)")
        for x, y in ((a, b), (b, a)):
            m = [x.eval(f"SENT[{i}]") for i in range(1, x.eval("#SENT") + 1)]; x.execute("SENT = {}")
            for t in m: y.eval("CFG.pc.heard")(t)
s = lambda L: (L.eval("F.st"), L.eval("FLAGS"))
one, two = pc(), pc(); one.execute("sit()"); two.execute("sit()"); both(one, two, 60); ok(s(one) == s(two) == ("input0", 0), "both sit there: nothing clicks by itself")
one.eval("decide")(); both(one, two, 60); ok(s(one) == s(two) == ("input1", 1) and two.eval("SETS") == 1, "one clicks: one step in both, picture and prompt together")
one.eval("decide")(); two.eval("decide")(); both(one, two, 60); ok(s(one) == s(two) == ("input2", 2) and one.eval("SETS") == 0 and two.eval("SETS") == 1, "both click at the same moment: one step, not two")
two.eval("decide")(); both(one, two, 60); one.eval("decide")(); both(one, two, 40); ok(s(one) == s(two) and s(one)[1] == 4 and "030" in s(one)[0], "the video starts in both")
one, two = pc(), pc(); one.execute("sit()"); both(one, two, 60); one.eval("decide")(); both(one, two, 60); one.eval("decide")(); both(one, two, 60)
ok(two.eval("SETS") == 0 and two.eval("CFG.pc.run") is None, "the other one is elsewhere: nothing happens there"); two.execute("sit()"); both(one, two, 200); ok(s(two) == s(one) == ("input2", 2), "sits down later: catches up step by step")
one.execute("SEAT = false"); both(one, two, 60); two.eval("decide")(); both(one, two, 60); ok(s(two) == ("input3", 3), "the other one is gone: clicks alone")
two.execute("CFG.pc.forget() sit() FLAGS = 0"); both(one, two, 100); ok(s(two) == ("input0", 0), "a new try after a load starts at its first picture"); two.execute("PRE, FREEZE, SETS = '', true, 0 CFG.pc.heard('c4')"); two.execute("tick(400)")
ok(s(two)[0] == "input0" and two.eval("SETS") == 3, "a step the machine does not take: three tries, the prompt stays"); two.execute("FREEZE = false"); ok(two.eval("decide")() is True, "and my own click works")
two = pc(); two.execute("sit() tick(60) FLAGS, VIDEO = 4, NOW tick(60)"); ok(s(two)[0] == "input0", "13.48's freeze, the video still runs"); two.execute("tick(300)"); ok("030" in s(two)[0], "video over and still waiting: let out")
# 4. Mia's laptop: the shared press is looked after
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''NOW = 100 os.clock = function() return NOW end function say() end sdk = { typeof = function() end } F = { st = "BeforeEvent_State" } function F:add_ref() end function F:release() FREED = true end
    CFG = { jack = { s = {} }, gsync = { state = function(f) return f.st end, has = function() return true end, put = function(f, n) f.st = n PUT = (PUT or 0) + 1 return true end,
        child = function() return { call = function(_, m) assert(m == "get_GameObject", "a via.Transform has no " .. m) return { call = function() return F end } end } end } } B = { call = function(s) return s end }''')
L.execute(cut("CFG.laptop = { on", "\n-- (13.54, 23 Dec, the owner: \"the computer on the ship"))
L.execute("CFG.laptop.pressed(B, NOW) F.st = 'EventState' NOW = 103 CFG.laptop.tick(NOW) NOW = 112 CFG.laptop.tick(NOW)"); ok(L.eval("PUT") is None and L.eval("FREED") and L.eval("CFG.laptop.lap") is None, "its script went on by itself: only written down")
L.execute("F.st = 'BeforeEvent_State' CFG.laptop.pressed(B, NOW) NOW = 115 CFG.laptop.tick(NOW)"); ok(L.eval("F.st") == "EventState" and L.eval("PUT") == 1, "it still waits: its next step (video and scene) is set, once")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
