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
# ===== the owner's answers of 31 Dec =====
# --- the dog heads
CR = BASE + """ items = { have_count = function(id) return BAG[id] or 0, true end, take_out = function(id, n) BAG[id] = (BAG[id] or 0) - n end } BAG = {} NOTES = {}
 CFG.sharedkey = { note = function(t) NOTES[#NOTES + 1] = t end } CFG.door = { old_try = function() return OLD end } CFG.hatch = { MSG = 102 }
 DOOR = obj("door", true) KID = { GimmickA = { st = "Default" }, GimmickB = { st = "Default" }, GimmickC = { st = "Default" }, ItemReaction = { st = "StateCheck_Reaction" } } OBJ.sm2013_TripleCrestDoor01A_ItemKeyLock = DOOR
 CFG.gsync.child = function(_, n) return KID[n] and { call = function() return { call = function() return KID[n] end } end } end
 CFG.gsync.put = function(f, s) PUT = (PUT or "") .. s .. " " local x = s:match("SelectSuccess(%u)") if x then KID["Gimmick" .. x].st = "StateCheck_GimmickOpen" end return true end
 function go(s) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 0.5 CFG.crest.update(NOW) run() end end NOW = 1000"""
def crest(lua=""): L = LuaRuntime(); L.execute(CR); L.execute(cut("CFG.crest = {", "net_on(CFG.hatch.MSG")); L.execute(lua); return L
L = crest('BAG["3CrestKeyC"] = 1 BAG["3CrestKeyA"] = 1 go(5)'); ok(L.eval('PUT == nil and #SENT == 0 and BAG["3CrestKeyC"] == 1'), "no head in the door: nothing is told, nothing is taken")
L.execute('KID.GimmickC.st = "StateCheck_GimmickOpen" go(6)'); ok(L.eval('BAG["3CrestKeyC"] == 0 and BAG["3CrestKeyA"] == 1 and SENT[1] == "d|C"'), "C is in its place: my own C goes, A stays, the other game is told")
L = crest('BAG["3CrestKeyB"] = 1 CFG.crest.heard("B", NOW) go(4)'); ok(L.eval('PUT == nil'), "theirs has B: the item use gets its time first")
L.execute('CFG.crest.heard("B", NOW) go(8)'); ok(L.eval('PUT == "SelectSuccessB " and BAG["3CrestKeyB"] == 0'), "still missing in mine: put in by the door's own step, once, and mine out of the bag")
L = crest('KID.ItemReaction.st = "SelectSuccessA" CFG.crest.heard("B", NOW) go(4) CFG.crest.heard("B", NOW) go(6)'); ok(L.eval("PUT == nil"), "the door is busy with another one: waits")
L.execute('KID.ItemReaction.st = "StateCheck_Reaction" CFG.crest.heard("B", NOW) go(4)'); ok(L.eval('PUT == "SelectSuccessB "'), "and then does it")
L = crest('OLD = true CFG.crest.heard("ABC", NOW) go(10)'); ok(L.eval("PUT == nil"), "over a shared retry the old door does not count")
L = crest('CFG.crest.heard("A", NOW) go(2) CFG.busy.busy = true go(2) CFG.busy.busy = nil go(20)'); ok(L.eval("PUT == nil"), "a load forgets what was heard")
L = crest('CFG.biorand = { own = function() return true end } BAG["3CrestKeyA"] = 1 KID.GimmickA.st = "StateCheck_GimmickOpen" go(6)'); ok(L.eval('BAG["3CrestKeyA"]') == 1, "on a BioRand seed the spare one is not touched")
L = crest('OUT = {} CFG.crest.look({ crest = "A" }, DOOR, OUT) S1 = OUT.shut SAID = OUT.open() CFG.crest.look({ crest = "A" }, DOOR, OUT)'); ok(L.eval('S1 == true and SAID == "put in" and OUT.shut == false'), "the net under the shared keys can put one in")
ok('["3crestkeya"] = true, ["3crestkeyb"] = true,\n' in src and src.count('door = "sm2013_TripleCrestDoor01A_ItemKeyLock", ') == 3, "A and B are one for both, C is given to each; three rows in the net")
# --- the shutter
L = LuaRuntime(); L.execute(BASE + " H = CFG.house H.bump = function() end H.note = function(t) NOTE = t end CFG.miawalk = { flag = function(n) return FLAG[n] end } SH = obj('sm9011_Shutter01D_Open', true) SH.fsm.st = 'StartState' OBJ[SH.name] = SH SH.fsm.call = function(f, w, v) f.st = v end COP = obj('900_DaveDead_ADE_Event_Obj', true) COP.fsm.st = 'ActivateOff' OBJ[COP.name] = COP")
L.execute(cut("H.SHUT = {", '-- THE FUSE CABINET ("Fuse cabinet')); L.execute("function t(n) NOW = NOW + 1 H.shutter_tick(NOW) run() end")
L.execute("""FR, SET, COMP = 0, {}, { get_address = function() return 77 end, get_field = function() return { call = function(_, m, id) SOUND = m .. ' ' .. id end } end } LAYER = { call = function(_, w) if w == 'get_Frame' then return FR elseif w == 'get_EndFrame' then return 630 end end }
 SHGO = { call = function(_, w, t) return t == 'app.Shutter' and COMP or { call = function() return LAYER end } end }
 sdk.PreHookResult = { SKIP_ORIGINAL = 'skip' } sdk.to_int64 = function(v) return v end sdk.typeof = function(t) return t end sdk.hook = function(m, pre) CHECK = pre end sdk.find_type_definition = function() return { get_method = function(_, n) return NOHOOK and error('x') or n end } end
 SH.fsm.call = function(f, w, v) if w == 'get_GameObject' then return SHGO end f.st = v SET[#SET + 1] = v end""")
