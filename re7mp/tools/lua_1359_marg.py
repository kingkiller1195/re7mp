# Checks of build 13.59, Marguerite's window, pit floor, black swarm, death and insects, against a small strict stand-in of the game: py -3.12 tools/lua_1359_marg.py (needs lupa).
# The functions are cut out of the real script. The stand-in refuses a method it does not know and an integer for a Single.
import os, lupa.lua54 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def cut(x, y): k = src.index(x); return src[k:src.index(y, k)] + "\n"
MOCK = '''NOW = 100 os.clock = function() return NOW end tracer = { crumb = function() end } SAID = {} say = function(t) SAID[#SAID + 1] = t end enemy_note = say
state = { role = "client", local_pos = { x = 1, y = 0, z = 80 } } SCENE = {} FLAGS = {} ORDER = {} N = 0
function scene_object() return { call = function(_, k, n) assert(k == "findGameObject(System.String)", k) return SCENE[n] end } end
function obj(m) N = N + 1 local o = { a = N, m = m or {} } function o:get_address() return self.a end function o:call(k, ...) local f = self.m[k] assert(f ~= nil, "no method " .. k) if type(f) == "function" then return f(self, ...) end return f end return o end
function comp() local c = obj() c.on = true c.m.get_Enabled = function(s) return s.on end c.m.set_Enabled = function(s, v) s.on = v end return c end
function gobj(name, draw, upd, comps) local g = obj() g.name, g.draw, g.upd = name, draw, upd
    g.m = { get_DrawSelf = function(s) return s.draw end, set_DrawSelf = function(s, v) s.draw = v end, get_UpdateSelf = function(s) return s.upd end, set_UpdateSelf = function(s, v) s.upd = v end,
        ["getComponent(System.Type)"] = function(_, t) return comps and comps[t] end } SCENE[name] = g return g end
sdk = { typeof = function(t) return t end, find_type_definition = function(t) return t == "app.Util" and { get_method = function(_, m) assert(m == "setActive(via.GameObject, System.Boolean, System.Boolean)", m)
    return { call = function(_, _, g, u, d) g.upd, g.draw = u, d ORDER[#ORDER + 1] = g.name .. (d and " on" or " off") end } end } or nil end }
CFG = { marg = { jobs = {} }, busy = {}, jackdo = { flag = function(n) return FLAGS[n] end } } function jobs() local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end
'''
def new(*parts):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(MOCK)
    for p in parts: L.execute(p)
    return L, L.eval, L.execute
# 1. the greenhouse window and the floor over the pit
L, e, x = new('''P = { n = { other_chapter = 0, not_loaded = 0, settling = 0, already = 0 }, SETTLE_S = 3, MUTE_S = 3, box_on = true, tracked = {}, event = say, read = function(r) return r.c.broken end, find = function(m) return P.tracked[m.id] end }
function thing(name, go) local c = obj() c.broken = false c.m = { get_GameObject = go, ["TestBreak()"] = function(s) s.broken = true s.by = "TestBreak" end,
    ["setBreak(via.GameObject, System.Single)"] = function(s, g, f) assert(math.type(f) == "float", "a Single") assert(g == go) s.broken = true s.by = "setBreak" ORDER[#ORDER + 1] = "break" end }
    local r = { kind = "m", name = name, id = name, x = 0, z = 0, seen_at = 0, c = c } P.tracked[name] = r return c end
function tell(id, t) return P.apply_one({ kind = "m", id = id, want = true, ch = "", t = t }, NOW) end''',
    cut("P.WALL, P.WALL_SOLID", "\n-- (13.50, 23 Dec, the owner: \"jack doesnt break the table\")"), cut("function P.apply_one(e, now)", "\nfunction P.apply_pending"))
