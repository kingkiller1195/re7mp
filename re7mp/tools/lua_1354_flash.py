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
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
