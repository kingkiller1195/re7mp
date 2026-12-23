# Checks of the garage car (build 13.54) against a small stand-in of the game: py -3.12 tools/lua_1354_car.py (needs lupa). The whole module CFG.carsync is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new(text): L.execute(text)
ev = L.eval

new('''CFG = { guard = { why = function() return nil end }, flow = { flows = { [0x9fb77189] = { num = 900 } } }, car = {}, save_json = function() end } state = { role = "join", transport = "tcp" }
enemy = { mode = 3, driven = {}, remote = {}, roots = {} } tracer = { crumb = function() end } SENT = {} HEAR = {} pstat = {} FILES = { MAP = { car_sync = { 1, 2 } } }
function net_send(k, t) SENT[#SENT + 1] = t end function net_on() end function say() end function as_text(v) return v end function peer_present() return true end
re = {} sdk = { find_type_definition = function() end, typeof = function(t) return t end } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } Quaternion = { new = function(w, x, y, z) return { x = x, y = y, z = z, w = w } end }
function typed(name) return { get_full_name = function() return name end } end
function obj(name, f, m) return { f = f or {}, get_type_definition = function() return typed(name) end, get_address = function(s) return s.addr end,
  get_field = function(s, k) return s.f[k] end, set_field = function(s, k, v) s.f[k] = v end,
  call = function(s, k, ...) k = k:match("^[%w_]+") CALLS[#CALLS + 1] = k local fn = (m or {})[k] if fn then return fn(s, ...) end end } end CALLS = {}
function count(what) local n = 0 for _, c in ipairs(CALLS) do if c == what then n = n + 1 end end return n end''')
new(cut("enemy.tl = { off = nil", "\nfunction enemy.tl.clock"))
new(cut("function enemy.tl.sample(e, rt)", "\nfunction enemy.tl.report"))
new(cut("CFG.carsync = {\n    MSG = 19", "\n-- At the start: a cutscene that was being played for the other player"))
new('''S = CFG.carsync WHEEL = {}
function car_new() -- a car whose brain, wheels, Jack and state machine answer
  local wheel = function() return obj("w", {}, { update = function(_, m, r) WHEEL[#WHEEL + 1] = { m, r } end }) end
  local seat = obj("t")
  local act = obj("app.CarInGarage.DrivedByEnemy", { TotalDamage = 0, EnemyTrans = seat, EnemyLocalPos = 1, EnemyLocalRot = 2 })
  HITS = obj("list", {}, { get_Count = function(s) return #s end, get_Item = function(s, i) return s[i + 1] end })
  HP = obj("hp", { Health = 1900 })
  local c = obj("app.CarInGarage", { CurrentAction = act, FrontWheels = wheel(), RearWheels = wheel(), SteeringAngle = 12.4, EngineSoundValue = 6.3, IsEnemyDriving = false, IsDamageReactionEnable = true,
    IsEnemyUnableToResist = false, EnemyDamage = obj("dc", { DamageRecords = HITS, HealthInfo = HP }) }, { getCurrentEnemyResistValue = function() return 500 end })
  act.call = function(_, k) CALLS[#CALLS + 1] = k c.f.IsEnemyUnableToResist = true end
  local x = obj("x", {}, { get_Position = function() return POS end, get_Rotation = function() return { x = 0, y = 0, z = 0, w = 1 } end, set_Position = function(_, p) POS = p end })
  STATE = "WaitPlayerGetInto"
  S.car = { comp = c, xf = x, go = obj("go"), kids = {}, tyres = {}, fsm = obj("fsm", {}, { getCurrentState = function() return STATE end, setCurrentState = function(_, n) STATE = n end }) }
end POS = { x = 0, y = 0, z = 0 } car_new()''')

# 1. the line: read by this build and by one that knows only 14 fields
new('S.claim = { by = "me", state = "EnemyGetInto" } S.local_r = { x = 0, y = 0, z = 0, speed = 5, enemy = true, state = "EnemyGetInto", motion = "Loop" } LINE = S.line(1):sub(6) R = S.parse_line(LINE)')
ok(ev("R.steer") == 12 and ev("R.engine") == 6.3 and ev("R.motion") == "Loop" and ev("R.flags") == 32, "the wheels' angle and the engine's sound go across")
new('O = S.parse_line("1,2,3,0,0,0,1,5.0,0,0,0,32,EnemyGetInto,Loop")')
ok(ev("O.steer") is None and ev("O.motion") == "Loop", "a line of an older build is read as before")