L.execute("R = H.shutter_theirs(NOW) t()"); ok(L.eval("R == true and SH.fsm.st == 'GimmickOpen' and H.SHUT.want == nil"), "their press: my shutter opens, nothing else")
# 13.200: the shutter's own clip, with the "is somebody pushing" check held back until it is open
ok(L.eval("CHECK({ 0, 77 }) == 'skip' and CHECK({ 0, 78 }) == nil"), "13.200: nobody pushes here: the check is held back, for this shutter only")
L.execute("FR = 300 t() t()"); ok(L.eval("SH.fsm.st == 'GimmickOpen' and #SET == 1"), "on its way up it is left alone")
L.execute("FR = 630 t() t() t() t()"); ok(L.eval("SH.fsm.st == 'GimmickOpen_End' and #SET == 2 and H.SHUT.open == nil and CHECK({ 0, 77 }) == nil"), "up: put in the step that stays open, once, and the check is the game's again")
ok(L.eval("SOUND == 'trigger(System.String) SND_FSM_SM9011_SE_SHUTTER_OPEN_END'"), "13.202: and its noise ends with the game's own sound")
L.execute("SET, FR = {}, 5 SH.fsm.st = 'StartState' H.shutter_theirs(NOW) t() for _ = 1, 14 do t() end"); ok(L.eval("SH.fsm.st == 'GimmickOpen_End' and H.SHUT.open == nil and CHECK({ 0, 77 }) == nil"), "it never comes to the end of its rise: put open after 8 s")
L.execute("SET, H.SHUT.hooked, NOHOOK = {}, nil, true SH.fsm.st = 'StartState' H.shutter_theirs(NOW) t() t() t() t()"); ok(L.eval("SH.fsm.st == 'GimmickOpen_End' and H.SHUT.open == nil"), "no hook: opened as before")
L.execute("H.SHUT.hooked, NOHOOK = nil, nil")
L.execute("SH.fsm.st = 'StartState' H.shutter_theirs(NOW) t() COP.fsm.st = 'Event' SH.fsm.st = 'GimmickClose_End' t() t()"); ok(L.eval("SH.fsm.st == 'GimmickClose_End' and H.SHUT.open == nil"), "the cop's scene shuts it in between: left shut")
L.execute("SH.fsm.st = 'StartState_End' COP.fsm.st = 'Event' H.shutter_theirs(NOW) t()"); ok(L.eval("SH.fsm.st") == "StartState_End", "the cop's scene has begun here: the shutter the level has shut stays shut")
L.execute("COP.fsm.st = 'ActivateOff' OBJ[SH.name] = nil H.shutter_theirs(NOW) t() W = H.SHUT.want OBJ[SH.name] = SH t()"); ok(L.eval("W ~= nil and SH.fsm.st == 'GimmickOpen'"), "the garage is not loaded here: opened when it is")
L.execute("LI = { { to = 'SwitchOnCheck', at = NOW }, { to = 'OpenEndCheck', at = NOW } } SH.fsm.st = 'StartState' H.shutter('k', nil, LI, NOW) t()"); ok(L.eval("#LI == 0 and SH.fsm.st:find('^GimmickOpen') ~= nil"), "their script says it is open: the same")
L.execute("FLAG.c03_1_DaveDefectHead = true"); ok(L.eval("H.shutter_theirs(NOW)") is False, "after the cop's scene a press is a press again")
ok('c03e02_10 = "own", c03e02_00 = "move"' in src and "FORCE_ALWAYS = {}" in src, "the cop's loop is nobody's scene; the cop's death still brings the other one in")
# --- the wall's blow
KN = BASE + """ pstat = {} player = obj("Pl0000", true) function player_object() return player end tracer = { crumb = function() end } CFG.jack = { mine = function() return HELD end } CFG.hatch = { MSG = 102 }
 CFG.jackdo.hook = function(_, _, f) HOOK = f end sdk.to_managed_object = function(x) return { call = function() return x end } end state.role = "join" state.local_pos = { x = 12.5, y = 1.6, z = 13 }
 local function half(n, me) return { n = n, add_ref = function() end, call = function() return me end } end
 LIST = { half("EM", false), half("PL", true) } LO = { call = function(_, w, i, v) if w == "get_Count" then return #LIST elseif w == "get_Item" then return LIST[i + 1] elseif w == "RemoveAt" then table.remove(LIST, i + 1) else table.insert(LIST, i + 1, v) end end }
 EV = { get_address = function() return 5 end, call = function(_, w, n) if w:find("findEventSetting") then return n and { get_field = function() return LO end } end STARTED, WITH = n, #LIST .. LIST[1].n if FAIL then error("no") end EAC.cur = TASK end }
 TASK = { call = function() return EV end } EAC = { get_field = function(e, n) if n == "CurrentTask" then return e.cur end return e.nxt end, set_field = function(e, _, v) e.nxt = v end, call = function(e, w) if w == "get_isActive" then return e.cur ~= nil end ENDED = (ENDED or 0) + 1 if not STUCK then e.cur = nil end end }
 player.comp = EAC WALLO = obj("sm9048_BreakWallanim", true) WALLO.comp = EV OBJ.sm9048_BreakWallanim = WALLO
 function go(s) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 0.1 CFG.jbreak.update(NOW) run() end end NOW = 100"""
