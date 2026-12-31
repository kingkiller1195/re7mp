# 13.179: the seat beside the driver in the garage fight, for who says yes (CFG.carride). Outside the game, with stand-ins for the engine's objects; the car, the seat and the spectator's hiding are the script's own code.
# Run: py -3.12 tools/lua_13179_car.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
HEAD = '''NOW = 100 os = { clock = function() return NOW end, time = function() return 0 end }
KEYS, SENT, SAID, TEXT, SKIP, WALLS = {}, {}, {}, {}, 1, {}
HUB = { Y = 0x59, N = 0x4E, SPACE = 0x20 }
state = { role = "join", transport = "tcp", remote_name = "Bob", remote = { pos = { x = 0.33, y = 1.17, z = -0.13 } } }
enemy = { mode = 3, driven = {}, remote = {}, roots = {} } tracer = { crumb = function() end } pstat = { hp = 1000 }
FILES = { MAP = { car_sync = { 1, 2 } } } items = { copy_over = function() end }
function net_send(k, t) SENT[#SENT + 1] = k .. ":" .. t end function net_on(k, f) if k == 103 then HEARD = f end end
function say(t) SAID[#SAID + 1] = t end function as_text(v) return v end PEER = true function peer_present() return PEER end
re = {} reframework = { is_key_down = function(_, k) return KEYS[k] == true end, is_drawing_ui = function() return UI == true end }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } Quaternion = { new = function(w, x, y, z) return { x = x, y = y, z = z, w = w } end }
function obj(f, m) return { f = f or {}, get_type_definition = function() return { get_full_name = function() return "t" end } end, get_address = function(s) return tostring(s) end, get_field = function(s, k) return s.f[k] end,
  set_field = function(s, k, v) s.f[k] = v end, call = function(s, k, ...) local fn = (m or {})[k:match("^[%w_]+")] if fn then return fn(s, ...) end end } end
local function static(v) return { get_field = function(_, n) return { get_data = function() return n end } end } end
CAM = { x = 0, y = 1.6, z = 3 } CAM_XF = obj({}, { get_Position = function() return CAM end, set_Position = function(_, p) if not CAM_STUCK then CAM = p end end })
OPERATABLE = {} GRAV, BITS, DRAWN, HELD = true, 0, true, false
menu = obj({}, { setPlayerOperatableFlag = function(_, on, key) if LOCK_THROWS then error("x") end OPERATABLE[key] = on end })
rays = obj({}, { castRay = function(_, a, b, f) if f == "TerrainCheckCharacter" then return a.y >= 0 and b.y <= 0 and not NOFLOOR end return WALLS[f] ~= nil and WALLS[f](a, b) or false end })
sdk = { find_type_definition = function() return static() end, typeof = function(t) return t end, get_managed_singleton = function(n) return n == "app.MenuManager" and menu or rays end,
  get_primary_camera = function() return obj({}, { get_GameObject = function() return obj({}, { get_Transform = function() return CAM_XF end }) end }) end }
ME = { x = 3, y = 0, z = 0 } function new_player()
  local xf = obj({}, { get_Rotation = function() return { x = 0, y = 0, z = 0, w = 1 } end, set_Position = function(_, p) ME = p end })
  local parts = { ["app.MovementController"] = obj({}, { get_IsUseGravity = function() return GRAV end, set_IsUseGravity = function(_, v) GRAV = v end, warp = function(_, p) ME = p end }),
    ["via.physics.RequestSetCollider"] = obj({}, { get_DisableLayerBits = function() return BITS end, set_DisableLayerBits = function(_, v) BITS = v end }),
    ["app.PlayerOrder"] = obj({}, { get_isPlayerNoneOperatable = function() return HELD end, switchPlayerOperatable = function() HELD = false end }), ["via.render.Mesh"] = obj() }
  PLAYER = obj({}, { get_Transform = function() return xf end, getComponent = function(_, t) return parts[t] end, get_DrawSelf = function() return DRAWN end, set_DrawSelf = function(_, v) DRAWN = v end }) end
new_player() function player_object() return PLAYER end give = { player_pose = function() return ME.x, ME.y, ME.z end } H = { address_of = function(o) return o:get_address() end }
CFG = { guard = { why = function() return GUARD end, cutscene = function() return SCENE == true end }, busy = {}, flow = { flows = { [0x9fb77189] = { num = 900 } } }, save_json = function() end, DEFAULT_NAME = "Friend",
  jack = { s = {}, mine = function() return MINE == true end }, mp = { lobby4 = function() return FOUR == true end }, tvask = {}, vsync = {}, cutskip = { ask = true },
  tapejoin = { KEY_YES = 0x59, KEY_NO = 0x4E, quiet = function() return not (CFG.busy.busy or CFG.menu and CFG.menu.open or pstat.downed) end, mid_text = function(t) TEXT[#TEXT + 1] = t end },
  ask = { take = function(id) local v = PAD PAD = nil return v end },
  tp = { AFTER_LOAD_S = 2, place = function(p, x, y, z) CFG.tp.wrote_at = NOW ME = { x = x, y = y, z = z } PLACED = (PLACED or 0) + 1 end },
  dw = { PRESS_BIT = 32, remote_dead = function() return false end, ghost = { WALK_S = 0.5, MAX_OBJECTS = 400, at = -10, off = {}, count = 0, n = { switched_off = 0, switched_on = 0, dropped = 0, errors = 0 } } } }'''
