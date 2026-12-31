# 13.179: chapters 5 and 6. The lifts (CFG.intr: presses that overtake each other, a load, a stuck lift, my own cage), the pistol of the last fight (CFG.evbody), Mia in the visions (enemy.vision, CFG.ewpn.vision_harmless)
# and the scripts behind a trigger (GS.trig_look / trig_run). Outside the game, with stand-ins for the engine's objects; the names of types, fields and calls are the dump's.
# Run: py -3.12 tools/lua_13179_ch56.py
import pathlib, re
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
HEAD = '''NOW = 1000 os = { clock = function() return NOW end } SENT, SAID = {}, {}
state = { local_pos = { x = 0, y = 0, z = 0 }, remote = { pos = { x = 74.5, y = 7.9, z = 21.5 } } } PEER = true function peer_present() return PEER end
function net_send(k, t) SENT[#SENT + 1] = k .. ":" .. t end function net_on(k, f) HEARD = f end tracer = { crumb = function() end } pstat = {}
function say(t) SAID[#SAID + 1] = t end function enemy_note(t) SAID[#SAID + 1] = t end
function obj(f, m) return { f = f or {}, get_address = function(s) return tostring(s) end, get_field = function(s, k) return s.f[k] end, set_field = function(s, k, v) s.f[k] = v end, add_ref = function() end, release = function() end,
  call = function(s, k, ...) local fn = (m or {})[k:match("^[%w_]+")] if fn then return fn(s, ...) end end } end
function at(x, y, z, comps, name) local xf = obj({}, { get_Position = function() return { x = x, y = y, z = z } end })
  return obj({}, { get_Transform = function() return xf end, get_Name = function() return name end, get_Update = function() return UPDATE ~= false end, getComponent = function(_, t) return (comps or {})[t] end }) end
SCENE = {} function scene_object() return obj({}, { findComponents = function(_, t) return SCENE[t] or {} end }) end
sdk = { typeof = function(t) return t end, PreHookResult = { CALL_ORIGINAL = 0 }, to_managed_object = function(o) return o end, find_type_definition = function() return { get_method = function(_, m) return m end } end, hook = function(m, f) HOOK = f end }
ME = obj() function player_object() return ME end give = { player_pose = function() return 0, 0, 0 end }
CFG = { mold = { items = function(l) return l end }, marg = { jobs = {} }, busy = { ended_at = 0 }, retry = {}, flow = {}, story = { my_chapter = function() return 6 end, running_here = {} }, guard = { why = function() return GUARD end }, house = { shutter_theirs = no },
  zoe = { heard_press = function() end, played = function() end }, gsync = { state = function(f) return f.f.st end }, tp = { why_not = function() return NOMOVE end, go = function() WENT = (WENT or 0) + 1 end, place = function(_, x, y, z) PUT = { x, y, z } INSIDE = true end } }
function jobs() local l = CFG.marg.jobs CFG.marg.jobs = {} for _, j in ipairs(l) do j() end return #l end'''
def new(*parts):
    L = LuaRuntime(unpack_returned_tuples=True); L.execute(HEAD)
    for p in parts: L.execute(p)
    return L

