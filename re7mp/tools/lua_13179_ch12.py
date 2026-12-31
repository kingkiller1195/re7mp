# 13.179, the owner's list, chapters 1 and 2: Jack at the corner, the straight-line scripts, his table for the joiner, the axe without the struggle, the game over's lens, the wall's line, the fridge.
# Outside the game, with stand-ins (field, state and object names from the dump, the level files and the reports of 31 Dec). Run: py -3.12 tools/lua_13179_ch12.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
OBJ = '''NOW = 100 os.clock = function() return NOW end NOTES = {}
function obj(f, m) return { f = f or {}, get_address = function(s) return tostring(s) end, get_field = function(s, k) return s.f[k] end, set_field = function(s, k, v) s.f[k] = v end,
  call = function(s, k, ...) local fn = (m or {})[k:match("^[%w_]+")] if fn then return fn(s, ...) end end } end
sdk = { typeof = function(t) return t end } '''
# --- the corner
C = OBJ + '''GS = { n = {}, m = {}, FOLLOW_S = 5, their_from = {}, BRANCH_S = 120, note = function(t) NOTES[#NOTES + 1] = t end, state = function(f) return f.st end, may = function() return true end, text_step = function() return false end,
  scene_door = function() return false end, put = function(f, s) f.st = s PUT = (PUT or "") .. s .. " " return true end, WAITS = { ["200_Jack_Start_StayCornerOfPassage"] = "Move" }, begin = function(r) BEGUN = (BEGUN or 0) + 1 end }
''' + cut("GS.CORNER, GS.CORNER_S", "function GS.run_on(") + cut("function GS.branch_follow(", "function GS.serve(") + '''
R = { name = GS.CORNER, fsm = { st = "Move" } } Q = { { from = "Move", to = "ActiveOn", at = NOW }, { from = "ActiveOn", to = "StateEnd", at = NOW } }
function serve() return GS.corner("-/" .. GS.CORNER, R, Q, NOW) end
function branch(name, from, st, to) GS.their_from.k = { [from] = { to = to, at = NOW } } PUT = nil local r = { name = name, fsm = { st = st } } return GS.branch_follow("k", r, from, st, NOW) end '''
def corner(): L = LuaRuntime(); L.execute(C); return L
L = corner(); L.execute("A = serve()")
ok(L.eval('A == true and PUT == "Move " and BEGUN == 1 and #Q == 2'), "set off by the joiner: mine runs from Move, the step that takes him to the corner")
L.execute('NOW = NOW + 1 A = serve()'); ok(L.eval('A == false and PUT == "Move " and #Q == 2'), "it is under way: not begun again by the steps that follow")
L.execute('R.fsm.st = "ActiveOn" serve()'); ok(L.eval('PUT == "Move " and #Q == 0 and R.corner_at == nil'), "it goes on alone: nothing more is set")
L = corner(); L.execute("serve() NOW = NOW + 4.1 serve() NOW = NOW + 1 serve()"); ok(L.eval('PUT == "Move ActiveOn " and BEGUN == 1 and #Q == 0'), "it does not move in 4 s: he is switched on the old way, once")
for st in ("ActiveOn", "ThinkSet", "StateEnd"):
    L = corner(); L.execute(f'R.fsm.st = "{st}" serve()'); ok(L.eval("PUT == nil and BEGUN == nil and #Q == 0"), f"mine is in {st}: left alone")
ok("if nm == GS.CORNER and #list > 0 then return GS.corner(key, r, list, now) end" in src and src.index("return GS.corner(key") < src.index("local ron = GS.run_on(nm)\n    if ron"), "asked before every other rule")
# --- straight lines
for name, a, st, to in (("200_JackWallBreak", "CheckDiscoverFlag", "JackAppear", "CheckFlag"), ("200_JackWallBreak", "CheckDiscoverFlag", "ActiveOff", "JackMove"), ("200_Jack_WallBreak_Ch3_2", "CheckDiscoverFlag", "WallBreak", "CheckFlag"),
                        ("900_DaveDead_ADE_Event_Obj", "ActivateOff", "JackMove", "Event"), ("400_Jack_ActiveOffAIOff_EhtanUnderFloorIn", "FlagTest", "EmThinkSet", "StateEnd"), ("100_FlashBack01_StartEffect", "newstateCC530D30", "newstateFC9A521F", "StateEnd")):
    ok(corner().eval(f'branch("{name}", "{a}", "{st}", "{to}") == false and PUT == nil'), f"{name}: {st} is not taken back to {to}")
