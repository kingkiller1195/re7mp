# 13.152: Eveline's last fight is no hang, spectators come back at a round's end in endless Nightmare, a living Molded with every part off. Run: py -3.12 tools/lua_13152_ash_rounds_bodies.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. the guard, whole update function
L = LuaRuntime(); L.execute('''NOW, ENDED, NAME = 0, 0, "x" os = { clock = function() return NOW end } CFG = { busy = {}, evbody = {} } tracer = { crumb = function() end }
 U = { on = true, at = -10, EVERY_S = 1, PART_S = 120, TV_S = 240, UNLOCK_AFTER_S = 2, FREE_S = 5, ORPHAN_S = 15, n = { checks = 0, part_ended = 0, errors = 0 }, event = function() end, at_the_tv = function() return false end }
 function peer_present() return true end sdk = { get_managed_singleton = function() end } function cc(o, m, ...) return o:call(m, ...) end
 GEA = { call = function(_, m) if m:find("^endComplete") then ENDED = ENDED + 1 return end return true end, get_field = function() return { call = function() return { call = function() return NAME end } end } end }
 function player_parts() return { p = 1, gea = GEA } end function go(s) for _ = 1, s do NOW = NOW + 1 U.update(NOW) end end''')
L.execute(cut("function U.last_fight(gea)", "function U.set_on(v)"))
L.execute("go(125)"); ok(L.eval("ENDED") == 1 and L.eval("U.last_error") is None, "any other scene part: ended after 120 s, as before")
L.execute("ENDED = 0 CFG.evbody.giant = {} go(600)"); ok(L.eval("ENDED") == 0, "the giant is here: never")
L.execute("CFG.evbody.giant = nil go(100)"); a = L.eval("ENDED"); L.execute("go(30)"); ok(a == 0 and L.eval("ENDED") == 1, "she is gone: it begins to count then")
L.execute("ENDED = 0 NAME = 'c04e65_00_pl0000' go(300)"); ok(L.eval("ENDED") == 0, "known by the scene's name too")

# 2. the round
def run():
    L = LuaRuntime(); L.execute('''BACK = 0 CFG = { dw = { dead = false, on_round_over = function() BACK = BACK + 1 end } } E = { passes = 0, wave = 2, n = {}, note = function() end, away = function() return AWAY end, fresh = function() return E.mate ~= nil end, pair = function() return true end }
     function E.round() return E.wave and E.passes * 5 + (E.special and 1 or E.wave) end''')
    L.execute(cut("function E.respawn(now, step)", "function E.boss_of(round)")); return L
def st(L, step, more=""): L.execute(f"{more} E.respawn(1, {step})"); return L.eval("BACK")
die = "CFG.dw.dead, CFG.dw.dead_at = true, 5"
L = run(); st(L, 300, die); ok(st(L, 300) == 0 and st(L, 350) == 1 and st(L, 400, "E.wave = 3") == 1, "dead in round 2: back at its end step, once")
L = run(); st(L, 350, die); ok(st(L, 350) == 0 and st(L, 400, "E.wave = 3") == 1, "dead in the end step: when round 3 begins")
L = run(); st(L, 300, die); ok(st(L, 300, "E.mate = { there = true, passes = 0, wave = 3 }") == 1, "the other player's game is a round further: that counts")
L = run(); st(L, 600, "E.wave = 5 " + die); ok(st(L, 650, "AWAY = true E.passes = 1 E.wave = 1") == 0 and st(L, 200, "AWAY = false") == 1, "round 5 to 6: not on the way back, but when it is there")
L = run(); st(L, 300, die); st(L, 350); st(L, 350, "CFG.dw.dead = false"); st(L, 400, "E.wave = 3 CFG.dw.dead, CFG.dw.dead_at = true, 9"); ok(L.eval("BACK") == 1 and st(L, 450) == 2, "dead again in the next round: back again")

# 3. how they come back
L = LuaRuntime(); L.execute('''UP, HP, WENT, CHAT = nil, 0, nil, {} H = { who_is_there = function() return "Bob" end, get_up = function(w) UP = w CFG.dw.dead = false HP = 300 end }
 CFG = { tp = { n_done = 0, go = function(_, via) WENT = via CFG.tp.n_done = CFG.tp.n_done + (OPEN and 1 or 0) CFG.tp.last_text = "a menu is open" end }, dw = { dead = true, n_revived_by_save = 0, n_revived_in_place = 0, n_moved = 0, n_not_moved = 0, MOVE_RETRY_S = 1, note = function() end, fill = function() HP = 1000 end } }
 function chat_add(_, t) CHAT[#CHAT + 1] = t end''')