# ---- the lifts
START = '''X = { n = setmetatable({}, { __index = function() return 0 end }), tracked = {}, pend = {}, sent = {}, last_apply = {}, NEAR_APPLY_M = 50, GAP_S = 2, MUTE_S = 2, MAX_PENDING = 30, MAX_SENT = 40, MAX_PAYLOAD = 175, MSG = 26, FORCE_NEAR_M = 3, NEAR_PART = {}, FORCE_NAMES = {} }
function clean(s) return s end function names_of() return "interactsendfsm" end function dist2d() return 1 end
X.event = function(t) LOG = (LOG or "") .. t .. "\\n" end X.is_cut = function() return false end X.scripted_name = X.is_cut X.soft_name = X.is_cut X.lift_moving = function() return MOVING == true end X.lift_unstick = function() end X.reach = function() end
X.count_of = function(c) return c.f.InteractSuccessCount end'''
BODY = [START, cut("X.BRING_NAMES = {", "-- (13.65, 23 Dec, the owner: \"Elevator door button"), cut("X.LIFT_LOW_M, X.LIFT_HIGH_M", "-- (12.168, 18 Dec, the owner: \"elevator teleports"), 'X.DOOR_NAMES = { "saltmineliftswitch" }',
    cut("X.OWN_PRESS_NAMES = {", "-- (13.37, 22 Dec, the owner: \"if you use"), cut("X.REPEAT_NAMES, X.REPEAT", "-- (13.49, 23 Dec"), cut("X.ONCE_NAMES, X.SAME", "function X.usable"), "X.usable = function() return true end", cut("function X.reusable", "X.LIFT_NAMES = {"),
    cut("X.LIFT_NAMES = {", "-- (13.45) NOT WHILE"), cut("X.LIFT_GAP_S, X.LIFT_PEND_S", "function X.lift_moving"), cut("function X.own_press_name", "-- (12.147, the owner: \"the crows"), cut("function X.tell(", "-- every POLL_S"), cut("function X.on_message", "net_on(X.MSG"),
    cut("function X.apply_one(e, now)", "function X.apply_pending"), '''
DONE, FLOOR = {}, 7.9 FSM = obj({ st = "Stay_B2F" }) INSIDE = true
EL = obj({ ElevatorFsm = FSM, InsideCheckArea = obj({}, { get_GameObject = function() return at(74.6, FLOOR + 1, 21.4) end }) }, { get_IsPlayerInside = function() return INSIDE end, get_GameObject = function() return at(74.6, FLOOR, 21.4) end })
SCENE["app.Elevator"] = { EL }
S2 = "InteractSendFsm<sm1881_ShipElevatorSwitch01A_Push_B2F@75.3,9.3,19.9" P3 = "InteractSendFsm<sm1874_ShipElevatorControlPanel01A_Push_3F@75.2,9.6,20.4" P2 = "InteractSendFsm<sm1874_ShipElevatorControlPanel01A_Push_2F@75.2,9.5,20.4"
function button(key, x, up, z, n) local c c = obj({ InteractSuccessCount = n or 0 }, { successInteract = function() DONE[#DONE + 1] = key:match("Push_(%w+)") c.f.InteractSuccessCount = c.f.InteractSuccessCount + 1 end, get_GameObject = function() return at(x, FLOOR + up, z) end })
  X.tracked[key] = { c = c, key = key, x = x, z = z, count = n or 0 } return c end
B2, B3, B4 = button(S2, 75.3, 1.4, 19.9), button(P3, 75.2, 1.7, 20.4), button(P2, 75.2, 1.6, 20.4)
function hear(key, n) X.on_message("p||" .. n .. "|" .. key, NOW) end
function turn(s) local till = NOW + s while NOW < till do NOW = NOW + 0.5 local i, tried = 1, {} while i <= #X.pend do local e = X.pend[i] local d = false if not tried[e.key] then tried[e.key] = true d = X.apply_one(e, NOW) end if d then table.remove(X.pend, i) else i = i + 1 end end end end
function did() local t = table.concat(DONE, " ") DONE = {} return t end''']
L = new(*BODY); E = L.eval
L.execute("for i = 1, 11 do NOW = NOW + 0.4 hear(S2, i) turn(0.5) end hear(P3, 1) turn(10)")
ok(E("did()") == "B2F 3F", "the 30 Dec tape: the switch pressed 11 times in 10 s and then 3F: called once, then 3F"); ok(E("#X.pend") == 0, "nothing is left waiting")
L.execute("NOW = NOW + 60 MOVING = true hear(S2, 12) hear(P2, 1) hear(P3, 2) turn(5)"); ok(E("#X.pend == 1 and X.pend[1].key == P3"), "while my lift moves: only the newest press waits"); L.execute("MOVING = false turn(5)"); ok(E("did()") == "3F", "and is made when it stands")
L.execute("NOW = NOW + 60 MOVING = true hear(P3, 3) X.tell(P2, X.tracked[P2], 5, NOW) MOVING = false turn(5)"); ok(E("did()") == "" and E("#X.pend") == 0, "my own newer press overtakes theirs")
L.execute("NOW = NOW + 60 B2.f.InteractSuccessCount = 40 B3.f.InteractSuccessCount = 40 hear(S2, 1) turn(5) hear(P3, 1) turn(5)"); ok(E("did()") == "B2F 3F", "I had used the buttons more often than they: still followed")
L.execute("X.tell(P3, X.tracked[P3], 41, NOW) NOW = NOW + 2 hear(P3, 2) turn(3)"); ok(E("did()") == "", "both pressed the same within 5 s: one press"); L.execute("NOW = NOW + 20 hear(P3, 3) turn(3)"); ok(E("did()") == "3F", "22 s later it is a new one")
L.execute("NOW = NOW + 60 MOVING = true hear(P3, 9) turn(1) CFG.busy.ended_at = NOW MOVING = false turn(5)"); ok(E("did()") == "" and "before my last load" in E("LOG"), "pressed before my load: thrown away")
L.execute("NOW = NOW + 60 FSM.f.st = 'InteractTest' hear(P2, 9) turn(3)"); ok(E("did()") == "" and E("#X.pend") == 0, "my lift is stuck (its accident): not pressed"); L.execute("FSM.f.st = 'Stay_3F'")
L.execute("NOW = NOW + 60 INSIDE = false PUT = nil WENT = nil state.remote.pos = { x = 74.5, y = 7.9, z = 21.5 } hear(P3, 10) FLOOR = 20.4 state.remote.pos = { x = 74.5, y = 30, z = 21.5 } turn(4)")
ok(E("did()") == "3F", "I am not in my lift: put in, then pressed"); ok(E("PUT ~= nil and math.abs(PUT[2] - 20.4) < 0.1 and math.abs(PUT[1] - 74.5) < 0.01 and WENT == nil"), "into MY cage, one floor up, on their spot in it; not to them")
L.execute("NOW = NOW + 60 INSIDE = false PUT = nil FLOOR = 7.9 state.remote.pos = nil hear(P3, 11) turn(4)"); ok(E("did() == '3F' and PUT[1] == 74.6 and math.abs(PUT[2] - FLOOR - 0.1) < 0.01"), "their place not known: the middle of the cage, over its floor")
L.execute("NOW = NOW + 60 INSIDE = false PUT = nil NOMOVE = 'you are down' hear(P3, 12) turn(4)"); ok(E("did() == '' and PUT == nil and #X.pend == 1"), "not to be moved just now: waits"); L.execute("NOMOVE = nil turn(4)"); ok(E("did() == '3F' and PUT ~= nil"), "and later")
L.execute("NOW = NOW + 60 INSIDE = true PUT = nil hear(P2, 13) turn(4)"); ok(E("did() == '2F' and PUT == nil"), "in the cage: not moved")
L.execute('''X.tracked, X.lift_last = {}, nil M1 = "InteractSendFsm<sm1874_ShipElevatorControlPanel01A_Push@45.2,2.5,-79.3" M2 = "InteractSendFsm<sm1874_ShipElevatorControlPanel01A_Push@11.0,-38.0,-100.0"''')
ok(E("X.same_lift(M1, M2) and X.same_lift(M1, 'InteractSendFsm<sm1909_SaltMineLiftSwitch01A_Push_1F@46.3,2.5,-75.1') and not X.same_lift(M1, S2)"), "the mine's lift, top and bottom: one lift; not the ship's")
L.execute("button(M2, 11, 1.3, -100)"); ok(E("X.my_panel(M1) ~= nil and X.lift_of(M1) == EL"), "my cage at the bottom, theirs at the top: still found")

