# Checks of build 13.54 (the fire of Lucas's cake, the tripwire bombs) against a small stand-in of the game: py -3.12 tools/lua_1354_cake.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. the cake: the flag and the story step of the faster game wait for my own fire
def cake():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW = 100 os.clock = function() return NOW end function say() end FLAGS = {}
    CFG = { gsync = { state = function(f) return f.st end }, jackdo = { flag = function(n) return FLAGS[n] end } }
    function machine(name, st) return { addr = name, name = name, part = CFG.cakefire.PART[name], fsm = { st = st, refs = 0, add_ref = function(s) s.refs = s.refs + 1 end, release = function(s) s.refs = s.refs - 1 end } } end''')
    L.execute(cut("CFG.cakefire = { on = true", "\n-- (12.65, 6 Dec, the owner"))
    L.execute('''K = CFG.cakefire CAKE, BLOW, FLOOR = machine("sm1779_Cake01A_Explosion", "newstateA1920754"), machine("500_PlBlowOff_BbmOff", "State00"), machine("500_Yuka_Exp_Proc", "Execute_TimeLine")
    FLOOR.fsm.st = "State00" K.found({ CAKE, BLOW, FLOOR }, NOW) F = "FF040_Main_BurstCakeEvent" function run(n) for _ = 1, n do NOW = NOW + 0.1 K.tick(NOW) end end''')
    return L
L = cake(); hold = lambda f="F": L.eval(f"K.hold({f}, NOW)"); part = lambda p, n: L.eval(f"K.hold_part('{p}', {n}, NOW)")
ok(not part("ff040_Main", 500), "step 500, which starts the fire's scripts, is never held"); ok(part("ff040_Main", 600) and hold(), "the cake ticks: the flag and step 600 wait")
ok(not hold("'FF040_Main_CandleSetCake'") and not part("c03_5_MainFlow", 1300), "nothing else waits")
L.execute("run(5) CAKE.fsm.st = 'newstateAC5B989D' run(1) CAKE.fsm.st = 'BombEnd' BLOW.fsm.st = 'newstate52CE02B8' run(50)"); ok(hold() and part("ff040_Main", 600), "my player gets up, 6 s: still waiting")
L.execute("FLOOR.fsm.st = 'Execute_TimeLine' BLOW.fsm.st = 'newstate889B6E4E' run(2)"); ok(hold(), "the floor has just begun to burn"); L.execute("BLOW.fsm.st = 'StateEnd' run(1)")
ok(not hold() and not part("ff040_Main", 600), "my script is through: both let go"); ok(L.eval("K.n.bursts") == 1 and L.eval("K.n.floor_burned") == 1 and L.eval("K.n.no_fire") == 0, "counted: one burst, the floor burned")
L = cake(); L.execute("CAKE.fsm.st = 'BombEnd' BLOW.fsm.st = 'newstate52CE02B8'"); hold(); L.execute("for _ = 1, 170 do NOW = NOW + 0.1 K.hold(F, NOW) end"); ok(not hold(), "a script that hangs holds it 16 s and no longer")
L = cake(); L.execute("CAKE.fsm.st = 'InteractTest'"); ok(not hold(), "my cake does not burst (another room, joined later): taken at once"); L.execute("K.found({}, NOW)"); ok(L.eval("CAKE.fsm.refs") == 0 and not hold(), "room gone: the references are given back")
L.execute("FLAGS[F] = true K.found({ CAKE, BLOW }, NOW) BLOW.fsm.st = 'state'"); ok(not part("ff040_Main", 700), "once the flag is on here, no story step is held")

# 2. a wire bomb: told when it is hit, blown up when it is read, once
def bombs():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''SENT = {} NOW = 100 os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t end function say() end function peer_present() return true end tracer = { crumb = function() end }
    state = { local_pos = { x = 0, y = 0, z = 0 } } sdk = { typeof = function() end, to_int64 = function(v) return v end } function hook_method(t, m, f) HOOK = f return true end TRAPS, SCANS = {}, 0
    function trap(id, x) local go, t = {}, { fsm = { st = "Wait", booms = 0 } } function t.fsm:call(m, s) self.st = s self.booms = self.booms + 1 end
        function go:get_address() return id end function go:call(m) if m == "get_Transform" then return { call = function() return { x = x, y = 1, z = 2 } end } elseif m == "get_Name" then return "bomb" end return t.fsm end
        function t:call() return go end function t:get_field() return { get_address = function() return id + 1000 end } end t.hit = function() HOOK({ 0, id + 1000 }) end TRAPS[#TRAPS + 1] = t return t end
    function scene_object() return { call = function() SCANS = SCANS + 1 return TRAPS end } end
    CFG = { mold = { items = function(a) return a end }, gsync = { state = function(f) return f.st end }, busy = { busy = false }, retry = {}, jackdo = { flag = function() end }, disk = { reads_cheap = function() return true end }, bridge = { msg = { next_at = 999 } } }
    function tick(n) for _ = 1, n do NOW = NOW + 0.02 CFG.bombs.update(NOW) end end''')
    L.execute(cut("CFG.bombs = { NEAR_READ_M", "\n-- (13.53, 23 Dec, the owner: \"placed bombs")); L.execute("A, B2 = trap(1, 5) , trap(2, 40) tick(8)"); return L
