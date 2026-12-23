# Checks of build 13.54, the ringing and the flashback filter, against a small stand-in of the game: py -3.12 tools/lua_1354_flash.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. the ringing after Ethan is found
def ring():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW, DID, SCRIPT, WHY = 0, {}, "new state 9629A6CD", nil os.clock = function() return NOW end sdk = { typeof = function(t) return t end, find_type_definition = function() return { get_method = function(_, m) return { call = function(_, _, g, id)
        if m:find("setState") then DID[#DID + 1] = "state" .. string.format("%x", id) end return 0 end } end } end }
    function scene_object() return { call = function(_, _, nm) return { call = function(_, _, t) return { call = function(_, m, v) if m:find("getCurrentState") then return SCRIPT end DID[#DID + 1] = string.format("%x", v) end } end } end } end
    G = { jobs = {}, note = function() end } ship, mia = { name = "c04_1_MainFlow", num = 900 }, { name = "c04_2_MainFlow", num = 0 }
    CFG = { flow = { flows = { ship, mia } }, guard = { why = function() return WHY end } }
    function run(s) for _ = 1, s * 2 do NOW = NOW + 0.5 G.snd.tick(NOW) local q = G.jobs G.jobs = {} for _, f in ipairs(q) do f() end end local d = table.concat(DID, " ") DID = {} return d end''')
    L.execute(cut("G.snd = { log = {}", "\nfunction G.run_jobs()")); return L
SHIP, BOTH = "eeca66f4 state37798a64", "eeca66f4 70d5c46 state37798a64"
L = ring(); run = L.eval("run")
ok(run(60) == "", "step 900, the ringing belongs there: left alone"); L.execute("ship.num = 950"); ok(run(120) == SHIP, "pulled to 950 with the script still waiting: stopped once, not again")
L.execute("SCRIPT = 'StateEnd'"); ok(run(10) == "", "its script over: nothing"); L.execute("SCRIPT = 'new state 9629A6CD'"); ok(run(60) == SHIP, "walked in late, past 900: stopped, once")
L = ring(); run = L.eval("run"); L.execute("ship.num = 950"); ok(run(60) == SHIP, "a load straight at 950 with the script waiting: stopped once")
L = ring(); run = L.eval("run"); L.execute("SCRIPT = 'StateEnd'"); run(2); L.execute("mia.num, WHY = 150, 'cutscene'"); ok(run(30) == "", "Mia's scene plays: its own ringing is not cut")
L.execute("WHY = nil"); ok(run(30) == BOTH, "after it both stops, once"); L.execute("mia.num, WHY = 200, 'cutscene'"); run(5); L.execute("mia.num, WHY = 300, nil"); ok(run(30) == "", "held up until step 300: dropped, her later sounds are left")
# 2. the filter of Eveline's visions: two games
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW, SENT, DID, HOOK, HERE = 0, {}, {}, {}, true os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t end function say() end function peer_present() return HERE end
    sdk = { typeof = function(t) return t end, to_managed_object = function(o) return o end } PARTS, SHORT = {}, { ["vfx_clp_bh7_chapter4-1_00"] = "flash", ["vfx_clp_bh7_chapter4-1_01"] = "loop1", ["vfx_clp_bh7_chapter4-3_01"] = "loop2",
        ["vfx_clp_bh7_chapter4-1_02"] = "normal", snd_ch4_lvd_se_Flash_back_Start = "snd+", snd_ch4_lvd_se_Flash_back_End = "snd-" }
    for name, short in pairs(SHORT) do local c = { st = 0 } PARTS[name] = c
        function c:get_field() return { call = function() return c.st end } end
        function c:call(m) if m == "get_GameObject" then return { call = function() return name end } end
            if m == "requestKick" then HOOK["app.TimeLineKicker"]({ 0, c }) c.st = 1 DID[#DID + 1] = short elseif m == "requestStop" then if c.st == 1 then DID[#DID + 1] = "stop " .. short end c.st = 2 else DID[#DID + 1] = short end end end
    function scene_object() return { call = function(_, _, nm) local c = PARTS[nm] return c and not GONE and { call = function() return c end } or nil end } end
    flow = { name = "c04_1_MainFlow", num = 100 } CFG = { marg = { on = true, jobs = {} }, jackdo = { hook = function(t, m, f) HOOK[t] = f end }, flow = { flows = { flow } }, busy = { busy = false } }
    function level(script, ...) HOOK["app.fsm.ReqTimelineKicker"]({ 0, {}, { call = function() return { call = function() return script end } end } }) for _, n in ipairs({ ... }) do PARTS["vfx_clp_bh7_chapter" .. n]:call("requestKick") end end
    function tick(n) for _ = 1, n * 10 do NOW = NOW + 0.1 CFG.flash.update(NOW) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end end
    function did() local d = table.concat(DID, " ") DID = {} return d end''')
    L.execute(cut("CFG.flash = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (13.50, 23 Dec, the owner: \"Ethan should")); L.execute("tick(1)"); return L
def both(a, b, s):
    for _ in range(s):
        for x, y in ((a, b), (b, a)):
            x.execute("tick(1)")
            for i in range(1, x.eval("#SENT") + 1): y.eval("CFG.flash.receive")(x.eval(f"SENT[{i}]"))
            x.execute("SENT = {}")
N = lambda g, k: g.eval("CFG.flash.n." + k)
FB2, FB3 = "100_FlashBack01_StartEffect", "200_FlashBack02_StartEffect"
ON, OFF = "flash loop1 snd+", "stop loop1 normal snd-"
a, b = game(), game(); a.execute(f"level('{FB2}', '4-1_00', '4-1_01')"); a.eval("did")(); both(a, b, 4); ok(b.eval("did")() == ON, "one walks into the vision: the other gets the filter and its sound, once")
both(a, b, 60); ok(b.eval("did")() == "" and a.eval("did")() == "", "it lasts, nothing is done again"); a.execute(f"level('{FB2}', '4-1_02')"); a.eval("did")(); both(a, b, 3); ok(b.eval("did")() == OFF and N(b, "errors") + N(a, "errors") == 0, "over for one: over for both")
b.execute(f"level('{FB2}', '4-1_00', '4-1_01')"); both(a, b, 5); ok(a.eval("did")() == "" and N(a, "had_already") == 1, "the second one walks in later: not shown again to the first")
a, b = game(), game()
for g in (a, b): g.execute(f"level('{FB2}', '4-1_00', '4-1_01')"); g.eval("did")()
both(a, b, 10); ok(a.eval("did")() == b.eval("did")() == "", "both walk in together: once each"); a.execute("PARTS['vfx_clp_bh7_chapter4-1_01'].st = 2"); both(a, b, 5); ok(a.eval("CFG.flash.own") is None and b.eval("CFG.flash.own") is not None and b.eval("did")() == "", "one ends (loop stopped by the script): the other's own goes on to its own end")
a, b = game(), game(); a.execute(f"level('{FB3}', '4-1_00', '4-1_01')"); both(a, b, 4); b.eval("did")(); b.execute(f"level('{FB3}', '4-1_00', '4-1_01')"); b.eval("did")(); a.execute(f"level('{FB3}', '4-1_02')"); both(a, b, 5); ok(b.eval("did")() == "", "walked in while it was shown: it is mine now, their end leaves it")
def shown():
    a, b = game(), game(); a.execute("level('20_FB_StartEffect_2ndBattleB_1', '4-1_00', '4-3_01')"); both(a, b, 4); assert b.eval("did")() == "flash loop2 snd+"; return a, b
a, b = shown(); b.execute("tick(12)"); ok(b.eval("did")() == "stop loop2 normal snd-", "nothing heard any more (left, crashed): it goes")
a, b = shown(); a.execute("CFG.busy.busy = true"); both(a, b, 3); ok(b.eval("did")() == "stop loop2 normal snd-", "they load or retry: it goes")
a, b = shown(); b.execute("CFG.busy.busy = true tick(5) CFG.busy.busy = false"); a.execute("CFG.busy.busy = true"); both(a, b, 6); ok(b.eval("did")() == "stop loop2 normal snd-", "my own load while it was shown: put back once after it")
a, b = game(), game(); b.execute("GONE = true"); a.execute(f"level('{FB2}', '4-1_00', '4-1_01')"); both(a, b, 12); ok(b.eval("did")() == "" and N(b, "not_here") >= 1, "that level is not loaded here: nothing"); b.execute("GONE = false"); both(a, b, 7); ok(b.eval("did")() == ON, "loaded later while it still runs: shown then")
a, b = game(), game()
for g in (a, b): g.execute("flow.num = 900 level('900_EngineRoomEvelineActiveMessage', '4-1_00')"); g.eval("did")()
both(a, b, 3); a.execute("level('900_EngineRoomEvelineActiveMessage', '4-1_02') flow.num = 950"); a.eval("did")(); b.execute("flow.num = 950"); both(a, b, 20); ok(b.eval("did")() == "normal snd-" and a.eval("did")() == "", "the engine room, pulled to 950 before its own end: put back, once")
a, b = game(), game(); a.execute("flow.name, flow.num = 'c04_3_Main', 20 level('20_FB_StartEffect_2ndBattleB_1', '4-1_00', '4-3_01') tick(1) flow.num = 30"); a.eval("did")(); a.execute("tick(60)"); ok(N(a, "own_left_on") == 1 and "normal" in a.eval("did")(), "the mine's second vision, pulled to 30 before its own end: put back, once")
a, b = game(), game(); a.execute("flow.name, flow.num = 'c04_3_Main', 30 level('30_FB_StartEffect_3ndBattle', '4-1_00', '4-3_01') tick(1) flow.num = 40 did() tick(60)"); ok(a.eval("did")() == "", "the mine's third vision goes on over the next steps")
a.execute("CFG.flash.receive('c|1|3') CFG.flash.receive('w|0') CFG.flash.receive('f|9')"); ok(a.eval("next(CFG.flash.theirs)") is None and N(a, "errors") == 0, "the other messages of this kind are left alone")
L = game(); L.execute("e = { id = 'x', n = 1, key = '?', code = '1', on = true, first = NOW, at = NOW } CFG.flash.theirs.x = e for _ = 1, 9000 do NOW = NOW + 0.1 e.at = NOW CFG.flash.update(NOW) end")
ok(N(L, "too_long") == 1 and L.eval("CFG.flash.shown") is None and N(L, "errors") == 0, "13.56: a vision without a known name, told as on for 15 minutes: shown once, ended after ten, not begun again")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
