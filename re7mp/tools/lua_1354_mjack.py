# Checks of build 13.54, Mutated Jack after the fall, against a small stand-in of the game: py -3.12 tools/lua_1354_mjack.py (needs lupa). The functions are cut out of the real script.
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
ok(e("SETS") is None, "nobody changed his target: nothing is touched")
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
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
