# (13.22) the chainsaw Jack fight: the host's death, who he goes for, an aim with an empty hand. The real script text: py -3.12 tools/lua_1322.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# 1. the host's game over
def death(role, kind, wipe="true", downed="false", mode=4):
    L = LuaRuntime(); L.execute(f'''KILLED = 0 CFG = {{}} state = {{ role = "{role}" }} pstat = {{ downed = {downed}, bleed = {{ on = true }} }} chat_add = function() end say = chat_add
RE7 = {{ kill_local_player = function() KILLED = KILLED + 1 return true end }}
death = {{ mode = {mode}, exec_wipe = {wipe}, received = 0, exec_skipped = 0, exec_received = 0, suppress_until = -1 }}''')
    L.execute(cut("local function apply_remote_death(", "\nnet_on(DEATH_MSG").replace("local function", "function", 1)); L.execute(f'apply_remote_death("P", "{kind}")'); return L.eval("KILLED")
ok(death("client", "died") == 1, "the host died without a finishing move: the joiner's game restarts too")
ok(death("client", "died", mode=3) == 1, "the same in the spectating mode")
ok(death("client", "exec") == 1, "a finishing move, as before")
ok(death("host", "died") == 0, "the joiner's own plain death does not end the host's game")
ok(death("client", "died", wipe="false") == 0, "with the box off nothing happens")
ok(death("client", "died", wipe="false", downed="true") == 1, "with the box off a joiner who is down still goes, as before")
# 2. chainsaw Jack
L = LuaRuntime(); L.execute('''HOOKS = {} sdk = { PreHookResult = { CALL_ORIGINAL = 0 }, to_int64 = function(v) return v end, to_ptr = function(v) return v end,
 find_type_definition = function(t) return { get_method = function(_, m) return not (MISSING and t:find(MISSING)) and t .. "." .. m or nil end } end, hook = function(m, a, b) HOOKS[m] = b end }
local function obj(a) return { get_address = function() return a end } end
ME, THEM, PILLAR = obj(1), obj(2), obj(3) TARGET, REASON, GRAB = ME, 0, nil
think = { call = function(_, m) if m == "get_Target" then return TARGET end return REASON end }
CFG = { marg = { jobs = setmetatable({}, { __newindex = function(_, _, f) f() end }) }, tgt = { think_of = function() return think end }, stage = { host_last = {} }, jackdo = { core_open = false } } enemy = { read_grab = function() return GRAB end }
A = { pick = {}, forced = {}, note = function(t) NOTE = t end, target_go = function() return THEM end } player_object = function() return ME end R = { name = "Em8000" } PK = { who = "me", addr = 7 } A.pick.Em8000 = PK''')
L.execute(cut("A.cj = {", "-- an enemy that went for the stand-in is given back")); why = lambda t: L.eval(f"A.cj.why_me(R, PK, {t})")
ok(why(100) is None and L.eval("A.cj.ready"), "on his feet, nothing going on: he may go for the joiner")
q = 'HOOKS["app.Em8000.Goal.Em8000ModeBase.isTargetPlayer"]'; g = 'HOOKS["app.Em8000.Goal.Scissors.Em8000ScissorsGrappleCuttingHead.precondition"]'
L.execute('A.cj.name = "Em8000"'); ok(L.eval(q + "(0)") == 0 and L.eval(g + "(1)") == 1, "while he goes for the host the game's own answers stand")
L.execute('PK.who = "them" A.forced[7] = true TARGET = THEM'); ok(L.eval(q + "(0)") == 1 and L.eval(g + "(1)") == 0, "on the stand-in: it counts as a player, and no grab is begun")
for code, undo, what in (('CFG.stage.host_last.Em8000 = "32FinalKneeDownEm8000KneeDownLoop"', 'CFG.stage.host_last.Em8000 = "Idle"', "on his knees"), ("CFG.jackdo.core_open = true", "CFG.jackdo.core_open = false", "the core is open"),
    ('GRAB = "x"', "GRAB = nil", "in a grab"), ('CFG.stage.host_last.Em8000 = "32FinalDeadDeadScissorsEnd"', 'CFG.stage.host_last.Em8000 = "Idle"', "dying")):
    L.execute(code); a = why(200); L.execute(undo); b, c = why(202), why(204); ok(a == what and b is not None and c is None, f"the host's: {what}, and 3 s after")