# 2. smooth: 10 m/s, 18 packets a second, each 5 to 45 ms late, one gap of 0.25 s
new('''function drive(role)
  state.role = role S.claim = { by = "peer", state = "PlayerDriving", since = 0, heard = 0 } S.tle, S.tk, S.remote = {}, {}, { flags = 32, engine = 6.3, steer = 12, state = "" } POS = { x = 0, y = 0, z = 0 } WHEEL, CALLS = {}, {}
  S.puppet = { kids = {} } S.rs = { phase = "bystander" }
  local q, t, late = {}, 100, { 5, 45, 12, 30, 8, 22, 40, 6 }
  for i = 0, 80 do local ht = i / 18 if not (ht > 2 and ht < 2.25) then q[#q + 1] = { at = 100 + ht + late[i % 8 + 1] / 1000, p = string.format("T%.3f;#car,0,0,%.3f,0,0,0,1,10.0,0,0,0,32,EnemyGetInto,Loop,12,6.3", 50 + ht, ht * 10) } end end
  lo, hi, last = 9, 0, nil
  while t < 104 do
    t = t + 1 / 60
    while q[1] and q[1].at <= t do local e = table.remove(q, 1) S.on_payload(e.p, t, t) end
    S.place(t)
    if last and t > 100.5 then local d = POS.z - last hi = math.max(hi, d) if not (t > 102 and t < 102.6) then lo = math.min(lo, d) end end
    last = POS.z
  end
end drive("join")''')
print("      steps a frame %.3f to %.3f m (even would be 0.167), %.0f ms behind" % (ev("lo"), ev("hi"), 1000 * ev("S.tk.delay")))
ok(ev("lo") > 0.14 and ev("hi") < 0.45, "an even drive on the joiner, and no jump after the gap")
new('drive("host")')
print('      host: %.3f to %.3f m' % (ev('lo'), ev('hi')))
ok(ev("lo") > 0.14 and ev("hi") < 0.45, "the same on the host when the joiner runs the car")
ok(ev("#WHEEL") > 300 and abs(ev("WHEEL[301][1]") - 0.167) < 0.03 and ev("WHEEL[301][2]") == 12 and ev("WHEEL[302][2]") == 0, "the wheels turn with the way it goes, the front ones steer")
ok(ev("S.car.comp.f.SpeedForEnemyDrive") == 6.3 and ev("S.car.comp.f.SpeedForPlayerDrive") == 0, "the engine sounds as the runner's, Jack's note only")
ok(ev('count("set_LocalPosition")') > 200 and ev("S.puppet.seat ~= nil and S.puppet.seat ~= false"), "Jack is held on his seat")

# 3. my shots at the driving Jack
new('''SENT = {} rec = obj("rec", { DamageInfo = obj("info", { Damage = 300 }, { get_attackOwner = function() return obj("me", {}, { get_Name = function() return "Pl0000" end }) end }) }) rec.addr = 77 HITS[1] = rec
S.look_shots(200) S.look_shots(200.004) S.my_shots(200.01)''')
ok(ev("SENT[1]") == "d|300" and ev("#SENT") == 1, "a hit is told once, though two game phases look")
new('''HITS[1] = nil state.role = "host" S.puppet = nil S.claim = { by = "me" } CALLS = {} S.receive("d|300") S.their_shots(300)''')
ok(ev("S.car.comp.f.CurrentAction.f.TotalDamage") == 300 and ev("HP.f.Health") == 1600 and ev('count("setupDamaged")') == 0, "the runner counts it with its own")
new('''S.receive("d|250") S.car.comp.f.IsDamageReactionEnable = false S.their_shots(301)''')
ok(ev('count("setupDamaged")') == 0, "at the limit, but the game does not let him react yet")
new('S.car.comp.f.IsDamageReactionEnable = true S.their_shots(302) S.their_shots(303) S.receive("d|50") S.their_shots(304)')
ok(ev('count("setupDamaged")') == 1, "then he loses the car, once")