def knock(lua=""): L = LuaRuntime(); L.execute(KN); L.execute(cut("CFG.jbreak = {", "-- THE HATCH IN THE PANTRY")); L.execute(lua); return L
L = knock('CFG.jbreak.heard("F", NOW) go(0.3)'); ok(L.eval('STARTED == "em3000_DestroyWall" and WITH == "1PL" and #LIST == 2 and LIST[1].n == "EM"'), "told: my own wall's event with my half alone, and its list is whole again")
L.execute("EAC.cur = nil go(1)"); ok(L.eval("CFG.jbreak.held == nil and ENDED == nil"), "over by itself: nothing is ended")
L = knock('CFG.jbreak.heard("B", NOW) go(9)'); ok(L.eval('STARTED == "em3000_DestroyWallBack" and ENDED == 1 and EAC.cur == nil and CFG.jbreak.held == nil'), "it does not end: ended by the game's own call after 8 s, control is back")
L = knock('CFG.jbreak.heard("F", NOW) go(0.5) pstat.downed = true go(0.5)'); ok(L.eval("ENDED == 1 and EAC.cur == nil"), "I go down in it: ended at once")
L = knock('FAIL = true CFG.jbreak.heard("F", NOW) go(3)'); ok(L.eval('#LIST == 2 and LIST[1].n == "EM" and CFG.jbreak.held == nil'), "the call throws: the list is whole, nobody is held")
L = knock('EV.call = function(_, w, n) if w:find("findEventSetting") then return { get_field = function() return LO end } end EAC.nxt = TASK end CFG.jbreak.heard("F", NOW) go(4)'); ok(L.eval("EAC.nxt == nil and CFG.jbreak.held == nil"), "it only waits in line: taken out of it, or it would come later")
L = knock('STUCK = true CFG.jbreak.heard("F", NOW) go(12)'); ok(L.eval("ENDED == 5 and CFG.jbreak.held == nil"), "the game will not let go: tried five times and written down")
for why, lua in (("I am down", "pstat.downed = true"), ("a menu", "CFG.menu = { open = true }"), ("a scene", 'CFG.guard.why = function() return "a cutscene" end'), ("a hold", "HELD = true"), ("away from the wall", "state.local_pos.x = 20"),
                 ("my body is taken", "EAC.cur = {}"), ("told too late", "LATE = 1"), ("two halves for a player", "LIST[1] = LIST[2]"), ("I am the host", 'state.role = "host"')):
    L = knock(lua + ' CFG.jbreak.heard("F", NOW - (LATE or 0)) go(1)'); ok(L.eval("STARTED == nil"), "no blow: " + why)