x('BEFORE = gobj("sm9313_GhBeforeWindow", true, true) W = thing("sm9313_GhBreakableWindow", gobj("sm9313_GhBreakableWindow", true, false)) R = tell("sm9313_GhBreakableWindow", 99) jobs()')
ok(e("R == true and table.concat(ORDER, ', ')") == "sm9313_GhBeforeWindow off, sm9313_GhBreakableWindow on, break", "the greenhouse window: whole boards off, the breaking one on, then broken, in the game's order")
x("BEFORE.draw = true NOW = 110 P.wall_look(NOW) jobs()"); ok(e("BEFORE.draw") is False, "broken but the whole boards still there: taken away")
x("ORDER = {} NOW = 120 P.wall_look(NOW) jobs()"); ok(e("#ORDER") == 0, "and then left alone")
x('O = thing("sm9202_BreakWindow01A_A", gobj("sm9202_BreakWindow01A_A", true, true)) tell("sm9202_BreakWindow01A_A", 119) jobs()'); ok(e("O.by") == "TestBreak", "the old house's windows: as before")
x('PIT = "sm9199_BreakOldHouseUndeDoor02A_A" F = thing(PIT, gobj(PIT, true, true)) CFG.marg.pit = function() return OVER end CFG.guard = { why = function() return GUARD end }')
ok(e("tell(PIT, 119)") is False, "the pit's floor: not before my own push"); x("OVER, GUARD = true, 'a cutscene is playing'"); ok(e("tell(PIT, 119)") is False, "not during it")
x("GUARD = nil"); ok(e("tell(PIT, 119.9)") is True, "at once when it is over"); x("jobs()"); ok(e("F.by") == "TestBreak", "without the scene's own delay")
x("F.broken, F.by = true, nil"); ok(e("tell(PIT, 118)") is True, "broke by itself: done"); x("jobs()"); ok(e("F.by") is None, "and not broken twice")
x("F.broken, OVER = false, false FLAGS.c03_3_Main_InsectFallBattleFinish = true"); ok(e("tell(PIT, 110)") is True, "the fight is won already: too")
x('gobj("sm9064_OldHouseUndeDoor02A", true, true)'); ok(e("P.pit_word()") == "whole boards STILL DRAWN, _A WHOLE", "the log line says what is whole")
ok('"sm9199_breakoldhouseundedoor" } }' in src, "the pit's floor is on the list that is told")
# 2. the black swarm and the side hole's boards
L, e, x = new("G = CFG.marg G.n = {} G.note = say", '''ST = "EFF_Play" CFG.gsync = { state = function() return ST end } fsm = obj({ ["setCurrentState(System.String)"] = function(_, s) ST = s end }) COL = comp()
gobj("sm0000_Scale_VfxShallowWaterInsect", true, true, { ["via.fsm.Fsm"] = fsm }) WOOD = gobj("sm2064_BreakWood01A", true, true, { ["via.physics.Colliders"] = COL }) function run(s) for _ = 1, s do NOW = NOW + 1 G.hole(NOW) jobs() end end''',
    cut("G.HOLE_AT = {", "\nfunction G.run_jobs()"))
x("run(20)"); ok(e("ST == 'EFF_Play' and WOOD.draw"), "before the story is past the hole: nothing is touched")
x("FLAGS.c03_3_Main_ApproachingInsectHole = true GUARD = 'a cutscene is playing' CFG.guard = { why = function() return GUARD end } run(20)"); ok(e("ST") == "EFF_Play", "not during a scene")
x("GUARD = nil run(10)"); ok(e("ST == 'EFF_Stop' and not WOOD.draw and not WOOD.upd and not COL.on"), "after it: the swarm is stopped, the side hole's boards are gone with their collision")
ok(e("G.n.swarm_stopped == 1 and G.n.side_boards == 1"), "once each"); x("ST = 'EFF_Play' state.local_pos.z = 200 run(20)"); ok(e("ST") == "EFF_Play", "far away: nothing is looked for")
# 3. her death in the game's own turn
L, e, x = new('''enemy = { driven = {} } CFG.ids = { family = function(n) return n:lower() end } CFG.mold = { items = function(t) return t end } KILLED = 0 enemy_is_dead = function() return false end
sdk.find_type_definition = function() return { get_field = function() return { get_data = function() return 1 end } end } end
AC = obj({ selfDie = function() KILLED = KILLED + 1 end }) AC.get_type_definition = function() return { get_full_name = function() return "app.Em3600ActionController" end } end
GO = gobj("Em3600", true, true) GO.m.get_Components = { AC } root = { name = "Em3600", go = GO }''', cut("enemy.die_here = {", "\n----------"))
x("enemy.die_here.step(root, { alive = true }, 100) R = enemy.die_here.step(root, { alive = false }, 101)"); ok(e("R == true and KILLED == 0 and #CFG.marg.jobs == 1"), "her death is not asked for in the script's frame")
x("jobs()"); ok(e("KILLED == 1 and enemy.die_here.n.deaths == 1 and enemy.die_here.n.errors == 0"), "but in the game's turn, once"); x("enemy.die_here.step(root, { alive = false }, 102) jobs()"); ok(e("KILLED") == 1, "not again")
# 4. the bodies of dead insects
L, e, x = new('''enemy_is_dead = function(r) return r.dead end POOLED = 0 CFG.molded = { repool = function() POOLED = POOLED + 1 end } CFG.mold = { points = {} }
function bug(name, named, upd) local col = comp() local g = gobj(name, true, upd, { ["via.physics.Colliders"] = col }) g.col = col if named then CFG.mold.points[#CFG.mold.points + 1] = { s = { get_field = function() return g end } } end
    CFG.deadhide.mark({ name = name, go = g, dead = true }, "molded copy", { pool = true }) return g end''', cut("CFG.deadhide = {", "\n-- (13.49, 22 Dec, the testers"))