# 4. who runs Jack's own ride, and when the watcher's car becomes the puppet
new('SENT = {} S.claim, S.fight_done, S.cool_until = nil, nil, -100 S.receive("c|EnemyGetInto|1")')
ok(ev("S.claim.by") == "me" and ev("STATE") == "EnemyGetInto" and ev("SENT[1]").startswith("c|EnemyGetInto"), "the joiner's car heard of it first: the host runs it all the same")
new('S.claim = nil car_new() S.receive("c|PlayerGetInto|1")')
ok(ev("S.claim.by") == "peer", "a joiner who got in keeps the car")
new('''state.role = "join" car_new() S.claim = { by = "peer", state = "EnemyGetInto", since = 0, heard = 0 } S.rs = { phase = "bystander" } S.puppet = nil S.remote = { flags = 0, state = "EnemyGetInto" }
S.local_r = { state = "WaitPlayerGetInto", x = 0, y = 0, z = 0 } S.rider_tick(10) S.rider_tick(16) A = S.puppet == nil S.car.comp.f.IsEnemyDriving = true S.rider_tick(16.9) B = S.puppet ~= nil''')
ok(ev("A") and ev("B"), "my car follows from the moment Jack drives, not 8 s after he got in")

# 5. the explosion told by message only; the ghost beside the car; a quick Retry
new('''S.crash_here, S.auto_set, S.blasted = 1, false, 1 CALLS = {} S.finish_rider("exploded", 20) S.ending_tick(21)''')
ok(ev('count("requestSecondExplosion")') == 1 and ev("S.claim") is None, "my car blows up too when only the message came")
new('''S.claim = { by = "peer" } S.rs = { phase = "bystander" } T = { x = 1, y = 0, z = 0 } S.ride_offset(T, 1)''')
ok(ev("T.x") == 1 and not ev("S.body_in_car()"), "somebody beside Jack's car is drawn where they stand")
new('''S.claim = { by = "me" } S.rs = nil S.local_r = { player = true, driver = true, state = "PlayerDriving" } S.flags_of_real = S.flags_of S.flags_of = function() return 64 end T = { x = POS.x, y = POS.y, z = POS.z } S.ride_offset(T, 1) A = T.x ~= POS.x and S.body_in_car()
S.flags_of = function() return 32 end T = { x = POS.x, y = POS.y, z = POS.z } S.ride_offset(T, 1) B = T.x == POS.x S.flags_of = S.flags_of_real''')
ok(ev("A") and ev("B"), "I drive: my passenger is drawn at the other seat; Jack drives: nobody is moved")
# 6. (13.58) the end of a hijack: my car plays the fire itself; when it does not get to the wreck it is set there
new('''function hijack(goes_on) car_new() JACK = obj("Em3000") JACK.addr = 7 S.car.comp.f.Enemy = JACK enemy.driven = { Em3000_n1 = { go = JACK } } enemy.grab_local = nil PROMPT = obj("p", {}, { set_Enabled = function(_, v) ON = v end })
  S.release("test", true) S.claim = { by = "peer", state = "PlayerDriving", since = 0, heard = 0 } S.rs = { phase = "bystander" } S.puppet = { kids = { PROMPT } } S.tk, S.fight_done = {}, nil
  local function line(h, st) S.on_payload(string.format("T%.3f;#car,0,0,0,0,0,0,1,0,0,0,0,0,%s,HalfOpen,0,0", h, st), h, h) end
  line(1, "EnemyHijack") GONE = S.jack_gone() line(2, "WaitEnemyGetOut") A = STATE line(3, "EnemyGetOutAfterHijack") B, PH, OFF, GL = STATE, S.puppet, ON, enemy.grab_local
  if goes_on then STATE = "AfterExplosion" end
  S.finish_rider("exploded", 20) for i = 1, 40 do S.ending_tick(20 + i * 0.5) if not S.claim then break end end end hijack(true)''')
ok(ev("GONE") and ev("A") == "WaitPlayerGetInto" and ev("B") == "EnemyGetOutAfterHijack" and ev("PH") is None and ev("OFF") is not None, "the hijack's end is put on my car, no longer a puppet")
ok(ev("GL.name") == "Em3000_n1" and ev("STATE") == "AfterExplosion" and ev("S.claim") is None and ev("ON") is True, "my Jack does it himself; my car got to the wreck alone; the prompts are given back")
new('hijack(false)')
ok(ev("STATE") == "AfterExplosion" and ev("S.claim") is None and ev('count("breakAll")') >= 1, "my car stayed behind: set to the wreck, the fight ends")
new('S.claim, S.rs, S.cool_until, CFG.busy = nil, nil, 9e9, { busy = "x" } S.update(30, 0.01)')
ok(ev("S.cool_until") == -100, "after a load the next fight can be claimed at once")
print("all good" if not bad else f"{bad} FAILED")
raise SystemExit(bad)