L = knock('state.role = "host" go(0.2) HOOK({ 0, 0, "em3000_DestroyWall" }) go(0.2) S0 = #SENT CFG.jbreak.SPOTS[2].run = { at = NOW, put = true, point_at = NOW, fsm = WALLO.fsm, go = WALLO, name = "w", from = "x" } HOOK({ 0, 0, "em8100_Tremors_PL" }) HOOK({ 0, 0, "em3000_DestroyWallBack" }) go(0.2)')
ok(L.eval('S0 == 0 and #SENT == 1 and SENT[1] == "w|B"'), "the host tells it only when the joiner set the wall off, and which side; his own is his own")
# --- the car
CAR = """pstat = { hp = 1000 } BUSY = nil CFG = { guard = { why = function() return BUSY end } } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
 sdk = { typeof = function(t) return t end, find_type_definition = function() return { get_field = function(_, n) return { get_data = function() return n end } end } end, get_managed_singleton = function() return { call = function(_, _, a, b, f) return RAY(a, b, f) end } end }
 RAY = function(a, b, f) return f == "TerrainCheckCharacter" end HITS = {} PX, PY, PZ = 0.6, 0, 1 PL = {}
 PL.call = function(p, w, a) if w == "get_Transform" then return { call = function(_, k, v) if k == "set_Position" then PX, PY, PZ = v.x, v.y, v.z end end } elseif w == "newFakeDamageInfo" then return a elseif w == "addManualDamage" then HITS[#HITS + 1] = a pstat.hp = pstat.hp - a end return p end
 S = { n = { runovers = 0, runover_held = 0 }, opt = { runover = true, run_damage = 500 }, RUN_SPEED = 2, RUN_W = 1.5, RUN_B = 2.8, RUN_F = 3, RUN_COOL = 1.5, runover_at = -100, car = {}, rs = { phase = "bystander" }, puppet = { placed = { x = 0, y = 0, z = 0 } }, remote = { flags = 0, state = "PlayerDriving", speed = 5 },
   player_pos = function() return PX, PY, PZ, PL end, qinv = function(q) return q end, qrot = function(_, v) return v end, quat_of = function() return {} end, crumb = function() end, clean = function() end, note = function() end, fail = function(e) ERR = tostring(e) end }
 NOW = 0 MPS = 0 function go(s) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 1 / 60 S.puppet.placed.z = S.puppet.placed.z + MPS / 60 S.runover_tick(NOW) S.push_tick(NOW) end end"""