MORE = '''S, R = CFG.carsync, CFG.carride
function car_new(st) local C = { st = st, pos = { x = 0, y = 0, z = 0 } }
  C.fsm = obj({}, { getCurrentState = function() return C.st end, hasState = function() return true end, setCurrentState = function(_, n) C.st = n end })
  C.motion = obj({}, { getCurrentState = function() return "Loop" end })
  COLL = obj({}, { get_Enabled = function() return COLL_ON ~= false end, set_Enabled = function(_, v) COLL_ON = v end })
  C.go = obj({}, { get_UpdateSelf = function() return true end, get_Name = function() return "sm9104" end, getComponent = function() return COLL end })
  C.xf = obj({}, { get_Position = function() return C.pos end, get_Rotation = function() return { x = 0, y = 0, z = 0, w = 1 } end, set_Position = function(_, p) C.pos = p end })
  C.kids, C.tyres, C.comp = { GetInto = obj() }, {}, obj({ IsEnemyDriving = false }) return C end
S.find = function() return S.car end S.flags_tick = function() end S.recheck = function() return false end S.car = car_new("WaitPlayerGetInto")
T, X, ST, FL, QY, QW, TALK = 0, 0, "PlayerDriving", 64, 0, 1, true
function line() T = T + 0.05 S.on_payload(string.format("T%.3f;#car,%.3f,0,0,0,%.4f,0,%.4f,5.0,0,0,0,%d,%s,Loop,0,0.0,-", T, X, QY, QW, FL, ST), NOW, NOW) end
function dw_tick() if (next(CFG.dw.ghost.off) ~= nil or CFG.dw.ghost.press_off or CFG.dw.ghost.floating) and not R.seat then CFG.dw.show_body() end end -- (as CFG.dw.tick has it)
function go(s, v) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 0.05 X = X + (v or 0) * 0.05 if TALK then line() end dw_tick() R.frame(NOW) R.draw(NOW) S.frame(NOW, 0.05) S.tick_render() end end
function press(k) KEYS[k] = nil go(0.1) KEYS[k] = true go(0.1) KEYS[k] = nil go(0.1) end
function ride(st) S.receive("c|PlayerGetInto|1") ST, FL = "PlayerGetInto", 0 go(1) ST, FL = st or "PlayerDriving", 64 go(1) press(HUB.Y) go(0.5) end
function clean() return R.seat == nil and not R.locked and OPERATABLE.re7mp_car ~= false and GRAV == true and BITS == 0 and DRAWN == true and next(CFG.dw.ghost.off) == nil end
function beside() local p = S.car.pos return math.abs(math.abs(ME.x - p.x) - 1.75) < 0.05 or math.abs(ME.z - p.z) > 3 end'''
def new(patch=""):
    L = LuaRuntime(); L.execute(HEAD)
    L.execute(cut("function CFG.dw.ghost_each(player, fn)", "\nfunction CFG.dw.ghost_install()"))
    L.execute(cut("function CFG.dw.cam_xf()", "\nfunction CFG.dw.cam_begin"))
    L.execute(cut("enemy.tl = { off = nil", "\nfunction enemy.tl.clock")); L.execute(cut("function enemy.tl.sample(e, rt)", "\nfunction enemy.tl.report"))
    L.execute(cut("CFG.carsync = {\n    MSG = 19", "\n-- At the start: a cutscene that was being played for the other player")); L.execute(MORE); L.execute(patch); return L
def sent(L, t): return any(v.startswith(t) for v in L.eval("SENT").values())

