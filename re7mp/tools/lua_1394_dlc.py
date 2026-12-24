# Checks of 13.94 (both games loaded before either goes on; the DLC's odd step names): py -3.12 tools/lua_1394_dlc.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''NOW = 0 os.clock = function() return NOW end state = { remote_name = "Bo" } HERE = true peer_present = function() return HERE end say = function() end set_message = function(t) SHOWN = t end
SENT = {} net_send = function(_, t) SENT[#SENT + 1] = t end net_on = function(_, f) HEAR = f end CH = 32 CFG = { DEFAULT_NAME = "they", busy = { busy = false }, story = { my_chapter = function() return CH end }, menu = {} }''')
L.execute(cut("CFG.together = { on = true", "\nfunction CFG.busy.report()"))
L.execute('''T = CFG.together
function at(t, busy) NOW = t CFG.busy.busy = busy T.tick(t) return T.why(t) ~= nil end
function fresh() T.wait_at, T.wait_both, T.both_at, T.their_busy, T.their_at, T.their_ch, T.was, T.busy_ch = nil HERE = true CFG.menu.open = false CH = 32 end''')
E = L.eval
ok(E('(function() fresh() at(10, true) HEAR("1|32") at(20, true) HEAR("1|32") return at(21, false) and at(24, false) end)()'), "we load together, I am in first: I wait")
ok(E('(function() HEAR("0|32") return not at(25, false) and T.wait_at == nil end)()'), "they are in: I go on")
ok(E('(function() fresh() T.both_at = 100 CH = 28 HEAR("1|28") at(99, true) CH = 32 at(103, true) HEAR("1|28") at(108, true) return at(109, false) end)()'), "a DLC start: they are still in the menu while I am loaded: I wait")
ok(E('(function() HEAR("1|32") local a = at(112, false) HEAR("0|32") return a and not at(118, false) end)()'), "until their episode is loaded too")
ok(not E('(function() fresh() HEAR("0|32") T.both_at = 150 at(150, true) at(160, true) HEAR("0|32") return at(161, false) end)()'), "they were loaded before the common start: no wait")
ok(not E('(function() fresh() at(200, true) HEAR("0|32") at(210, true) return at(211, false) end)()'), "only I loaded (a retry of mine): no wait")
ok(not E('(function() fresh() at(300, true) HEAR("1|5") at(310, true) return at(311, false) end)()'), "they load another chapter: no wait")
ok(not E('(function() fresh() T.both_at = 400 at(400, true) at(410, true) return at(411, false) end)()'), "they say nothing (an older version): no wait")
ok(E('(function() fresh() at(500, true) HEAR("1|32") at(510, true) HEAR("1|32") local a = at(511, false) HERE = false return a and not at(512, false) end)()'), "they left: I go on")
ok(E('(function() fresh() at(600, true) HEAR("1|32") at(610, true) for t = 611, 670 do HEAR("1|32") if not at(t, false) then return false end end HEAR("1|32") return not at(672, false) end)()'), "a load of theirs that never ends: a minute at the most")
ok(not E('(function() fresh() CH = 28 at(700, true) HEAR("1|28") at(710, true) return at(711, false) end)()'), "not in the DLC menu itself")
L.execute("GS = {}" + cut("GS.ODD = ", "\nfunction GS.has("))
L.execute('''function M(...) local t = {} for _, n in ipairs({ ... }) do t[n] = true end return { call = function(_, m, n) return t[n] == true end } end''')
ok(E('GS.full(M("Player ActiveON"), "PlayerActiveON") == "Player ActiveON" and GS.full(M("PlayerActiveON", "Player ActiveON"), "PlayerActiveON") == "PlayerActiveON"'), "a step with a space in its name is found; the plain one is preferred")
ok(E('GS.full(M("x"), "Nothing") == "Nothing" and GS.full(M("new state 3C6CF065"), "newstate3c6cf065") == "new state 3C6CF065"'), "other names as before")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
