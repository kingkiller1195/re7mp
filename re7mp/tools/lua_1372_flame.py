# 13.72: the other player's flamethrower sound stops, its small flame burns at the nozzle, a gun's flash stands at its muzzle. The engine as read in re7.exe: a sound is filed under the object it was started on, a stop only meets that object; JET_OFF ends the loop of its object.
# The real code of the script under lupa: py -3.12 tools/lua_1372_flame.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''NOW = 100 os = { clock = function() return NOW end } LOOPS, HIST, MOVED = {}, {}, 0 state = { local_pos = { x = 0, y = 0, z = 0 } } FAR = 5 tracer = {} FOLDER = {} enemy = {} PEER = true
CFG = { busy = { busy = false }, body = {}, wmesh = {} } sdk = {} function peer_present() return PEER end function friend_hand() return { x = FAR, y = 0, z = 0 } end function send_event() end
function cc(o, k, ...) if o == nil or o[k] == nil then return nil end if type(o[k]) == "function" then return o[k](o, ...) end return o[k] end function gfield() end function comp_named() end
function object(n) local tr = { call = function(s, k, p) if k == "set_Position" then MOVED = MOVED + 1 s.at = p else s.rot = p end end } return { name = n, get_Transform = tr, get_Valid = true } end
BODY = object("body") CFG.body.go = BODY BODY.get_Transform.get_Position = nil
function container(go) return { call = function(_, k, id, a, b)
  local own = not (type(a) == "table" and a.name) and go or a
  if k:find("^trigger") then if id == ON then LOOPS[own] = (LOOPS[own] or 0) + 1 HIST[#HIST + 1] = "on" elseif id == OFF then LOOPS[own] = nil HIST[#HIST + 1] = "off" end
  elseif k:find("^stopTriggered") then LOOPS[go] = nil HIST[#HIST + 1] = "stop" end end } end
function playing() local n = 0 for _, c in pairs(LOOPS) do n = n + c end return n end
function folder_of_player() return FOLDER end function fx_part(_, n) return { go = object(n), fx = { call = function() end } } end
S = { on = true, fxparts = {}, n = { fx_played = 0 }, parts = {}, paths = { wp1000 = {} }, blasts = {}, todo = {}, files_sent = {}, TRIG = { jet_on = 1, jet_off = 2 }, crumb = function() end, clean = function() end, event = function() end,
  settle = function() end, fly_tick = function() end, blast_tick = function() end, sender = function() end, fx_restart = function() end } ON, OFF = 1, 2
function S.gain() return FAR < 12 and 1 or (12 / FAR) ^ 1.3 end function S.quieter() return FAR >= 12 and { vol = 1 } or nil end
function S.part_for() local p = S.parts.wp1000 if not p or p.folder ~= FOLDER then local go = object("snd") p = { go = go, c = container(go), folder = FOLDER, ready = true } S.parts.wp1000 = p end return p end''')
ex(cut("local function trigger_at(c, id, pos)", "\n-- a weapon of mine").replace("local function", "function", 1))
ex(cut("function S.muzzle(key, ...)", "\nlocal function rate_ok"))
ex(cut("S.jet = { on = false", "\n-- THE GRENADE LAUNCHER'S ROUNDS"))
ex(cut("function S.receiver(now)", "\nfunction S.update(now)") + "\n" + cut("function S.update(now)", "        local parts = 0") + "    end) return ok, err end")
ex('''function run(s, on) for i = 1, math.floor(s * 60 + 0.5) do NOW = NOW + 1 / 60 if on ~= nil then S.jet.on = on S.jet.at = NOW end local a, b = S.update(NOW) if a == false then error(b) end end return playing() end''')
ok(ev("run(1, true)") == 1, "they fire: one loop"); ok(ev("run(0.2, false)") == 0, "they let go: silent")
ex("run(1, true) FAR = 90"); ok(ev("run(1, true)") == 0, "they walk away while firing: silent"); ok(ev("run(0.2, false)") == 0, "and it stays silent when they let go")
ex("FAR = 5 run(1, true) FAR = 25"); ok(ev("run(1, true)") == 1, "a new loudness: one loop, not two on top of each other"); ex("m = MOVED"); ok(ev("run(0.5, true)") == 1 and ev("MOVED > m"), "it moves with the gun")
ex("CFG.busy.busy = true NOW = NOW + 0.1 S.update(NOW)"); ok(ev("playing()") == 0, "a load begins: silent"); ex("CFG.busy.busy = false FOLDER = {}"); ok(ev("run(3)") == 0, "and after it")
ex("FAR = 5 run(1, true) PEER = false"); ok(ev("run(0.1)") == 0, "they leave the game: silent"); ex("PEER = true run(1, true)"); ok(ev("run(3)") == 0, "their 'off' never comes: silent after 2.5 s")
ex("run(1, true) S.on = false S.update(NOW)"); ok(ev("playing()") == 0, "switched off: silent"); ok(ev("S.n.flame_errors") is None, "no errors")

# the small flame and the muzzle flash
ex("S.on = true FAR = 5 DID = {} function fx_part(p, n) local o = { go = object(n), n = n } o.fx = { call = function(_, _, a) DID[#DID + 1] = n .. a end } return o end")
ex("""J1 = { get_Position = { x = 1, y = 1, z = 1 }, get_Rotation = "r1" } J2 = { get_Position = { x = 2, y = 2, z = 2 }, get_Rotation = "r2" } S.fxparts, S.fx, S.fx_on = {}, { wp1030 = { flash = "a", smoke = "b" } }, true
CFG.wmesh.copy = { parented = true, key = "Weapon/wp1000_GasBurner/wp1000_GasBurner", xf = { getJointByName = function(_, n) return n == "vfx_muzzle" and J1 or n == "vfx_muzzle2" and J2 or nil end } }
function hold(s) for i = 1, math.floor(s * 60 + 0.5) do NOW = NOW + 1 / 60 S.jet.at, S.pilot.on = NOW, true S.update(NOW) end end hold(0.2)""")
ok(ev("S.pilot.lit") == "run" and ev("S.pilot.part.go.get_Transform.at.x") == 2, "they hold it: the small flame burns at the second joint")
ex("S.pilot.on = false run(0.1, true)"); ok(ev("S.pilot.lit") is None and ev("DID[#DID] ~= nil"), "they fire: the small flame is out")
ex("run(0.1, false) hold(0.1)"); ok(ev("S.pilot.lit") == "run", "they let go: back"); ex("CFG.wmesh.copy.parented = false hold(0.1)"); ok(ev("S.pilot.lit") is None, "no gun in their hand: no flame in the air")
ex("CFG.wmesh.copy.parented = true hold(0.1) run(3)"); ok(ev("S.pilot.lit") is None, "nothing heard for 2.5 s: out")
ex("P0 = { x = 9, y = 9, z = 9 } S.shoot_fx('wp1030', P0, true)"); ok(ev("S.fxparts.wp1030.flash.go.get_Transform.at.x") == 9 and ev("S.n.fx_guess") == 1, "their hand still shows another gun: the old place")
ex("CFG.wmesh.copy.key = 'Weapon/wp1030_Shotgun/x' S.shoot_fx('wp1030', P0, true)"); ok(ev("S.fxparts.wp1030.flash.go.get_Transform.at.x") == 1 and ev("S.fxparts.wp1030.smoke.go.get_Transform.at.x") == 1 and ev("S.fxparts.wp1030.flash.go.get_Transform.rot") == "r1", "the shotgun: flash and smoke at its muzzle")
ex("J1.get_Position = { x = 3, y = 1, z = 1 } S.fx_restart()"); ok(ev("S.fxparts.wp1030.flash.go.get_Transform.at.x") == 3 and (ev("S.fxparts.wp1030.flash.restart") is False), "and it starts in the next frame")
ex("S.shoot_fx('wp1030', P0)"); ok(ev("S.fxparts.wp1030.flash.go.get_Transform.at.x") == 9, "a grenade's blast stays where it went off"); ok(ev("S.n.flame_errors") is None, "still no errors")
# what I send
ex(cut("function S.jet_sender(now, here, key, go)", "\n-- where the jet comes out") + """ SENT = {} function send_event(t) SENT[#SENT + 1] = t end function gfield(o, k) return o[k] end W = { FlameRadiation = {}, FlameOff = { Effect = 1 } } function comp_named() return W end
G = {} S.jet_sender(500, true, "wp1000", G) S.jet_sender(500.1, true, "wp1000", G) W.FlameRadiation.Effect, W.FlameOff.Effect = 1, nil S.jet_sender(500.2, true, "wp1000", G) S.jet_sender(500.3, true, "wp1010", {})""")
ok(ev("table.concat(SENT, ' ')") == "f|2 f|1 f|0", "held, firing, put away: each told once")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