L.execute(cut("function CFG.dw.revive(now, how)", "-- every frame (from pstat.update)"))
L.execute("CFG.dw.revive(1, 'round')"); ok(L.eval("UP == 'the round is over' and HP == 1000 and WENT == 'round over' and CFG.dw.move_wait ~= nil and CHAT[1] == 'The round is over: you are back.'"), "round: full health, next to the other player, tried again if it is refused")
L.execute("CFG.dw.dead, CFG.dw.move_wait, OPEN = true, nil, true CFG.dw.revive(2, 'save')"); ok(L.eval("HP == 300 and WENT == 'tape recorder' and CFG.dw.move_wait == nil and CFG.dw.n_revived_by_save == 1"), "a tape recorder: as before")
L.execute("CFG.dw.dead, WENT = true, nil CFG.dw.revive(3, 'stay')"); ok(L.eval("WENT == nil and CFG.dw.n_revived_in_place == 1"), "in place: not moved")

# 4. the emptied body
L = LuaRuntime(); L.execute('''FIN, WHOLE, SAID = false, 0, {} tracer = { crumb = function() end } sdk = {} function enemy_is_dead() return false end
 AC = { call = function(_, m) if m == "recoveryAll" then WHOLE = WHOLE + 1 FIN = false else return FIN end end }
 CFG = { marg = { jobs = {} }, mold = { molded = function() return true end }, limb = { recs = { a = { mask = 0 } }, pending = {} }, molded = { n = {}, copies = {}, find_comp = function() return AC end, is_there = function() return true end, brain = function() end, visible = function() end, note = function(t) SAID[#SAID + 1] = t end } }
 L = CFG.limb L.SYNC_PARTS = { 0, 1, 2, 3, 4 } C = { taken_at = 0, go = 1 } CFG.molded.copies.a = C EN = { alive = true } T = 1
 function go(s) for _ = 1, s * 4 do T = T + 0.25 CFG.molded.emptied("a", C, EN, T) for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end end''')
L.execute(cut("function L.fresh_body(name)", "\nfunction L.", ) if False else src[src.index("function L.fresh_body(name)"):src.index("end\n", src.index("return n >= 4")) + 4])
L.execute(cut("CFG.molded.EMPTY_S, CFG.molded.EMPTY_TRIES", "function CFG.molded.drive(name, c, e, now)"))
L.execute("L.recs.a.mask = 2 go(5)"); ok(L.eval("WHOLE") == 0, "a living one without an arm is left alone")
L.execute("L.recs.a.mask = 31 go(0.5) L.recs.a.mask = 2 go(1)"); ok(L.eval("WHOLE") == 0, "off for half a second, as it grows out of the wall: left alone")
L.execute("L.recs.a.mask = 31 go(1)"); ok(L.eval("WHOLE == 1 and L.pending.a.mask == 2 and #SAID == 1"), "every part off: made whole once, the lost arm taken off again")
L.execute("L.recs.a = { mask = 0 } go(1) FIN = true go(1)"); ok(L.eval("WHOLE") == 2, "its death had ended though it lives: made whole")
L.execute("EN.alive = false FIN = true go(3)"); ok(L.eval("WHOLE") == 2, "dead on the host: nothing")
L.execute("EN.alive = true AC.call = function(_, m) if m == 'recoveryAll' then WHOLE = WHOLE + 1 return end return true end go(30)"); ok(L.eval("WHOLE") == 6, "it does not help: six tries at the most")

# 5. fallen out of the level: not for the game of the joiner to say
L = LuaRuntime(); L.execute('''HOOKS, SAID = {}, 0 state = { role = "join" } enemy = { remote = { a = { alive = true }, b = { alive = false } } } sdk = { PreHookResult = { CALL_ORIGINAL = 0, SKIP_ORIGINAL = 1 },
 find_type_definition = function(t) return { get_method = function(_, m) return t .. "." .. m end } end, hook = function(m, f) HOOKS[#HOOKS + 1] = f end, to_managed_object = function(n) return { call = function() return { get_address = function() return n end } end } end }
 CFG = { molded = { n = {}, copies = { a = { addr = 7, taken_at = 0 }, b = { addr = 8, taken_at = 0 }, d = { addr = 9, taken_at = 0, dying = true } }, note = function() SAID = SAID + 1 end } }''')
L.execute(cut("function CFG.molded.no_fall_suspend(args)", "function CFG.molded.emptied(name, c, e, now)"))
f = lambda n: L.eval(f"HOOKS[1]({{ 0, {n} }})")
ok(L.eval("#HOOKS") == 2 and f(7) == 1 and f(7) == 1 and L.eval("SAID == 1 and CFG.molded.n.falls_refused == 2"), "a living copy: refused, said once")
ok(f(8) == 0 and f(9) == 0 and f(5) == 0, "dead on the host, dying here, or my own game's: as the game does it")
L.execute("state.role = 'host'"); ok(f(7) == 0, "the host's own: untouched")
raise SystemExit(1 if bad else 0)