L = new("S.receive('c|PlayerGetInto|1') ST, FL = 'PlayerGetInto', 0 go(3)")
ok(L.eval("R.q == nil and R.n.asked == 0"), "they only got in: no question yet")
L.execute("ST = 'PlayerStartEngine' go(0.5)")
ok(L.eval("R.q ~= nil and TEXT[#TEXT]:find('Bob starts the car. Get in too?', 1, true) ~= nil"), "they start it: " + L.eval("TEXT[#TEXT]"))
L.execute("ST, FL = 'PlayerDriving', 64 go(15)")
ok(L.eval("R.seat == nil and R.q == nil and R.n.late == 1 and R.n.sat == 0 and ME.x == 3 and GRAV and OPERATABLE.re7mp_car == nil and R.n.asked == 1"), "no answer: never a yes, nothing touched, not asked again")
L = new("KEYS[HUB.Y] = true ride_ = 1 S.receive('c|PlayerGetInto|1') ST = 'PlayerDriving' go(3)"); ok(L.eval("R.seat == nil and R.q ~= nil"), "Y was already down when the question came: no answer")
L.execute("press(HUB.N) go(1)"); ok(L.eval("R.seat == nil and R.q == nil and R.n.no == 1 and S.puppet ~= nil and S.rs.phase == 'bystander'") and sent(L, "103:n"), "N: on foot, the car follows as before")
L = new("PLACED = 0 ride()")
ok(L.eval("R.seat ~= nil and OPERATABLE.re7mp_car == false and GRAV == false and BITS == 32 and DRAWN == false and PLACED == 0") and sent(L, "103:i"), "Y: seated, controls off, body hidden, weightless, does not push; the driver is told")
ok(L.eval("math.abs(CAM.x - S.car.pos.x + 0.33) < 0.01 and math.abs(CAM.y - 1.17) < 0.01 and math.abs(ME.x - S.car.pos.x + 0.33) < 0.1 and math.abs(ME.y) < 0.05"), "the eye on the passenger's side, the body on the ground under it")
L.execute("go(3, 6)"); ok(L.eval("S.car.pos.x > 15 and math.abs(CAM.x - S.car.pos.x + 0.33) < 0.01 and math.abs(ME.x - S.car.pos.x) < 1 and (S.n.runovers or 0) == 0 and (S.n.push_steps or 0) == 0"), "18 m at 6 m/s: the camera is where the car is drawn; it does not run me over")
L.execute("QY, QW = math.sin(math.pi / 4), math.cos(math.pi / 4) go(1)"); ok(L.eval("math.abs(CAM.z - 0.33) < 0.02"), "the car turns a quarter: the seat goes round with it")
ok(L.eval("S.puppet ~= nil and S.car.st == 'WaitPlayerGetInto'"), "my car's own machine was never told of me")
L.execute("press(HUB.SPACE) go(1)"); ok(L.eval("clean() and R.n.out_held == 1 and S.puppet ~= nil and S.dist3(ME.x, 0, ME.z, S.car.pos.x, 0, S.car.pos.z) > 1.6 and S.dist3(ME.x, 0, ME.z, S.car.pos.x, 0, S.car.pos.z) < 4"), "Space: beside the car, everything back, the car goes on following: " + L.eval("R.lines[#R.lines - 1]"))
ok(L.eval("R.out('again') == false") and sent(L, "103:o"), "undone twice: nothing"); L.execute("go(5)"); ok(L.eval("R.n.asked == 1"), "not asked again for the same drive")
L = new("ride() PAD = false go(0.2)"); ok(L.eval("clean()"), "B held: out")
for st in ("EnemyGetPlayerOut", "PlayerGetOut", "WaitPlayerGetInto", "EnemyCrashEvent", "EnemyGetOutAfterHijack", "AfterExplosion", "SomethingNew"):
    L = new("ride() ST, FL = '%s', 0 go(1.5)" % st); ok(L.eval("clean() and R.n.outs == 1 and beside()"), "their car: %s: out, beside it" % st)
