# 13.159, the old house: patches of insects on a door, insects the host's zones put to sleep, one refused scene, whom Marguerite is given, Mia at the gate (two games), Molded without a spawn point. Run: py -3.12 tools/lua_13159_ch3.py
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
 AC = pack({ call = function(_, w) if w == "get_isSlippingFire" then return false end HP = 0 DIED = DIED + 1 end })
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
# --- Mia at the gate: two games, each with the level's three scripts, a tick of 1/20 s
def gate():
    L = LuaRuntime(); L.execute(BASE + """ function game(name)
   local g = { name = name, step = 200, ready = "newstateC47D445C", scene = "State00", scene_on = false, scream_on = true, armed = true, count = 0, scream = "ActiveOffMia", played = 0, moved = 0, mia = true, inbox = {}, out = {} }
   g.fsm_ev, g.fsm_ready = { w = "scene" }, { w = "ready" }
   g.tr = { get_field = function(_, k) if k == "_IsOnColliderSet" then return g.armed end return g.count end, set_field = function(_, k, v) g.armed = v end }
   g.go_scream = { call = function(_, w, t) if w == "getComponent(System.Type)" then return t == "app.TriggerInAction" and g.tr or { call = function() g.run = true end } elseif w == "get_Update" then return g.scream_on and g.step == 200 end end }
   g.go_ev = { call = function(_, w, a) if w == "getComponent(System.Type)" then return g.fsm_ev elseif w == "get_UpdateSelf" then return g.scene_on elseif w == "set_UpdateSelf" then g.scene_on = a end end }
   g.go_ready = { call = function() return g.fsm_ready end }
   g.S = { note = function() end, SCENE_RULES = { c03e31_00 = "play" } }
   return g end
 function use(g) G_ = g CFG.story = g.S CFG.gsync = { state = function(f) return g[f.w] end } CFG.slow = { story = function() return g.step end } CFG.hsend = function(k) g.out[#g.out + 1] = { at = NOW, k = k } end
   sdk = { typeof = function(t) return t end } function scene_object() return { call = function(_, _, n) if g.gone then return nil end return n:find("Scream") and g.go_scream or n:find("ActiveOn") and g.go_ready or g.go_ev end } end end
 GAMES = { game("A"), game("B") } A, B = GAMES[1], GAMES[2] LAG = 0.1 """)
    code = cut("CFG.story.MIA = {", "    local rule = S.SCENE_RULES and S.SCENE_RULES[id]") + " G_.moved = G_.moved + 1 end CFG.story.MIA.SHARED = true" # (13.202: off by the owner's wish; the rule itself is still tried)
    L.globals().CODE = code
    L.execute("""for _, g in ipairs(GAMES) do use(g) load(CODE)() end
 function level(g) -- the level's own turn
   if g.step ~= 200 then return end
   if g.at_gate and g.scene_on and g.scene == "State00" then g.scene = "State01" g.S.running_here = { c03e31_00 = true } g.until_ = NOW + 24 g.starts = (g.starts or 0) + 1 g.began = true end
   if g.scene == "State01" and NOW >= g.until_ and g.scene_on then g.scene, g.scene_on, g.scream_on, g.S.running_here = "StateEnd", false, false, {} end
   if g.run and g.scream == "ActiveOffMia" and g.scream_on then g.scream, g.scene_on, g.mia, g.played = "State00", false, false, g.played + 1 end end
 function walk(g) if g.scream_on and g.armed and g.step == 200 then g.armed, g.count, g.run = false, 1, true end end
 function frame() NOW = NOW + 0.05
   for i, g in ipairs(GAMES) do local o = GAMES[3 - i] use(g) level(g)
     if g.began then g.began = nil o.inbox[#o.inbox + 1] = { at = NOW, k = "scene" } end
     for _, m in ipairs(g.out) do o.inbox[#o.inbox + 1] = m end g.out = {}
     for k = #g.inbox, 1, -1 do local m = g.inbox[k] if NOW - m.at >= LAG then table.remove(g.inbox, k) if m.k == "scene" then CFG.story.follow("c03e31_00", 0, 0, 0) else CFG.story.mia_heard(NOW) end end end
     CFG.story.mia_tick(NOW) end end
 function go(s) for _ = 1, s * 20 do frame() end end
 function open() for _, g in ipairs(GAMES) do g.ready, g.scene_on = "AdvancedEnd", true end end""")
    return L