x('CFG.mold.points[1] = { s = { get_field = function() return nil end } } A = bug("Em5400_a", false, true) B = bug("Em5400_b", true, true) C = bug("Em5520_c", false, false) M = bug("Em4000_d", false, true) NOW = 107 CFG.deadhide.update(NOW) jobs()')
ok(e("A.upd == false and not A.draw and A.col.on and POOLED == 1"), "a dead insect that no spawn point names: asleep, so its body is free; its collision stays on for the next one")
ok(e("B.upd and not B.draw"), "one its spawn point still names is left to the game"); ok(e("C.col.on and CFG.deadhide.n.bugs_free == 1"), "one that sleeps already: only hidden")
ok(e("M.upd and not M.col.on"), "a Molded: as before")
# 5. the whole boards over the pit
L, e, x = new("GS = { m = {}, q = {}, n = {}, FOLLOW_S = 9, note = say, state = function(f) return f.st end, run_on = function() end, scene_door = function() end, end_only = function() end } CFG.gsync = GS CFG.guard = { why = function() return GUARD end }",
    cut("GS.MEND = {", "\nfunction GS.flag_tick(now)"), "function GS.serve(key, list, now) local r = GS.m[key] local nm, cur = r.name, GS.state(r.fsm)\n" + cut("    if cur == \"FloorOff\" and nm ==", "    if list[1].from ~= cur then") + " return 'goes on' end",
    '''fsm = obj({ ["setCurrentState(System.String)"] = function(s, v) s.st = v end }) R = { name = GS.LID.script, fsm = fsm } GS.m[R.name] = R function run(n) for _ = 1, n do NOW = NOW + 1 GS.mend_tick(NOW) end end FLAGS.c03_3_Main_InsectFallEventLineOn = true''')
x("fsm.st = 'FloorOff' Q = { { from = 'FloorOff', to = 'StateEnd' } } V = GS.serve(R.name, Q, NOW)"); ok(e("V == false and #Q == 0 and fsm.st == 'FloorOff'"), "the step that takes the whole boards away is left to finish by itself")
x("fsm.st = 'ThinkSet' Q = { { from = 'ThinkSet', to = 'FloorOff' } }"); ok(e("GS.serve(R.name, Q, NOW)") == "goes on", "the step into it is still taken")
x("fsm.st = 'StateEnd' run(5)"); ok(e("fsm.st") == "StateEnd", "the room is not here: waits"); x("LID = gobj(GS.LID.whole, true, true) GUARD = 'scene' run(5)"); ok(e("fsm.st") == "StateEnd", "not during the scene")
x("GUARD = nil run(2)"); ok(e("fsm.st") == "AdvancedEnd", "whole boards after the scene: the game's own end state takes them away")
x("fsm.st = 'StateEnd' R.mended, R.mend_since = nil, nil LID.draw = false run(3) LID.draw = true run(3)"); ok(e("fsm.st") == "StateEnd", "gone already: not looked for again")
x("fsm.st = 'ThinkSet' R.mended, R.mend_since = nil, nil run(5)"); ok(e("fsm.st") == "ThinkSet", "the older rule still waits its 6 s"); x("run(3)"); ok(e("fsm.st") == "AdvancedEnd", "and still works")
print("FAILED:" if bad else "all good", bad or ""); raise SystemExit(bad != 0)