ok(corner().eval('branch("50_JackEncounter", "State00", "newstateB894F94C", "newstateF17B18DE") == true and PUT') == "newstateF17B18DE ", "a real fork still follows the one who was first")
# --- the table
T = OBJ + '''CFG = { eanim = {}, door = { get = function(o, w, ...) if o == nil then return nil end return o:call(w, ...) end }, gsync = { child = function(go, n) CHILD = n return go.kid end } }
JF = {} function part(name, has, kid) local g g = obj({}, { getComponent = function(_, t) return has and t == "via.motion.MotionJackFsm" and JF or nil end }) g.name = name
  if kid then g.kid = obj({}, { get_GameObject = function() return kid end }) end return g end
SC = {} function scene_object() return obj({}, { findGameObject = function(_, n) return SC[n] end }) end
''' + cut("function CFG.eanim.grab_half(", "function CFG.eanim.grab_stop(") + '''
IN = part("em3000_DestroyTable_EM", true) SC.em3000_DestroyTable_EM = part("em3000_DestroyTable_EM", false, IN) SC.em3000_DestroyWall_EM = part("em3000_DestroyWall_EM", true) SC.em3000_Bare_EM = part("x", false) '''
L = LuaRuntime(); L.execute(T)
ok(L.eval('(function() local h = CFG.eanim.grab_half({}, nil, "@em3000_DestroyTable_EM") return h ~= nil and h.go == IN and h.f == JF end)()'), "the table: his move is found on the inner object of the two")
ok(L.eval('(function() CHILD = nil local h = CFG.eanim.grab_half({}, nil, "@em3000_DestroyWall_EM") return h.go == SC.em3000_DestroyWall_EM and CHILD == nil end)()'), "the wall: as before, nobody looks further")
ok(L.eval('CFG.eanim.grab_half({}, nil, "@em3000_Bare_EM") == nil and CFG.eanim.grab_half({}, nil, "@em3000_Gone_EM") == nil'), "nothing inside, or not in the level: nothing")
# --- the axe
A = OBJ + '''tracer = { crumb = function() end } CFG = { eanim = { SET_STATE = "setCurrentState(System.String, x)" } } H = { bump = function(k) N = (N or 0) + 1 end, note = function(t) NOTES[#NOTES + 1] = t end, THROW = {} } enemy = {}
function body(name) local b = { half = name, st = "RushStart" } b.f = obj({}, { setCurrentState = function(_, s) b.st = s end }) local from = obj({}, { get_Name = function() return b.half end, getComponent = function() return b.f end })
  local l = obj({}, { get_Jacked = function() return b.half ~= nil end, get_JackFrom = function() return from end }) b.go = obj({}, { getComponent = function() return obj({}, { getLayer = function() return l end }) end }) return b end
MIA, ME = body("Chapter1Battle2_KnifeRush_EM"), body("Chapter1Battle2_KnifeRush_PL") function player_object() return ME.go end
enemy.read_grab = function() return MIA.half and MIA.half .. ":" .. MIA.st end K = { go = MIA.go, mine_at = NOW - 0.2 }
''' + cut("function H.kill_jump(", "function H.throw_feet()")
L = LuaRuntime(); L.execute(A + "H.kill_jump(K, NOW)"); ok(L.eval('MIA.st == "RushFinishAxe" and ME.st == "RushFinishAxe" and K.jumped == true and N == 1'), "she has me in her rush: both halves go straight to the blow")
L = LuaRuntime(); L.execute(A + "ME.half = nil H.kill_jump(K, NOW)"); ok(L.eval('MIA.st == "RushStart" and K.jumped == nil'), "my half is not on yet: neither is moved, asked again")
L = LuaRuntime(); L.execute(A + 'ME.half = "something_PL" H.kill_jump(K, NOW)'); ok(L.eval('MIA.st == "RushStart" and ME.st == "RushStart" and K.jumped == nil'), "my body is in another move: left alone")
L = LuaRuntime(); L.execute(A + 'MIA.st = "RushFinishAxe" H.kill_jump(K, NOW)'); ok(L.eval('ME.st == "RushStart" and K.jumped == nil'), "she is in it already: nothing")
ok("if not K.jumped and not T.no_jump then H.kill_jump(K, now) end" in src, "once, and it can be switched off")
# --- the lens
E = OBJ + '''D = obj({ Enabled = true, BlendRate = 0.8, FocusDistance = -0.01 }) pstat = { hp = 1000 } SCENE = false H = { note = function(t) NOTES[#NOTES + 1] = t end }
DOF = obj({ GameOverControlData = D }) CAMGO = obj({}, { getComponent = function(_, t) return t == "app.DOFController" and DOF or nil end }) sdk.get_primary_camera = function() return obj({}, { get_GameObject = function() return CAMGO end }) end
CFG = { busy = { ended_at = 98 }, dw = {}, guard = { cutscene = function() return SCENE end } }
''' + cut("H.LEFT_LENS = {", "H.PETE_JUMP = {") + " function go(s) local t = NOW + s while NOW < t do NOW = NOW + 0.1 H.lens_left(NOW) end end "
def lens(pre): L = LuaRuntime(); L.execute(E + pre); return L
ok(lens("go(0.55) A = D.f.BlendRate go(1)").eval("A == 0.8 and D.f.BlendRate == 0 and #NOTES == 1"), "left over after the load: seen twice, then taken off as the game's own reset does")
for why, pre in (("its share is 0", "D.f.BlendRate = 0"), ("the slot is off", "D.f.Enabled = false"), ("loading", "CFG.busy.busy = true"), ("I am down", "pstat.downed = true"), ("I am dead", "CFG.dw.dead = true"), ("no health", "pstat.hp = 0"), ("a scene plays", "SCENE = true"), ("long after a load", "CFG.busy.ended_at = 1")):
    ok(lens(pre + " W = D.f.BlendRate go(3)").eval("D.f.BlendRate == W and #NOTES == 0"), "not touched: " + why)