def car(lua): L = LuaRuntime(); L.execute(CAR); L.execute(cut("S.FRIEND_LO, S.FRIEND_HI", "-- The runner's side of the end: tell the other game")); L.execute("PX = 9 go(4) S.puppet.placed.z = 0 PX = 0.6 " + lua); return L
L = car("MPS = 5 PX = 9 go(1) PX, PZ = 0.6, S.puppet.placed.z + 1 go(1)"); ok(L.eval("ERR == nil and #HITS == 1 and HITS[1] > 150 and HITS[1] < 230"), "a friend drives into me at 5 m/s: hurt once, " + str(L.eval("HITS[1]")))
ok(L.eval("PX >= 1.35 and PY == 0"), "and pushed out of its way, to the side I stood on (" + str(round(L.eval("PX"), 2)) + " m)")
L = car("S.remote.speed = 14 MPS = 14 PX = 9 go(1) PX, PZ = 0.6, S.puppet.placed.z + 1 go(0.4)"); ok(L.eval("#HITS == 1 and HITS[1] == 350"), "at full speed: 350 of 1000, no instant death")
L = car("MPS = 5 RAY = function() return false end go(0.5)"); ok(L.eval("#HITS == 1 and PX == 0.6 and S.n.push_stopped_no_floor == 1"), "no floor beside me: hurt, not pushed")
L = car('MPS = 5 RAY = function(a, b, f) return f == "TerrainCheckCharacter" or f == "EffectCheckVision" and b.x > 1.4 end go(0.5)'); ok(L.eval("#HITS == 1 and PX < 1.4 and S.n.push_stopped_wall == 1"), "a wall beside me: I stop in front of it")
L = car("MPS = 5 RAY = function() return nil end go(0.5)"); ok(L.eval("#HITS == 1 and PX == 0.6"), "the rays give no answer: not pushed")
for why, lua in (("it stands", "MPS = 0 S.remote.speed = 0"), ("it rolls slowly", "MPS = 1 S.remote.speed = 1"), ("only my picture of it catches up", "MPS = 6 S.remote.speed = 0.5"), ("only its word says so", "MPS = 0"), ("I sit in it", 'MPS = 5 S.rs.phase = "seated"'),
                 ("I have just got out", 'MPS = 5 S.rs.phase = "out" go(0.1) S.rs.phase = "bystander"'), ("I am down", "MPS = 5 pstat.downed = true"), ("a scene plays", 'MPS = 5 BUSY = "a cutscene"'), ("the box is off", "MPS = 5 S.opt.runover = false")):
    L = car(lua + " go(0.5)"); ok(L.eval("#HITS == 0 and PX == 0.6"), "no hit and no push: " + why)
L = car("pstat.hp = 40 MPS = 5 go(0.4)"); ok(L.eval("pstat.hp") == 1, "the last point of health stays"); L.execute("PX = 0.6 PZ = S.puppet.placed.z + 2 go(3)"); ok(L.eval("pstat.hp") == 1, "and is not taken by the next one")
L = car('S.remote.flags = 32 S.remote.state = "EnemyDriving" MPS = 5 go(0.5)'); ok(L.eval("#HITS == 1 and HITS[1] == 500 and PX > 1.3"), "Jack at the wheel: as before, and he pushes too")
raise SystemExit(1 if bad else 0)