ends = "(function(g) return string.format('%s starts=%d mia=%s voices=%d moved=%d open=%s', g.name, g.starts or 0, tostring(g.mia), g.played, g.moved, tostring(g.scene_on and g.scene == 'State00')) end)"
def say(L): return L.eval(ends + "(A)"), L.eval(ends + "(B)")
AWAY = "starts=0 mia=false voices=1 moved=0 open=false"
L = gate(); L.execute("open() go(1) walk(A) go(3)"); ok(say(L) == ("A " + AWAY, "B " + AWAY), "A walks away: over in both games by the level's own script, nobody moved")
L.execute("B.at_gate = true go(3) walk(B) go(3)"); ok(say(L) == ("A " + AWAY, "B " + AWAY), "B goes to the gate and past the box later: nothing more, the voices are not heard twice")
L = gate(); L.execute("open() go(1) walk(B) go(3)"); ok(say(L) == ("A " + AWAY, "B " + AWAY), "the same from the other side")
L = gate(); L.execute("open() B.at_gate = true go(2) walk(A) go(30)"); a, b = say(L)
ok(a.startswith("A starts=0 mia=false voices=1") and b == "B starts=1 mia=true voices=0 moved=0 open=false", "B is in the scene, A walks away: B's scene runs to its end, A has left (moved once, before, by the scene's start)")
L = gate(); L.execute("open() go(1) walk(A) B.at_gate = true go(30)"); a, b = say(L)
ok(a == "A " + AWAY and b == "B starts=1 mia=true voices=0 moved=0 open=false", "both in the same moment: B keeps the scene, A is not taken to it")
bad_race = 0
for i in range(14):
    L = gate(); L.execute("open() go(1) walk(A) go(%f) B.at_gate = true go(30)" % (i * 0.05)); a, b = say(L)
    bad_race += not (a == "A " + AWAY and b in ("B " + AWAY, "B starts=1 mia=true voices=0 moved=0 open=false"))
ok(bad_race == 0, "at any moment within 0.7 s: B has the scene whole, or it is over there as for A")
L = gate(); L.execute("""open() use(B) CFG.story.mia_heard(NOW) NOW = NOW + 0.2 CFG.story.mia_tick(NOW)"""); ok(L.eval("B.scene_on == false and B.played == 0"), "first held still for a moment")
L.execute("B.scene = 'State01' B.S.running_here = {} B.until_ = NOW + 24 go(1)"); ok(L.eval("B.scene_on == true and B.played == 0 and B.mia == true"), "it had begun in that very frame: let go on")
L = gate(); L.execute("walk(A) go(3)"); ok(L.eval("B.played") == 0, "A ran past before her entrance is over: B's waits")
L.execute("open() go(1) A.at_gate, B.at_gate = true, true go(3)"); ok(say(L) == ("A " + AWAY, "B " + AWAY), "her entrance ends: over in both, for A too who could have gone back to it")
L = gate(); L.execute("open() go(1) walk(A) A.step = 300 go(0.6)"); ok(L.eval("B.mia == false and B.played") == 1, "A is at the next step already: B still hears of it")
L = gate(); L.execute("open() B.step = 300 go(1) walk(A) go(3)"); ok(L.eval("B.played == 0 and B.mia == true"), "B's step has taken the scripts away: nothing is touched")
L = gate(); L.execute("open() go(1) walk(A) go(3) CFG.busy.busy = true go(1) CFG.busy.busy = nil for i, g in ipairs(GAMES) do g.scene, g.scream, g.scream_on, g.armed, g.count, g.played, g.mia, g.run = 'State00', 'ActiveOffMia', true, true, 0, 0, true, nil end open() go(3)")
ok(L.eval("A.played == 0 and B.played == 0 and A.scene_on and B.scene_on"), "a shared retry to before it: both can choose again")
L.execute("A.armed = false A.scene_on = false go(3)"); ok(L.eval("B.played == 1 and B.mia == false and A.mia == true"), "a save in which A had walked away: counts for B as well")
L = gate(); L.execute("A.gone, B.gone = true, true go(2) use(A) CFG.story.follow('c03e31_00', 0, 0, 0) CFG.story.follow('c03e60_00', 0, 0, 0)"); ok(L.eval("A.moved == 2 and A.S.MIA.n.errors") == 0, "another level: every scene is followed as before")
ok('elseif kind == "miagate" then' in src and "pcall(CFG.story.mia_tick, now)" in src, "heard and run")
ok("M.n.no_point" in cut("function CFG.molded.scan(now)", "function CFG.molded.spawn_later") and "M.pointless = nil" in cut("function CFG.molded.forget(why)", "\nend\n"), "a Molded without a spawn point here is written down, once for each load")
raise SystemExit(1 if bad else 0)