# ---- the pistol
L = new('CFG.evbody = { MSG = 74, n = { heard = 0 }, note = function(t) SAID[#SAID + 1] = t end } V = CFG.evbody', cut("V.ALBERT_S = 60", "function V.giant_find()"), 'V.albert_hook() G = { since = 900 } V.giant = G',
    '''GOT = 0 function gun(h, e) return obj({ SetInteractHandler = h }, { get_IsEventMode = function() return e end, setInteract = function(_, p) GOT = GOT + (p == ME and 1 or 100) HOOK({ 0, SCENE["app.InteractWeapon"][2] }) end }) end SCENE["app.InteractWeapon"] = { gun(nil, false), gun(nil, true) }''',
    "function hear() " + re.search(r'if p == "W\|1" then (.*?) return end', src).group(1) + " end"); E = L.eval
L.execute("HOOK({ 0, SCENE['app.InteractWeapon'][1] }) V.albert_step(G, NOW)"); ok(E("#SENT") == 0, "another weapon picked up: nothing"); L.execute("HOOK({ 0, SCENE['app.InteractWeapon'][2] }) V.albert_step(G, NOW) V.albert_step(G, NOW)"); ok(E("#SENT == 1 and SENT[1] == '74:W|1'"), "mine picked up: told once")
L.execute("hear() V.albert_step(G, NOW) jobs()"); ok(E("GOT") == 0, "I have it already: nothing more")
L.execute("SENT = {} G = { since = 1001 } V.giant = G NOW = 1010 V.albert_at = 999 V.albert_step(G, NOW) jobs()"); ok(E("GOT == 0 and V.albert_at == nil"), "a word from before the Retry: dropped")
L.execute("hear() for _ = 1, 5 do NOW = NOW + 1 V.albert_step(G, NOW) end"); ok(E("jobs()") == 0, "my scene has not laid it out yet: waits"); L.execute("SCENE['app.InteractWeapon'][2].f.SetInteractHandler = 1 NOW = NOW + 1 V.albert_step(G, NOW)")
ok(E("jobs()") == 1 and E("GOT") == 1, "then mine is picked up, by my own player"); L.execute("NOW = NOW + 1 V.albert_step(G, NOW)"); ok(E("#SENT == 0 and jobs() == 0"), "and not told back")

# ---- Mia
L = new("enemy = { driven = {}, let_go = function(n) FREED = n end, in_ch4 = function() return true end } CFG.slow = { story = function() return STEP or 20 end }", cut("enemy.vision = { own = nil", "\n----------"), "W = { note = function(t) SAID[#SAID + 1] = t end }", cut("function W.vision_harmless", "-- (12.48, found by the fake-game"),
    "root = { name = 'Em2000', go = obj({}, { get_UpdateSelf = function() return true end, get_DrawSelf = function() return true end }) } e = { alive = true }"); E = L.eval