ok(lens("CFG.busy.ended_at = nil H.lens = { at = NOW } go(3)").eval("D.f.BlendRate == 0"), "after Mia's throw it is looked at without a load too")
# --- the wall's line
W = OBJ + '''CFG = { jackdo = { flag = function() return false end } } JK = obj({}, { get_Transform = function(s) return s end, get_Position = function() return { x = 20, y = 0, z = 3 } end, get_Update = function() return true end, get_DrawSelf = function() return true end })
enemy = { roots = { { name = "Em3000_n1", go = JK } }, read_grab = function() return nil end } state = { role = "host", render_pos = { x = 13.4, z = 13 } } K = { n = {}, SPOTS = { {}, { flag = "f", busy = {} } }, note = function(t) NOTES[#NOTES + 1] = t end, jack = function() end }
''' + cut("function K.told(", "function K.report()")
L = LuaRuntime(); L.execute(W + 'function T(...) local q = {} for _, s in ipairs({ ... }) do q[#q + 1] = { to = s, at = NOW } end return K.told(q, NOW) end A = T("CheckFlag", "StateEnd") B = #NOTES C = T("JackActiveOff") T("JackMove")')
ok(L.eval('A == false and B == 0 and C == false and #NOTES == 1 and NOTES[1]:find("Em3000_n1 at 20.0, 0.0, 3.0", 1, true) ~= nil'), "the joiner's wall script worked and mine did not begin: written down once, with where Jack is")
ok('waits ~= "InteractTest_Open1st" and P.swing_logic(r) and 0.1 or P.SWING_S' in src, "the fridge's door goes at once, but not in its first opening")
raise SystemExit(1 if bad else 0)
