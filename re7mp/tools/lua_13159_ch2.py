# 13.159, the owner's list, chapter 2 (main house): Jack's table and wall set off by the joiner, the pantry's hatch, Eveline gone, the corner Jack, the scissors, the standing car.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13159_ch2.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW = 0 os.clock = function() return NOW end SENT = {} function net_send(k, t) SENT[#SENT + 1] = t end function net_on() end function peer_present() return PEER ~= false end function say() end
 state = { role = "host", local_pos = { x = 0, y = 1.6, z = 0 }, render_pos = { x = 0, y = 1.6, z = 0 } } CHAPTER = 5 FLAG = {} SCENE = false JOBS = {}
 sdk = { typeof = function(t) return t end }
 CFG = { marg = { jobs = JOBS }, busy = {}, story = { my_chapter = function() return CHAPTER end }, house = { job = function(_, f) JOBS[#JOBS + 1] = f end }, jackdo = { flag = function(n) return FLAG[n] end },
   guard = { why = function() end, cutscene = function() return SCENE end }, mold = { items = function(l) return l end }, molded = { machine_with = function(go) return go.fsm end, is_there = function() return true end },
   gsync = { state = function(f) return f.st end, put = function(f, s) f.st = s PUT = (PUT or "") .. s .. " " return true end }, anchor = { retarget = function() POINTED = (POINTED or 0) + 1 return HALVES or 2 end } }
 function run() local j = JOBS JOBS = {} CFG.marg.jobs = JOBS for _, f in ipairs(j) do f() end end
 function obj(name, on, x, z) local o = { name = name, on = on, x = x or 0, z = z or 0, y = 0 } o.fsm = { st = "start", call = function(f, w, v) if w:find("setExecute") then f.run = v end end }
   o.call = function(s, w, v) if w == "get_Update" or w == "get_UpdateSelf" then return s.on elseif w == "set_UpdateSelf" then s.on = v elseif w == "get_DrawSelf" then return s.on elseif w == "get_Transform" then return s
     elseif w == "get_Position" then return s elseif w == "get_Parent" then return s.par elseif w == "get_GameObject" then return s elseif w:find("getComponent") then return s.comp end end return o end
 OBJ = {} function scene_object() return { call = function(_, w, n) if w:find("findGameObject") then return OBJ[n] end return LIDS end } end
 enemy = { roots = {}, read_grab = function() return GRAB end }'''
def fresh(a, b, more=""):
    L = LuaRuntime(); L.execute(BASE + more); L.execute(cut(a, b)); return L
# --- Jack's table
JB = ("CFG.jbreak = {", "-- THE HATCH IN THE PANTRY")
MORE = ''' JACK = obj("Em3000", true, 20, 3) enemy.roots = { { name = "Em3000_n2", go = JACK } }
 TABLE = obj("200_Jack_TableBreak_SensorEnemyPlayer", false) TABLE.fsm.st = "AreaTest_PL" TABLE.par = obj("NoRegulation", true) OBJ[TABLE.name] = TABLE
 WALL = obj("200_JackWallBreak", true) WALL.fsm.st = "CheckDiscoverFlag" OBJ[WALL.name] = WALL OBJ.sm9048_BreakWallanim = obj("sm9048_BreakWallanim", true)
 FLAG = { c03_1_JackBreakDownTable = false, c03_1_JackBreakWall = false, c03_1_JackDiscoverFirst = true, c03_1_Main_LDKLightChange = true }
 function them(x, z) state.render_pos.x, state.render_pos.z = x, z end
 function go(s) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 0.1 CFG.jbreak.update(NOW) run() end end them(0, 0)'''
L = fresh(*JB, MORE)
L.execute("go(1) them(20, 2) go(0.2)"); ok(L.eval("TABLE.on == true and PUT == nil"), "the joiner is at the table with Jack: the host's script is switched on first")
L.execute("go(0.5)"); ok(L.eval("PUT") == "thinkSet " and L.eval("TABLE.fsm.run") is True, "a moment later it gives Jack the order, once")
L.execute('FLAG.c03_1_JackBreakDownTable = true TABLE.fsm.st = "StateEnd" go(20)'); ok(L.eval("PUT") == "thinkSet " and L.eval("TABLE.on") is True, "broken: never again")
L = fresh(*JB, MORE); L.execute("TABLE.fsm.st = nil them(20, 2) go(1)"); ok(L.eval("PUT") == "thinkSet ", "a script that is off and tells no step: the same")
L = fresh(*JB, MORE); L.execute("them(20, 2) go(14)"); ok(L.eval("TABLE.on == false and TABLE.fsm.st") == "AreaTest_PL", "he did not do it in 12 s, the host is elsewhere: the script is as it was")
L = fresh(*JB, MORE); L.execute("state.local_pos.x, state.local_pos.z = 20, 2 them(20, 2) go(14)"); ok(L.eval("TABLE.on") is True, "the host stands in the room himself: the script stays on")
for why, lua in (("Jack is elsewhere", "JACK.x = 7"), ("Jack is put away", "JACK.on = false"), ("he holds somebody", 'GRAB = "CommonTurn_EM:Turn"'), ("the dinner is not over", "FLAG.c03_1_Main_LDKLightChange = false"),
                 ("a scene plays", "SCENE = true"), ("I am the joiner", 'state.role = "join"'), ("alone", "PEER = false"), ("another part of the game", "CHAPTER = 7"), ("the flag is not known", "FLAG.c03_1_JackBreakDownTable = nil"),
                 ("the level has put the script away", "TABLE.par.on = false"), ("the joiner is upstairs", "state.render_pos.y = 5.6")):
    L = fresh(*JB, MORE); L.execute(lua + " them(20, 2) go(3)"); ok(L.eval("PUT == nil and TABLE.on == false"), "no order: " + why)
# --- Jack's wall
L = fresh(*JB, MORE); L.execute("JACK.z = 13 them(12, 13) go(0.3) them(13.3, 13) go(0.4)")
ok(L.eval("PUT") == "JackActiveOff " and L.eval("POINTED") >= 1 and L.eval("WALL.fsm.run") is True, "the joiner walks east past the wall: the player's half is the stand-in's, then the host's script begins at its first working step")
L.execute("go(5)"); ok(L.eval("POINTED") >= 2, "the half is given to the stand-in again while Jack is on his way")
L = fresh(*JB, MORE); L.execute("JACK.z = 13 them(15, 13) go(0.3) them(13.4, 13) go(2)"); ok(L.eval("PUT == nil"), "from the east: nothing, as in the level")
L = fresh(*JB, MORE); L.execute("HALVES = 0 JACK.z = 13 them(12, 13) go(0.3) them(13.3, 13) go(2)"); ok(L.eval("PUT == nil"), "no stand-in for the half: left alone, the host is not thrown about")
L = fresh(*JB, MORE); L.execute("JACK.z = 13 go(16) Q = { { to = 'CheckFlag', at = NOW }, { to = 'StateEnd', at = NOW } } R = CFG.jbreak.told(Q, NOW) go(1)"); ok(L.eval("R == false and #Q == 0 and PUT == nil"), "passes of the wall script that did nothing are not copied")
L.execute("Q = { { to = 'WallBreak', at = NOW } } CFG.jbreak.told(Q, NOW) go(1)"); ok(L.eval("PUT") == "JackActiveOff ", "the joiner's script gave the order: mine begins too")
ok('if nm:match("^%d+_Jack_?WallBreak") then return CFG.jbreak.told(list, now) end' in src, "the gimmick sync hands the wall's steps over")
g = LuaRuntime().eval('function(n) return n:match("^%d+_Jack_?WallBreak") ~= nil end')
ok(g("200_JackWallBreak") and g("200_Jack_WallBreak_Ch3_2") and not g("200_JackCutLeg"), "both wall scripts are meant, and only they")
# --- the hatch
LID = ''' LID = { f = { CurrentState = 1, IsOpenable = true, IsAutoClosable = true }, get_field = function(s, n) return s.f[n] end, set_field = function(s, n, v) s.f[n] = v end, get_address = function() return 77 end,
   call = function(s, w, v) if w == "get_GameObject" or w == "get_Transform" then return s elseif w == "get_Position" then return { x = 10.4, y = -0.1, z = 11 } elseif w == "requestChangeState" then s.f.CurrentState = v end end }
 LIDS = { LID } state.local_pos.x, state.local_pos.z = 14, 11 state.render_pos.x, state.render_pos.z = 14, 11
 function go(s) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 0.1 CFG.hatch.update(NOW) end end'''
HA = ("CFG.hatch = {", "net_on(CFG.hatch.MSG")
def lid(k): return L.eval("LID.f." + k)
L = fresh(*HA, LID); L.execute("go(1) KEY = next(CFG.hatch.list)"); ok(L.eval("KEY") == "10.0.11" or L.eval("KEY") == "10.-0.11" or L.eval("KEY:match('^%d+%.%-?%d+%.%d+$') ~= nil"), "the hatch is found: " + str(L.eval("KEY")))
L.execute("LID.f.CurrentState = 2 go(1) LID.f.CurrentState = 3 go(1)"); ok(L.eval("#SENT == 1 and SENT[1] == 'o|' .. KEY"), "opened here: told once")
L.execute("LID.f.CurrentState = 4 go(1) LID.f.CurrentState = 1 go(1)"); ok(L.eval("#SENT == 2 and SENT[2] == 'c|' .. KEY"), "shut here: told once")
L = fresh(*HA, LID); L.execute("go(1) KEY = next(CFG.hatch.list) CFG.hatch.receive('o|' .. KEY) go(0.3)"); ok(lid("CurrentState") == 2 and L.eval("#SENT") == 0, "theirs is open: mine opens, and is not told back")
L.execute("LID.f.CurrentState = 3 go(1)"); ok(lid("IsAutoClosable") is False, "it does not shut by itself while theirs is open")
L.execute("CFG.hatch.receive('c|' .. KEY) go(0.3)"); ok(lid("IsAutoClosable") is True, "theirs is shut: mine may shut again")
L.execute("state.render_pos.x = 10.4 go(0.3)"); ok(lid("IsAutoClosable") is False, "but not while the other player stands at it")
L.execute("state.render_pos.y = -0.2 go(0.3)"); ok(lid("IsAutoClosable") is False, "nor while they are right under it"); L.execute("state.render_pos.x = 14 go(0.3)"); ok(lid("IsAutoClosable") is True, "they are away: it may")
L = fresh(*HA, LID); L.execute("LID.f.IsOpenable = false go(1) KEY = next(CFG.hatch.list) CFG.hatch.receive('o|' .. KEY) go(10)"); ok(lid("CurrentState") == 1 and L.eval("CFG.hatch.n.left_shut") == 1, "not unlocked here: it stays shut")
L = fresh(*HA, LID); L.execute("state.local_pos.x = 10.4 go(1) KEY = next(CFG.hatch.list) CFG.hatch.receive('o|' .. KEY) go(2)"); ok(lid("CurrentState") == 1, "I stand on it: not under my feet")
L.execute("state.local_pos.x = 14 go(0.3)"); ok(lid("CurrentState") == 2, "I step aside: it opens")
L = fresh(*HA, LID); L.execute("go(1) KEY = next(CFG.hatch.list) CFG.hatch.receive('o|' .. KEY) LID.f.CurrentState = 3 go(1) PEER = false go(0.3)"); ok(lid("IsAutoClosable") is True, "the other player is gone: given back")
L.execute("CFG.hatch.receive('x|1') CFG.hatch.receive('o|99.0.99') CFG.hatch.receive('')"); ok(True, "nonsense and hatches I do not have: nothing")
ok(src.count("net_on(CFG.hatch.MSG") == 1 and src.count("MSG = 102") == 1, "kind 102: one owner, one receiver")
# --- the level's scripts
L = LuaRuntime(); L.execute('CFG = { story = {} } sdk = { typeof = function() end } GS = { WALL = { NAME = "w" }, n = {}, has = function() return true end }'); L.execute(cut("GS.VIA_STEP = {", "-- (13.99998, 27 Dec, the owner:")); L.execute(cut("function GS.via_step(", "-- (13.50, 23 Dec, the owner: \"andres body"))
L.execute(cut("function GS.wake(r)", "function GS.run_on(name)"))
ok(L.eval('GS.via_step("200_Jack_Start_StayCornerOfPassage", "ThinkSet", "Move")') == "ActiveOn", "the corner Jack: told ThinkSet, mine goes through the step that switches him on")
ok(L.eval('GS.via_step("200_Jack_Start_StayCornerOfPassage", "ThinkSet", "ActiveOn")') is None, "in that step already: goes on")
ok(L.eval('GS.via_step("500_JackMansionAIOff_GoIntoBossRoomPassage", "StateEnd", "AdvancedEnd")') == "AdvancedEnd", "the house's Jack is switched off by the step that does it")
L.execute('ARMED = true R = { go = { call = function() return { set_field = function(_, _, v) ARMED = v end } end }, fsm = { call = function(f, w, v) f.run = v end } } GS.begin_if("200_Jack_Start_StayCornerOfPassage", "StateEnd", R) A1 = ARMED GS.begin_if("200_Jack_Start_StayCornerOfPassage", "Move", R)')
ok(L.eval("A1 == true and ARMED == false and R.fsm.run == true"), "a script that waits for its trigger is set going, and the trigger is spent; one that ended is not")
row = cut('{ pat = "^100_EvlineDisappear_LDKLightCandleChange$"', "    -- (13.9999, 27 Dec, the owner: \"Little hatch")
ok('set = "AdvancedEnd"' in row and "GS.begin(r)" in row and "done = { StateEnd = true }" in row, "Eveline at the dinner table: whoever leaves first, she is gone in both")
# --- the scissors
L = LuaRuntime(); L.execute('NOTES = {} NOW = 100 CFG = {} sdk = { typeof = function() end } J = { armed = 3, n = {}, note = function(t) NOTES[#NOTES + 1] = t end, copy = function() return "jack" end } J.go, J.armed_go = 1, 1')
L.execute('AC = { on = false, get_field = function(s) return s.master end, set_field = function(s, _, v) s.master = v end, call = function(s, w, v) if w == "setAttackColliderEnable" then s.on = v elseif w == "get_IsValid" then return s.master ~= nil else return s.on end end }')
L.execute('J.ws = { get_field = function() return HAVE end, call = function() return { call = function() return FOUND end } end }'); L.execute(cut("function J.scissors_hurt(now)", "-- (13.9999) JOINER: WHAT HE LEAVES BEHIND"))
L.execute("for i = 1, 5 do J.scissors_hurt(100 + i * 0.3) end"); ok(L.eval("#NOTES") == 0, "no attack part in the first moment: no verdict yet")
L.execute("HAVE = AC J.scissors_hurt(102)"); ok(L.eval("AC.on == true and AC.master == 'jack' and #NOTES == 1") and "can hurt me: true" in L.eval("NOTES[1]") and "linked to him true" in L.eval("NOTES[1]"), "it comes: switched on, linked to him, written down")
L.execute("AC.on = false J.scissors_hurt(103)"); ok(L.eval("AC.on == true and #NOTES == 1"), "kept on")
L.execute("HAVE = nil FOUND = AC AC.on = false J.hits_on_at = nil J.scissors_hurt(200) J.scissors_hurt(204) N1 = AC.on J.scissors_hurt(205.5)"); ok(L.eval("N1 == false and AC.on == true"), "not in its field after 5 s: found on the scissors themselves")
L.execute("FOUND = nil J.hits_on_at = nil for i = 0, 40 do J.scissors_hurt(300 + i * 0.3) end"); ok("no attack part here after 6 s" in L.eval("NOTES[#NOTES]"), "none at all: said once")
# --- the standing car
L = LuaRuntime(); L.execute('COL = { call = function(_, _, v) COL.on = v end } S = { n = {}, RUN_B = 2.8, RUN_F = 3, rs = { phase = "bystander" }, puppet = { coll_off = COL }, player_pos = function() return PX, 0, PZ end, qinv = function(q) return q end, qrot = function(_, v) return v end } PX, PZ = 4, 0')
L.execute(cut("S.STAND_S, S.SOLID_W", "function S.undo_puppet()")); L.execute("function at(t, m) S.solid(t, m, 0, 0, 0, {}) end")
L.execute("at(0, false) at(0.4, false)"); ok(L.eval("COL.on == nil"), "just stopped: not yet"); L.execute("at(0.7, false)"); ok(L.eval("COL.on") is True, "it stands: solid")
L.execute("at(1, true)"); ok(L.eval("COL.on") is False, "it moves on: off first")
L.execute("PX = 0.5 at(2, false) at(3, false)"); ok(L.eval("COL.on") is False, "I stand in it: not round me"); L.execute("PX = 3 at(4, false)"); ok(L.eval("COL.on") is True, "I left: solid")
L.execute('at(5, true) S.rs.phase = "puppet" at(6, false) at(7, false)'); ok(L.eval("COL.on") is False, "I ride in it: never")
raise SystemExit(1 if bad else 0)
