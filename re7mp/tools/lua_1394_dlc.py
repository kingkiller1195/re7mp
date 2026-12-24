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
L.execute('CFG.mp = { lobby4 = function() return false end, sign = function() return "" end, peers = {} }') # (13.95)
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
L.execute("L = { SYNC_PARTS = { 0, 1, 2, 3, 4 }, recs = { a = 1 }, pending = { a = 1 } }" + cut("function L.fresh_body(", "-- One body, every SCAN_EVERY"))
ok(E("L.not_grown(31) and L.not_grown(30) and not L.not_grown(7) and not L.not_grown(0)"), "a Molded that is only growing (all parts 'lost') is not told; one that really lost three is")
ok(E("(function() L.fresh_body('a') return L.recs.a == nil and L.pending.a == nil end)()"), "a new one out of the same wall starts whole")
L.execute("CFG.traps = nil sdk = { hook = function() end } scene_object = function() return SC end CFG.mold = { items = function(x) return x end } CFG.marg = { jobs = {} } tracer = { crumb = function() end }")
L.execute(cut("CFG.traps = { on = true", '\n-- (13.94, 24 Dec) BEDROOM: MARGUERITE'))
L.execute("""T = CFG.traps T.hooked = true CH = 31
function U(k, x, z) local u = { k = k, has = false, built = 0 } function u:call(m) if m == "get_TrapID" then return self.k elseif m == "get_hasTrapInstance" then return self.has elseif m == "requestCraft" then FORCED = T.force self.has, self.built = true, self.built + 1 return true
  elseif m == "getInteract" then return { call = function() return { call = function(_, w, v) BTN = v end } end } end return { call = function() return { call = function() return { x = x, y = 0, z = z } end } end } end function u:release() end return u end
a, b, c = U(4, 1, 1), U(2, 1, 1), U(4, 9, 9) sdk.typeof = function(t) return t end SC = { call = function() return { a, b, c } end } CFG.busy.busy = false HERE = true
function run() for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end""")
ok(E('(function() T.out = { a } T.tick(1000) return SENT[#SENT] == "t|4|1.00|0.00|1.00" end)()'), "Nightmare: a trap I built is told with its kind and place")
ok(E('(function() HEAR("t|4|9.00|0.00|9.00") T.tick(1001) run() return c.built == 1 and FORCED == true and T.force == false and BTN == false and b.built == 0 end)()'), "theirs is built at the same place here, without a look at my scrap, and its button goes")
ok(E('(function() HEAR("t|4|9.00|0.00|9.00") T.tick(1002) run() return c.built == 1 end)()'), "one that stands already is not built twice")
ok(E("T.hit_by('sm9999_Turret') and not T.hit_by('wp1000_Handgun') and not T.hit_by('Pl3100')"), "a trap's hits are the host's own trap's; a gun's are mine")
L.execute("CFG.gsync = { state = function(f) return f.st end } SENT = {} OBJ = {} SC = { call = function(_, _, n) return OBJ[n] end } HERE = true")
L.execute(cut("CFG.waves = { MSG = 78", "\n-- (12.161, 17 Dec"))
L.execute("""W = CFG.waves function O(n, on, st) local o = { on = on, f = { st = st } } function o:call(m, v) if m == "get_UpdateSelf" then return self.on elseif m == "set_UpdateSelf" then self.on = v elseif m:find("^getComp") then return self.f end end OBJ[n] = o return o end
c2, f2 = O("250_EnemyCheck_Activate", false), O("250_Fsm_FadeInOut", true) W.tick(2000)""")
ok(E('(function() c2.on = true W.tick(2001) return SENT[#SENT] == "w|250" end)()'), "Nightmare: the last Molded of my wave are dead: the wave's end is told")
ok(E('(function() state.role = "join" c2.on = false W.tick(2001.5) c2.on = true SENT = {} W.tick(2001.7) return c2.on == false and #SENT == 0 end)()'), "the joiner's own count of dead Molded ends no wave")
ok(E('(function() c2.on = false W.tick(2002) SENT = {} NOW = 2003 HEAR("w|250") W.tick(2003) W.tick(2004) return c2.on == true and #SENT == 0 end)()'), "theirs are dead: my wave ends too, and it is not told back")
ok(E('(function() f2.f.st = "Timer" W.tick(2010) local a = W.holding(2011) f2.f.st = "ChangeForceResurrection" W.tick(2030) return a and not W.holding(2031) end)()'), "while the clock is on the screen their story waits, then it goes on")
ok(E('(function() f2.f.st = "WaveAnnounce" W.tick(2040) return W.holding(2041) and not W.holding(2101) end)()'), "a script that hangs holds a minute at the most")
L.execute(cut("CFG.scrap = { on = true", "\n-- (13.94, 24 Dec, the owner: \"the timer and tone"))
L.execute("""S = CFG.scrap S.hooked = true MAN = { n = 1000 } function MAN:get_field() return self.n end function MAN:call(m, v) if m == "addJunkParts" then self.n = self.n + v else self.n = self.n - v end end sdk.get_managed_singleton = function() return MAN end
CFG.busy.busy = false CH = 31 HERE = true SENT = {}""")
ok(E('(function() state.role = "join" NOW = 3000 HEAR("d|-100") run() return MAN.n == 900 end)()'), "scrap: they paid 100, my count goes down too")
ok(E('(function() MAN.n = 50 HEAR("d|-100") run() return MAN.n == 0 end)()'), "never below nothing")
ok(E('(function() NOW = 3010 HEAR("t|700") run() local a = MAN.n NOW = 3015 HEAR("t|700") run() return a == 0 and MAN.n == 700 end)()'), "a count that differs from the host's for a while takes the host's")
ok(E('(function() state.role = "host" S.out = { "d|-100" } SENT = {} S.tick(3100) return SENT[1] == "d|-100" and SENT[2] == "t|700" end)()'), "what I pay is told, and the host's count")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
