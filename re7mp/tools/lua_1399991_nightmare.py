# 13.99991: Nightmare's scrap, holds and bodies. py -3.12 tools/lua_1399991_nightmare.py (needs lupa). The functions are cut out of the real script; the game is a stand-in.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''T = 100 os.clock = function() return T end tracer = { crumb = function() end } function say(t) said = t end
HK, KIND, sent = {}, {}, {} state = { role = "host" } CH = 31
function net_on(k, f) KIND[k] = f end function net_send(k, p) sent[#sent + 1] = p end function peer_present() return true end
MAN = { n = 200 } function MAN:get_field() return self.n end
function MAN:call(m, by) HK[m].pre({ 0, 0, by }) self.n = self.n + (m == "addJunkParts" and by or -by) if HK[m].post then HK[m].post() end end
sdk = { PreHookResult = { CALL_ORIGINAL = 0 }, get_managed_singleton = function() return MAN end, to_int64 = function(v) return v end, to_managed_object = function(v) return v end, typeof = function(v) return v end,
    find_type_definition = function() return { get_method = function(_, n) return n end } end, hook = function(m, pre, post) HK[m] = { pre = pre, post = post } end }
CFG = { story = { my_chapter = function() return CH end }, busy = {}, marg = { jobs = {} }, mold = { points = {}, items = function(t) return t end, molded = function(n) return tostring(n):match("^Em4") ~= nil end },
    molded = { copies = {}, repool = function() end, find_comp = function() return { call = function() end } end }, deadhide = { n = {} }, jack = {}, tp = { seated = function() return false end } }
function run() local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end
function crusher(q) return { q = q, get_field = function(s) return s.q end, set_field = function(s, _, v) s.q = v end,
    call = function(s, m) if m == "get_GameObject" or m == "get_Transform" then return s elseif m == "get_Position" then return { x = 1, y = 2, z = 3 } elseif m == "updateJunkParts" then HK.updateJunkParts.pre({ 0, s }) end end } end
function scene_object() return { call = function() return { C } end } end
enemy = { remote = {}, grabber = function() return { reach = {} } end, base = function(n) return tostring(n):match("^(Em%d+)") end, grab_part = function() return { get_field = function() return HELD end } end }
function enemy_is_dead(r) return r.dead ~= false end
function obj(a) return { get_address = function() return a end } end
ME, BODY = obj(1), obj(2) function player_object() return ME end
A = { rg = { n = {} } }''')
# scrap
L.execute(cut("CFG.scrap = { on = true, MSG = 79", "\n-- (13.99, 25 Dec, the owner: \"don't forget"))
L.execute("CFG.scrap.tick(T) sent = {} C = crusher(0) MAN:call('addJunkParts', 200) C:call('updateJunkParts') T = T + 0.2 CFG.scrap.tick(T)")
ok(L.eval("sent[1]") == "c|200|1.0|2.0|3.0", "a grinder emptied by its button is told, with its place")
L.execute("sent = {} MAN:call('addJunkParts', 350) T = T + 0.5 C:call('updateJunkParts') T = T + 0.2 CFG.scrap.tick(T)")
ok(L.eval("sent[1] == nil or sent[1]:sub(1, 1) == 't'"), "a wave's bonus is not taken for a grinder")
L.execute("sent = {} MAN:call('addJunkParts', 50) C.q = 100 C:call('updateJunkParts') T = T + 0.2 CFG.scrap.tick(T) one = #sent for _, m in ipairs(sent) do if m:sub(1, 1) == 'c' then bad = true end end")
ok(L.eval("bad") is None, "a grinder that only goes on producing is not told")
L.execute("sent = {} state.role = 'join' MAN.n = 200 C.q = 200 KIND[79]('c|200|1.0|2.0|3.0') run() T = T + 0.2 CFG.scrap.tick(T)")
ok(L.eval("MAN.n") == 400 and L.eval("C.q") == 0 and L.eval("#sent") == 0, "the other game gets it at once, its grinder is empty, nothing echoes")
L.execute("T = T + 20 for _ = 1, 6 do KIND[79]('t|300') T = T + 1 end run()"); ok(L.eval("MAN.n") == 300, "less than mine: put right when it stays so (13.179: 4 s, was 1)")
# whom a hold has
L.execute(cut("A.rg.WHOM_S = 0.3", "\nfunction A.rg.tell("))
L.execute("pk = {} function w() return A.rg.whom('Em4000_a', pk, {}, T) end")
L.execute("HELD = ME"); ok(L.eval("w()") == "me", "it has the host: the joiner is not told")
L.execute("HELD = BODY"); ok(L.eval("w()") is None, "it has the joiner's stand-in: told as before")
L.execute("HELD = nil"); ok(L.eval("w()") == "wait", "nobody named yet: a moment is waited"); L.execute("T = T + 0.4"); ok(L.eval("w()") is None, "and after 0.3 s it goes on as before")
# the move after a load
L.execute("CFG.loadcheck = { n = { tp_not_me = 0 } } state.role = 'join'"); L.execute(cut("CFG.loadcheck.TOGETHER_S, CFG.loadcheck.GAP_S", "\nfunction CFG.loadcheck.tp_tick("))
L.execute("CFG.loadcheck.want_teleport(T, 0, 0)"); ok(L.eval("CFG.loadcheck.tp") is None, "Nightmare: nobody is moved after a load")
L.execute("CH = 4 CFG.loadcheck.want_teleport(T, 0, 0)"); ok(L.eval("CFG.loadcheck.tp ~= nil"), "the main game: as before"); L.execute("CH = 31")
# dead bodies
L.execute(cut("CFG.deadhide.lain, CFG.deadhide.LAIN_S", "\nfunction CFG.deadhide.mark("))
L.execute('''G = { up = true, get_address = function() return 7 end, call = function(s, m, v) if m == "get_Valid" then return true elseif m == "get_UpdateSelf" then return s.up elseif m == "set_UpdateSelf" then s.up = v elseif m == "get_address" then return 7 end end }
PT = { inst = G, get_field = function(s) return s.inst end, set_field = function(s, _, v) s.inst = v end } CFG.mold.points = { { s = PT } }
IT = { rec = { name = "Em4000_aaaaaaaaaaaa" }, go = G, c = {} } CFG.deadhide.free_molded(IT) run()''')
ok(L.eval("G.up") is True and L.eval("CFG.deadhide.lain[7] ~= nil"), "a dead one its spawn point still names is left, and remembered")
L.execute("enemy.remote = { Em4000_bbbbbbbbbbbb = { alive = true }, Em4000_aaaaaaaaaaaa = { alive = true } } T = T + 4 r1 = CFG.deadhide.rescue('bbbbbbbbbbbb', T)")
ok(L.eval("r1") is False, "the host has that one out again: kept for it")
L.execute("enemy.remote.Em4000_aaaaaaaaaaaa = nil r2 = CFG.deadhide.rescue('bbbbbbbbbbbb', T) run()")
ok(L.eval("r2") is True and L.eval("G.up") is False and L.eval("PT.inst") is None, "another Molded needs a body: it is given up, asleep and unnamed")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