one, two = bombs(), bombs()
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1): b.eval("CFG.bombs.receive")(a.eval(f"SENT[{i}]"))
    a.execute("SENT = {}"); return n
one.execute("A.hit() A.hit() A.fsm.st = 'Explosion' tick(1)"); ok(one.eval("SENT[1]") == "b|5.0|1.0|2.0" and one.eval("#SENT") == 1, "a hit is told in the next frame, in the old form, once")
one.execute("A.fsm.st = 'Broken' tick(20)"); ok(one.eval("#SENT") == 1, "the look afterwards does not tell it again"); carry(one, two); ok(two.eval("A.fsm.booms") == 1, "blown up as the message is read, no round in between")
ok(two.eval("SENT[1]") == "k|5.0|1.0|2.0", "answered"); one.execute("NOW = NOW + 0.12"); carry(two, one); ok("round_trip" in one.eval("(function() local s = '' for k in pairs(CFG.bombs.report().times_ms) do s = s .. k end return s end)()"), "the round trip is in the report")
two.execute("tick(20)"); ok(two.eval("#SENT") == 0, "the bomb blown up for the other player is not told back"); two.eval("CFG.bombs.receive")("b|5.0|1.0|2.0"); ok(two.eval("A.fsm.booms") == 1, "told twice, blown up once")
one.execute("B2.fsm.st = 'Broken' tick(8)"); ok(one.eval("SENT[1]") == "b|40.0|1.0|2.0", "a hit the hook missed: the look tells it")
two.execute("CFG.busy.busy = true tick(5)"); carry(one, two); ok(two.eval("B2.fsm.booms") == 0, "heard during a load: waits"); two.execute("CFG.busy.busy = false tick(8)"); ok(two.eval("B2.fsm.booms") == 1, "and goes off after it")
two = bombs(); two.eval("CFG.bombs.receive")("b|77.0|1.0|2.0"); two.execute("CFG.retry.shared_at = NOW tick(1) trap(3, 77) tick(200)"); ok(two.eval("TRAPS[3].fsm.booms") == 0, "told before a Retry: the whole bomb after it stays whole")
two.execute("CFG.busy.busy = true CFG.retry.shared_at = NOW"); two.eval("CFG.bombs.receive")("b|5.0|1.0|2.0"); two.execute("CFG.busy.busy = false tick(20)"); ok(two.eval("A.fsm.booms") == 0, "also one still on its way when the Retry began")
two.execute("SCANS = 0 tick(500)"); ok(two.eval("SCANS") <= 6, "10 s: the scene is searched every 2 s, not every frame"); ok(two.eval("CFG.bridge.msg.next_at") < 200, "near a live trap the inbox is read sooner")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
