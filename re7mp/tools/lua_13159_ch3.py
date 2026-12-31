# 13.159, the old house: patches of insects on a door, insects the host's zones put to sleep, one refused scene, whom Marguerite is given, Mia at the gate, Molded without a spawn point. Run: py -3.12 tools/lua_13159_ch3.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW = 0 os.clock = function() return NOW end SENT = {} function net_send(k, t) SENT[#SENT + 1] = t end HEAR = {} function net_on(k, f) HEAR[k] = f end PEER = true function peer_present() return PEER end function say() end
 tracer = { crumb = function() end } state = { role = "host", local_pos = { x = 0, y = 0, z = 0 } } SCENE = {} function scene_object() return SCENE end function pack(o) o.add_ref = function() end o.release = function() end return o end
 function run() local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end
 CFG = { marg = { jobs = {}, HOLE = 4, HOLE_DEAD = 5 }, busy = {}, mold = { items = function(l) return l end }, molded = { is_there = function() return THERE ~= false end } }'''
# --- the insects on a door: patch by patch
def door():
    L = LuaRuntime(); L.execute(BASE + '''
 HP, IDS, CUT, DIED = 100, { 0, 1, 2, 3 }, {}, 0
 local go = pack({ call = function(_, w) if w == "get_Transform" then return { call = function() return { x = 5, y = 1, z = 6 } end } end end })
 DC = pack({ call = function(_, w, a, b) if w == "get_health" then return HP elseif w == "get_maxHealth" then return 100 elseif w == "getHealthInfo" then return { call = function() end } elseif w == "get_GameObject" then return go else HP = a end end })
 AC = pack({ call = function() HP = 0 DIED = DIED + 1 end })
 go.call = function(_, w, t) if w == "get_Transform" then return { call = function() return { x = 5, y = 1, z = 6 } end } end return t:find("Damage") and DC or AC end
 TH = pack({ get_address = function() return 77 end, call = function(_, w, id) if w == "get_GameObject" then return go elseif w == "get_useEffectIdList" then return { table.unpack(IDS) } end
   for i, v in ipairs(IDS) do if v == id then table.remove(IDS, i) CUT[#CUT + 1] = id return end end end })
 SCENE.call = function(_, w, t) return t:find("5540") and { TH } or {} end
 sdk = { typeof = function(t) return t end, find_type_definition = function() return { get_field = function() return { get_data = function() end } end } end }
 function step(s) NOW = NOW + s CFG.doorbugs.update(NOW) run() end''')
    L.execute(cut("CFG.doorbugs = { on = true", "-- (13.8, 19 Dec) FLAMES ON ENEMIES")); return L
L = door(); L.execute('step(1) step(1)'); ok(L.eval("#SENT") == 0, "untouched: nothing is told")
L.execute('HP = 90 step(0.6) IDS = { 0, 2, 3 } step(0.6)'); ok(L.eval("table.concat(SENT, ' ')") == "h90|5.00|1.00|6.00 b:1|5.00|1.00|6.00", "burned: the health, then the patch that went")
L.execute('SENT = {} step(5) step(5)'); ok(L.eval("#SENT") == 0, "said once")
L = door(); L.execute('step(1) CFG.doorbugs.receive("h60|5.00|1.00|6.00") step(1)'); ok(L.eval("HP") == 60, "their damage: my health number really goes down")
L.execute('CFG.doorbugs.receive("b:2|5.02|1.00|6.00") step(1) step(1) step(1)'); ok(L.eval("#CUT == 1 and CUT[1] == 2 and #SENT == 0"), "their patch goes here too by the game's own call, and is not told back")
L.execute('CFG.doorbugs.receive("b:2|5.02|1.00|6.00") step(1) CFG.doorbugs.receive("x9|5|1|6") CFG.doorbugs.receive("b:12|5|1|6") step(1)'); ok(L.eval("#CUT == 1 and DIED == 0"), "one that is gone, or a word that is not known: nothing happens")
L.execute('THERE = false CFG.doorbugs.receive("b:0|5|1|6") step(1)'); ok(L.eval("#CUT") == 1, "taken down with its level: not touched")
L.execute('THERE = nil CFG.doorbugs.receive("d|5|1|6") step(1) step(1)'); ok(L.eval("DIED == 1 and #SENT == 0"), "the end of them as before")
ok(__import__("re").match(r"^\w+\|", "b:1|5|1|6") is None, "an older build does not read the new word (it would take it for the end)")
# --- insects beside the joiner, the host in a zone that sends them to sleep
L = LuaRuntime(); L.execute(BASE + ''' state.remote = { pos = { x = 20, y = 0, z = 0 } } S = { want = {}, note = function() end } CFG.molded.apart = function() return false end CFG.molded.is_bug = function(n) return n:find("Em5") ~= nil end
 sdk = { PreHookResult = { CALL_ORIGINAL = 0, SKIP_ORIGINAL = 1 }, to_int64 = function(v) return v end, to_ptr = function(v) return v end, hook = function(m, a, b) PRE, POST = a, b end,
   find_type_definition = function() return { get_method = function(_, n) SIG = n return n end } end }
 function point(id, addr, name, x) local p = { id = id } local o = { call = function(_, w) if w == "get_Name" then return name end return { call = function() return { x = x, y = 0, z = 0 } end } end }
   p.inst, p.kind = o, 0 p.s = { get_address = function() return addr end, get_field = function(_, k) if k == "EnemyInstance" then return p.inst elseif k == "suspendType" then return p.kind end return true end } return p end
 A_, B_, C_ = point("a", 11, "Em5520_a", 22), point("b", 12, "Em5400_b", 60), point("c", 13, "Em4000_c", 21) CFG.mold.points = { A_, B_, C_ }
 function zone(p, op) if not PRE then p.inst, p.kind = nil, 1 return "slept" end local r = PRE({ 0, 0, p.s.get_address(), op or 3 }) if r == 1 then return POST(1) end p.inst, p.kind = nil, 1 return POST("slept") end
 function step(s) for i = 1, s * 2 do NOW = NOW + 0.5 S.near.look(NOW) end end function back(p, o) p.inst, p.kind = o, 0 S.want = {} end''')
L.execute(cut("S.near = { M = 10", "function S.update(now)"))
L.execute('OA = A_.inst step(1)'); ok(L.eval("PRE == nil") and L.eval("zone(A_)") == "slept", "the first request goes through, nothing is watched yet")
L.execute('step(1)'); ok(L.eval("S.want.a ~= nil and S.near.n.resumed") == 1, "asleep beside the joiner: brought back")
L.execute('back(A_, OA) step(1)'); ok(L.eval("zone(A_)") == 0 and L.eval("A_.inst ~= nil and S.near.n.kept_awake == 1"), "the zone asks again: nothing done, it stays")
ok("app.EnemyGenerator.Operation" in L.eval("SIG"), "watched is the zones' call, not the one the level's scripts use")
ok(L.eval("zone(A_, 1)") == "slept", "another operation than the sleep is not touched")
L.execute('back(A_, OA) step(1)'); ok(L.eval("zone(B_)") == "slept" and L.eval("zone(C_)") == "slept", "one far from the joiner, and a Molded: as the game wants")
L.execute('state.remote.pos.x = 50 step(3)'); ok(L.eval("zone(A_)") == "slept", "the joiner has gone away: the zone's request goes through")
# --- a scene my level does not have
L = LuaRuntime(); L.execute(BASE + ''' S = { force = true, route_n = { nothing_and_no_cutscene = 0 }, force_refused = 0, force_count = 1, EM_CHECK_S = 2.5, notes = {}, force_clear = function() end, undo_move = function() end, note = function(t) S.notes[#S.notes + 1] = t end, attic_tick = function() end }
 CFG.story = S CFG.guard = { cutscene = function() return false end } function refuse(id) S.em_check = { id = id, at = NOW, rec = {} } NOW = NOW + 3 S.force_tick(NOW) end''')
L.execute(cut("function CFG.story.force_tick(now)", "-- Cutscene MARKERS (10.13)"))
L.execute('refuse("c03e65_00")'); ok(L.eval("S.force and S.em_refused.c03e65_00"), "one refused scene: only that one is left out")
L.execute('refuse("c03e65_01") refuse("c03e66_01")'); ok(L.eval("S.force"), "three")
L.execute('refuse("c03e66_00")'); ok(L.eval("not S.force and S.force_off_why ~= nil"), "four in a row: FORCE goes off as before")
ok('if S.em_refused and S.em_refused[id] then return skip(' in src and "S.em_refused, S.em_row = nil, 0" in cut("function CFG.story.forget_played", "function CFG.story.forget_tick"), "not asked for again until a load")
# --- whom Marguerite is given
L = LuaRuntime(); L.execute(BASE + ''' F = {} CFG.who = { in_other_scene = function() return TAPE end } CFG.tgt = { think_of = function() return TY and { call = function() return TY end } end }''')
L.execute(cut("function F.tape()", "-- HOST ----"))
ok(L.eval("(function() TY = 0 return F.stalks({}) end)()") is True, "wandering in the old house: her own sensor is asked")
ok(L.eval("(function() TY = 4 local a = F.stalks({}) TY = 5 return a or F.stalks({}) end)()") is False, "the pit fight: as before")
ok(L.eval("(function() TY = nil local a = F.stalks({}) TAPE = true return not a and F.stalks({}) end)()") is True, "cannot be read: as before; the tape: always")
ok(src.count("A.ff.stalks(r)") == 2 and 'match("^[Ee]m3[016]00") then' in src, "both places use it, and both Marguerites keep the one they hold")
# --- Mia at the gate
L = LuaRuntime(); L.execute(BASE + ''' N = 0 S = {} CFG.story = { SCENE_RULES = { c03e31_00 = "play" }, note = function() N = N + 1 end } sdk = { typeof = function() end }
 SCENE.call = function() return GO and { call = function() return { get_field = function() return N_IN end } end } end''')
L.execute(cut("function CFG.story.left_mia()", "    local rule = S.SCENE_RULES and S.SCENE_RULES[id]") + ' FOLLOWED = id end')
L.execute('CFG.story.follow("c03e31_00", 0, 0, 0)'); ok(L.eval("FOLLOWED") == "c03e31_00", "not in this level: as before")
L.execute('GO, N_IN, FOLLOWED = true, 0, nil CFG.story.follow("c03e31_00", 0, 0, 0)'); ok(L.eval("FOLLOWED") == "c03e31_00", "still at the gate, or not there yet: as before")
L.execute('N_IN, FOLLOWED = 1, nil CFG.story.follow("c03e31_00", 0, 0, 0)'); ok(L.eval("FOLLOWED == nil and N") == 1, "I walked away from her: not taken back")
L.execute('CFG.story.follow("c03e60_00", 0, 0, 0)'); ok(L.eval("FOLLOWED") == "c03e60_00", "any other scene: as before")
ok("M.n.no_point" in cut("function CFG.molded.scan(now)", "function CFG.molded.spawn_later") and "M.pointless = nil" in cut("function CFG.molded.forget(why)", "\nend\n"), "a Molded without a spawn point here is written down, once for each load")
raise SystemExit(1 if bad else 0)
