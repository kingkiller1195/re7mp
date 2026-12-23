# Checks of build 13.54, Mutated Jack after the fall and the wall the house Jack breaks, against a small stand-in of the game: py -3.12 tools/lua_1354_mjack.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua54 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("\nCFG.mjack = {"); body = src[a:src.index("\n-- (13.3, 19 Dec, the owner: \"the body bags", a)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
MOCK = '''T = 100 os.clock = function() return T end say = function() end SENT = {} net_on = function() end net_send = function(_, t) SENT[#SENT + 1] = t end peer_present = function() return true end tracer = { crumb = function() end }
NEXT = 0 function obj(t, f, c) NEXT = NEXT + 1 local o = { a = NEXT, f = f or {}, c = c or {}, refs = 0 }
    function o:get_address() return self.a end function o:add_ref() self.refs = self.refs + 1 end function o:get_field(k) return self.f[k] end function o:set_field(k, v) self.f[k] = v end
    function o:get_type_definition() return { get_full_name = function() return t end } end
    function o:call(k, ...) local h = self.c[k] if type(h) == "function" then return h(self, ...) end return h end return o end
function list(t) return obj("list", {}, { get_Count = #t, get_Item = function(_, i) return t[i + 1] end }) end
function body(x) return obj("go", {}, { get_Transform = function() return obj("xf", {}, { get_Position = function() return { x = x, y = 0, z = 0 } end }) end }) end
function target(o) return obj("app.AI.AITarget", { o = o }, { get_TargetObj = function(s) return s.f.o end, set_TargetObj = function(s, v) s.f.o = v SETS = (SETS or 0) + 1 end }) end
function goal(t, evs, subs, f) f = f or {} f.EvaluationMethod = obj("em", { AllEvaluators = list(evs or {}) }) f.SubGoalUpdater = updater(subs or {}, {}) return obj(t, f, { get_aiTarget = f.at }) end
function updater(b, i) local function side(l) local n = {} for k, g in ipairs(l) do n[k] = obj("node", { Value = g }) end return obj("arb", { Goals = list(n) }) end return obj("up", { Basic = side(b), Interrupt = side(i) }) end
ME, THEM, POINT = body(0), body(4), body(9) player_object = function() return ME end
RANGE, CLIMB, MOVE = target(ME), target(POINT), target(ME)
ATTACK = goal("app.Em8100.Goal.AttackShortStand", { obj("app.AI.CommonEvaluator.CheckRange", { AITarget = RANGE }), obj("app.Em8100.Evaluator.IsTremorsEnd") })
TURN = goal("app.Em8100.Goal.Turn", { obj("app.AI.CommonEvaluator.Angle", { AITarget = CLIMB }) }, {}, { _TargetObj = ME }) WALK = goal("app.Em8100.Goal.MoveToTarget", {}, {}, { at = MOVE })
STAND = goal("app.Em8100.Goal.BattleBaseStand", {}, { TURN, WALK }) STAND.f.SubGoalUpdater.f.Interrupt = updater({}, { ATTACK }).f.Interrupt
AIM = ME think = obj("think", { GoalUpdater = updater({ goal("app.Em8100.Goal.Battle", {}, { STAND }) }, {}), _Mode = 1 }, { get_Target = function() return AIM end, get_BattleDirective = function() return obj("d", { battle = obj("b", { AttackStandDelay = 3.0 }) }) end })
wc = obj("wc", { WeakSetInfoList = list({}) }) END, ATT, DEAD = false, false, false
ac = obj("ac", { MyWeakController = wc, MyThink = think }, { get_IsTremors = false, get_IsTremorsEnd = function() return END end, get_IsAttack = function() return ATT end, get_IsDead = function() return DEAD end, get_IsIdle = true, isPLDead = false, get_IsActionStandDelayEnd = true, get_IsBurnEnd = false })
go = body(7) go.c["getComponent(System.Type)"] = ac
sdk = { typeof = function() end, find_type_definition = function() return {} end } enemy = { roots = { { name = "Em8100", go = go } }, driven = { Em8100 = { go = go } }, remote = { Em8100 = { bank = 10, motion = 40, frame = 50 } }, hit = {} } state = { role = ROLE }
CFG = { jackdo = { hook = function(t, m, f) if t == "app.GameManager" then GM = f end end }, body = { go = THEM }, aim = { pick = {}, status = "on" }, eanim = { recs = {} } }
function run(n) for _ = 1, n do T = T + 0.11 if GM then GM() end CFG.mjack.update(T) end end function said(p) local n = 0 for _, l in ipairs(CFG.mjack.lines) do if l:find(p, 1, true) then n = n + 1 end end return n end'''
def game(role):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(f"ROLE = '{role}'"); L.execute(MOCK); L.execute(body); L.execute("run(3)"); return L
h = game("host"); e = h.eval
ok(e("SETS") is None and e("CFG.mjack.n.goals_seen") == 5, "nobody changed his target: his goals are found, nothing is touched")
h.execute("AIM = THEM run(3)")
ok(e("RANGE.f.o == THEM and MOVE.f.o == THEM and TURN.f._TargetObj == THEM"), "he goes for the joiner: his distance, his way and his turn ask about the joiner")
ok(e("CLIMB.f.o == POINT"), "his climbing point is left alone"); ok(e("THEM.refs") == 1, "the object written without a setter is held")
h.execute("AIM = ME run(3)"); ok(e("RANGE.f.o == ME and TURN.f._TargetObj == ME"), "back to the host: the same")
h.execute("RANGE.f.o = THEM run(25)"); ok(e("RANGE.f.o == ME"), "a goal begun during a quick change is put right within 2 s")
h.execute("AIM = nil run(25) AIM = ME SETS = 0 run(25)"); ok(e("SETS") == 0 and e("CFG.mjack.n.failed") == 0, "no target: nothing done, no error")
h.execute("END = true run(35)"); ok(e("said('stand 3.0 s')") == 1 and e("said('still standing after 3 s')") == 1, "the log: he stands, how long the game wants it, still standing")
h.execute("ATT = true run(80)"); ok(e("said('first standing blow')") == 1 and e("said('still standing')") == 1, "his first blow, and no more of it")
h.execute("DEAD = true run(5)"); ok(e("said('after a blow')") == 1, "beaten, once"); h.execute("END = false DEAD = false ATT = false run(3) END = true run(3)"); ok(e("said('stand 3.0 s')") == 2, "a retry starts it again")
b = game("host"); b.execute("think.f.GoalUpdater = { get_field = function() error('gone') end } run(150)"); ok(b.eval("CFG.mjack.no_follow") is not None and b.eval("CFG.mjack.n.failed") == 0, "goals that cannot be read: given up after 5, the rest goes on")
j = game("client"); j.execute("F = 0 CFG.eanim.recs.Em8100 = { layer = { call = function(_, k) if k == 'get_MotionBankID' then return 10 elseif k == 'get_MotionID' then return 40 end return F end } } CFG.mjack.fell_at = T for _ = 1, 20 do F = F + 6 run(1) end")
ok(j.eval("said('my copy shows 10/40')") == 1 and j.eval("said('STANDS STILL')") == 0, "the joiner: the clip shown is told once"); j.execute("run(30)"); ok(j.eval("said('STANDS STILL on 10/40')") == 1, "a copy that stands still is told once")
i = src.index('answer("app.Em8100.Em8100ActionController", "isPLDead"'); ok("return false" in src[i:i + 120], "a dead host does not end his fight with the joiner")
# 2. the hallway wall Jack breaks
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(x, y): k = src.index(x); return src[k:src.index(y, k)] + "\n"
L.execute('''NOW = 100 os.clock = function() return NOW end tracer = { crumb = function() end } state = { local_pos = { x = 0, z = 0 }, render_pos = { x = 3, z = 4 } } READY = true
function part() local o = { on = true } function o:call(k, v) if k == "get_Enabled" then return self.on end self.on = v end return o end
COL, BODY = part(), part() SOLID = { drawn = true } function SOLID:call(k, v) if k == "getComponent(System.Type)" then return ({ ["via.physics.Colliders"] = COL, ["via.dynamics.RigidBodySet"] = BODY })[v] elseif k == "get_DrawSelf" then return self.drawn end self.drawn = v end
sdk = { typeof = function(t) return t end } function scene_object() return { call = function(_, _, n) return n == "sm9048_BreakWall04A_Props" and READY and SOLID or nil end } end
FLAG = false CFG = { marg = { jobs = {} }, busy = {}, sflags = { vars = { c03_1_JackBreakWall = {} }, value = function() return FLAG end } } LOG = {} BROKEN, BREAKS = false, 0
WALL = { kind = "m", name = "sm9048_BreakWallanim", x = 0, z = 0, seen_at = 0, c = { call = function(_, k) if k:find("setBreak", 1, true) then BROKEN, BREAKS = true, BREAKS + 1 end end } }
P = { n = { other_chapter = 0, not_loaded = 0, settling = 0, already = 0 }, SETTLE_S = 3, MUTE_S = 3, box_on = true, tracked = { WALL }, event = function(t) LOG[#LOG + 1] = t end, read = function() return BROKEN end, find = function() return READY and WALL or nil end }
function jobs() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end function tell(t) return P.apply_one({ kind = "m", id = "w", want = true, ch = "", t = t }, NOW) end''')
L.execute(cut("P.WALL, P.WALL_SOLID", "\n-- (13.50, 23 Dec, the owner: \"jack doesnt break the table\")") + cut("function P.apply_one(e, now)", "\nfunction P.apply_pending")); w = L.eval
ok(w("tell(99.8)") is True, "told: taken"); L.execute("jobs()")
ok(w("BROKEN and BREAKS == 1 and not SOLID.drawn and not COL.on and not BODY.on"), "the wall flies apart and the solid wall is gone: not drawn, no colliders, no rigid body")
ok(w("LOG[1]").find("0.2 s after it was told; the solid wall: opened") > 0, "and the log says so"); L.execute("tell(99.9) jobs()"); ok(w("BREAKS") == 1, "told twice: broken once")
L.execute("LOG = {} NOW = 110 P.wall_look(NOW) jobs()"); ok(w("#LOG") == 0, "looked at again: nothing to do")
L.execute("COL.on, SOLID.drawn = true, true NOW = 120 P.wall_look(NOW) jobs()"); ok(w("#LOG == 1 and not COL.on and not SOLID.drawn"), "a save where the solid wall still stands: opened")
L.execute("BROKEN, SOLID.drawn, COL.on, BODY.on = false, true, true, true NOW = 130 P.wall_look(NOW) jobs()"); ok(w("SOLID.drawn and COL.on"), "not broken: the solid wall stays")
L.execute("CFG.busy.ended_at = 125"); ok(w("tell(119)") is False and w("BREAKS") == 1, "told before a Retry: waits"); L.execute("FLAG = true"); ok(w("tell(119)") is True, "...until he has broken it in this try"); L.execute("jobs()"); ok(w("BREAKS") == 2, "then it breaks")
L.execute("READY = false"); ok(w("tell(129)") is False, "the hallway is not loaded: kept for later")
block = cut("    if not grab and tostring(e.name):match(\"^[Ee]m3000\") then", "    if grab and CFG.eanim then")
sent = lambda name, own, scene: L.eval("function(name, own, sc) local e, grab, enemy = { name = name }, own, { read_scene_jack = function() return sc end } " + block + " return grab end")(name, own, scene)
ok(sent("Em3000_n2", None, "@em3000_DestroyWall_EM:DestroyWall") == "@em3000_DestroyWall_EM:DestroyWall", "Jack coming through the wall is sent"); ok(sent("Em3000", None, "@other_EM:x") is None and sent("Em3000", "CommonKnee_EM:Knee", None) == "CommonKnee_EM:Knee", "other scenes and his own grabs as before")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