L = new("ride() ST = 'EnemyHit' go(1) ST, FL = 'EnemyHijack', 0 go(2)"); ok(L.eval("R.seat ~= nil"), "Jack on the roof: still in")
L.execute("ST = 'PlayerAndEnemyCrash' go(0.6, 4)"); ok(L.eval("R.seat ~= nil"), "it still moves"); L.execute("go(1.6)"); ok(L.eval("clean() and beside()"), "the beams: out when it stands")
L = new("ride() TALK = false go(4)"); ok(L.eval("clean() and beside()"), "the driver goes silent: out after 3 s")
L = new("ride() PEER = false go(0.2)"); ok(L.eval("clean() and S.claim == nil and beside()"), "the driver has left: out")
L = new("ride() pstat.remote = { downed = true, at = NOW } go(0.1)"); ok(L.eval("clean()"), "the driver is down: out")
L = new("ride() pstat.downed = true go(0.1)"); ok(L.eval("clean() and beside()"), "I am down: out, beside the car")
L = new("ride() R.MAX_S = 5 go(6)"); ok(L.eval("clean()"), "the longest time: out")
L = new("ride() FOUR = true go(0.1)"); ok(L.eval("clean()"), "a third player comes: out")
L = new("FOUR = true ride()"); ok(L.eval("R.n.asked == 0"), "3 or 4 players: nobody is asked")
L = new("ride() A0 = ME SCENE = true PLACED = 0 go(1)"); ok(L.eval("clean() and PLACED == 0"), "a scene begins: all given back at once, my player is not moved in it")
L.execute("SCENE = false go(1.5)"); ok(L.eval("PLACED == 1 and beside()"), "the scene is over and I am still in the car: put out")
L = new("ride() PLACED = 0 CFG.busy.busy = true go(1)"); ok(L.eval("R.seat == nil and OPERATABLE.re7mp_car == true and PLACED == 0 and S.puppet == nil"), "a load: the controls back, nothing moved")
L.execute("CFG.busy = { ended_at = NOW } go(3)"); ok(L.eval("clean() and R.after == nil"), "after the load the same player object gets its weight and its picture back")
L = new("ride() CFG.busy.busy = true go(1) GRAV, BITS, DRAWN = true, 0, true new_player() CFG.busy = { ended_at = NOW } go(3)"); ok(L.eval("clean()"), "a load with a new player object: nothing left over")
L = new("ride() CFG.tp.place(PLAYER, 50, 0, 50) go(1.5)"); ok(L.eval("clean() and ME.x == 50"), "something else moves my player: out, left where it put them")
L = new("ride() WALLS.EffectCheckVision = function(a) return true end go(0.1) press(HUB.SPACE) go(1)"); ok(L.eval("clean() and ME.x == 3 and ME.z == 0"), "nowhere free: back to where I said yes: " + L.eval("R.lines[#R.lines - 1]"))
L = new("ride() WALLS.EffectCheckVision = function(a, b) return math.min(a.x, b.x) < S.car.pos.x - 0.95 end press(HUB.SPACE) go(1)"); ok(L.eval("clean() and ME.x - S.car.pos.x > 1.7"), "a wall on the passenger's side: out on the driver's")
L = new("ride() press_ = 1 OLD = R.go R.go = function(p) if not ONCE then ONCE = true ME = { x = 0, y = -9, z = 0 } return true end return OLD(p) end press(HUB.SPACE) go(2)"); ok(L.eval("clean() and ME.x == 3 and R.n.sent_back == 1 and R.n.out_held == 1"), "the place did not hold: back to where I said yes")
L = new("ride() CAM_STUCK = true go(3, 3)"); ok(L.eval("clean()"), "the camera does not take it: out")
L = new("LOCK_THROWS = true ride()"); ok(L.eval("R.seat == nil and R.n.sat == 0 and GRAV and DRAWN and BITS == 0"), "the controls can not be switched off: not seated")
L = new("ride() R.why_out = function() error('boom') end go(0.1)"); ok(L.eval("clean() and R.n.errors >= 1"), "an error in the seat's script: all back")
L = new("ride() S.update = function() error('boom') end go(0.1)"); ok(L.eval("clean()"), "an error in the car's script: all back")
L = new("ride() for _ = 1, 80 do NOW = NOW + 0.05 S.tick_render() end"); ok(L.eval("clean()"), "the script's frame stands still for 3 s: the picture's phase gives all back")
L = new("ride() HELD = true press(HUB.SPACE) go(1)"); ok(L.eval("clean() and HELD == false"), "the game still held my player: let go")
L = new("ride() R.on = false go(0.1)"); ok(L.eval("clean()"), "switched off while seated: out")
L = new("R.on = false ride()"); ok(L.eval("R.n.asked == 0 and S.puppet ~= nil"), "switched off: no question, all as before")
L = new("CFG.tvask.q = {} ride()"); ok(L.eval("R.n.asked == 0"), "another question stands: not asked")
L = new("GUARD = 'an event just started' ride()"); ok(L.eval("R.seat == nil and R.q.waits ~= nil"), "yes in an unquiet moment: waits")
L.execute("GUARD = nil go(0.2)"); ok(L.eval("R.seat ~= nil"), "and sits in when it is over")
L = new("HEARD('i')"); ok(L.eval("R.with_me(NOW) and CFG.tapejoin.toast.text == 'Bob sits beside you'"), "the driver is told"); L.execute("NOW = NOW + 6"); ok(L.eval("not R.with_me(NOW)"), "and forgets it when nothing comes any more")
for what in ('"they ride beside you"', "CFG.dw.dead or CFG.carride and CFG.carride.seat then", "and not (CFG.carride and CFG.carride.seat) then pcall(D.show_body)", "CFG.carride.frame(now)", "CFG.carride.draw, now"): ok(src.count(what) == 1, "in its place: " + what)
raise SystemExit(1 if bad else 0)