L.execute("TARGET, REASON = ME, 5"); ok(why(300) == "the host hurt him" and why(301) is not None, "the game turned him on the host for a hit: he stays"); L.execute("REASON = 0 PK.who = 'me'"); ok(why(307) is None, "until 6 s later")
L.execute("TARGET = PILLAR"); why(310); ok(L.eval("PK.cj_target") == "other", "a target of the game's own is seen as such")
L.execute("A.cj.on = false"); ok(why(320) == "switched off", "switched off: as in 12.130")
L.execute('A.cj.on, A.cj.hooked, A.cj.ready, MISSING = true, false, nil, "GrappleFinish"'); ok(why(330) == "his questions cannot be answered", "a grab that cannot be refused: he stays on the host")
# 3. an aim with an empty hand
L = LuaRuntime(); L.execute('''HAND, ACT, CALLS, IDS_OK = nil, 41, 0, true
local function f(n, v) return { is_static = function() return true end, get_name = function() return n end, get_data = function() return v end } end
sdk = { typeof = function(t) return t end, find_type_definition = function(t) return { get_fields = function() return { f("MeleeAimIdle", 41), f("MeleeReadyIdle", 30) } end, get_field = function() return f("Right", 0) end } end }
local function wep(t, id) return { id = id, get_type_definition = function() return { get_full_name = function() return t end } end, call = function() return id end } end
local function item(id, w, gun) return { id = id, item = { call = function(_, m) if m == "get_weapon" then return w end return gun end } } end
BAG = { item("RemedyM", wep("app.WeaponItem", 9), false), item("Handgun_G17", wep("app.WeaponGun", 5), true), item("Knife", wep("app.Weapon", 2), false) } inventory_items = function() return BAG end
local eq = { call = function(_, m, a) if m == "get_equipWeaponRight" then return HAND end CALLS = CALLS + 1 if IDS_OK or m:find("app.Weapon,") then HAND = a end end }
P = { call = function(_, _, t) return t == "app.EquipManager" and eq or { call = function() return ACT end } end } player_object = function() return P end
DOWN, CFG, tracer, say = false, { marg = { jobs = setmetatable({}, { __newindex = function(_, _, f) f() end }) }, stuck = { i_am_down = function() return DOWN end } }, { crumb = function() end }, function() end''')
L.execute(cut("CFG.aimfix = {", "-- (12.154, the owner: \"The arm interaction")); L.execute("function run(a, b) for t = a, b, 0.5 do CFG.aimfix.update(t) end end")
L.execute("ACT = 30 run(1, 10)"); ok(L.eval("CALLS") == 0, "an empty hand that is not aiming is left alone")
L.execute("ACT = 41 run(11, 11.5)"); ok(L.eval("CALLS") == 0, "not at once"); L.execute("run(12, 13)"); ok(L.eval("HAND") == 2 and L.eval("CALLS") == 1, "stuck in the aim: the knife is put in the hand, once")
ok(L.eval("CFG.aimfix.n.freed") == 1 and L.eval("CFG.aimfix.n.errors") == 0, "and it is written down as over")
L.execute("HAND, IDS_OK = nil, false run(20, 24)"); ok(L.eval("HAND ~= nil"), "the number not taken: the weapon itself is handed over")
L.execute("HAND, BAG = nil, {} run(30, 90)"); ok(L.eval("CFG.aimfix.n.failed") == 5 and L.eval("CFG.aimfix.on"), "no weapon in the bag: five tries, then quiet")
L.execute("BAG = nil DOWN = true CFG.aimfix.tries = 0 run(91, 99)"); ok(L.eval("CFG.aimfix.n.errors") == 0, "nothing is done while down")
sys.exit(bad)