ok(E("enemy.vision_step(root, e, NOW)") is False, "no scene: the host's, as before"); L.execute("enemy.driven.Em2000 = { go = root.go } CFG.story.running_here = { c04e36_00 = true }")
ok(E("enemy.vision_step(root, e, NOW)") is True and E("FREED == 'Em2000' and enemy.driven.Em2000 == nil"), "the vision's scene runs: my game has her"); L.execute("CFG.story.running_here = {}"); ok(E("enemy.vision_step(root, e, NOW)") is False, "over: the host's again")
L.execute("CFG.story.running_here = { c04e36_00 = true } STEP = 100"); ok(E("enemy.vision_step(root, e, NOW)") is False, "not in another part of the story")
L.execute("HC = obj({ AttackValueGain = 1.0 }) it = { name = 'ChainSaw', go = at(0, 0, 0, { ['app.Collision.HitController'] = HC }) } W.vision_harmless('Em2000', it) W.vision_harmless('Em2000', it)"); ok(E("HC.f.AttackValueGain == 0 and enemy.vision.n.harmless == 1"), "her saw does no damage, written once")

# ---- scripts behind a trigger
L = new("GS = { n = {}, seq = 0, MSG = 40, SCENE_WAIT_S = 60, note = function(t) SAID[#SAID + 1] = t end }", cut("function GS.wake(r)", "-- (13.159) the same for"), cut("function GS.begin(r)", "function GS.begin_if"), cut("GS.TRIG_S = 0.25", "function GS.run_on(name)"),
    '''function machine() local t = obj({ TriggerInSuccessCount = 0, _IsOnColliderSet = true }) local r = { st = "newstate4AA4FA7E", steps = 0, trig = true, tr = t } r.fsm = obj({}, { setExecute = function(_, v) RAN = (RAN or 0) + (v and 1 or 0) end }) r.go = at(0, 0, 0, { ["app.TriggerInAction"] = t }) return r end
KEY, U = "-/900_EVDownEveline_Message", { what = "hears Eveline below", wait_s = 15, in_scene = true } function look() NOW = NOW + 1 GS.trig_look(KEY, r, NOW, true) end function word(to) return { { seq = 1, from = "x", to = to or "fired", at = NOW } } end r = machine()'''); E = L.eval
L.execute("look() look()"); ok(E("#SENT") == 0, "nobody at the trigger: nothing told"); L.execute("r.tr.f.TriggerInSuccessCount = 1 look() look()"); ok(E("#SENT == 1 and SENT[1]") == "40:1|-/900_EVDownEveline_Message|0|newstate4AA4FA7E|fired|0", "my trigger went off: told once")
pat = re.search(r'match\("(\^\(%d\+\)\|\(\[\^\|\]\+\)\|[^"]+)"\)', src[src.index("function GS.receive(payload)"):]).group(1); L.globals().PAT = pat
ok(E("(select(5, SENT[1]:sub(4):match(PAT)))") == "fired", "and the receiver reads it")
L.execute("r = machine() r.tr.f.TriggerInSuccessCount = 1 SENT = {} look() look()"); ok(E("#SENT") == 0, "gone off before a load: no news")
L.execute("r = machine() UPDATE = false l = word() GS.trig_run(KEY, r, l, NOW, U)"); ok(E("RAN == nil and #l == 1"), "its step of the story is not on here yet: waits"); L.execute("UPDATE = true GS.trig_run(KEY, r, l, NOW, U)")
ok(E("RAN == 1 and #l == 0 and r.tr.f._IsOnColliderSet == false"), "then started, and my own trigger is spent"); L.execute("GS.trig_run(KEY, r, word(), NOW, U)"); ok(E("RAN") == 1, "once")
L.execute("r = machine() r.tr.f._IsOnColliderSet = false GS.trig_run(KEY, r, word(), NOW, U)"); ok(E("RAN") == 1, "mine had run already: not again")
L.execute("r = machine() GUARD = 'loading' l = word() GS.trig_run(KEY, r, l, NOW, U)"); ok(E("RAN == 1 and #l == 1"), "loading: waits"); L.execute("GUARD = nil GS.trig_run(KEY, r, l, NOW + 20, U)"); ok(E("RAN == 1 and #l == 0 and not r.ran_on"), "too late for words: left to my own player")
for w in ("210_VideoTV_ON", "900_EVDownEveline_Message", "200_Em3500_Run", "400_Em3500_Move_Pos[234]", "475_Message_Ev2Mia_[01]", "500_B2F_ElevatorEvent", "500_Evelin_On", "40_EvelynVoice1_Mes"): ok(f'pat = "^{w}$", trig = true' in src, w + " has its row")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
