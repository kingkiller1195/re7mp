# 13.71: house Jack keeps the one he holds, his fight's own holds are not ended, his copy stays asleep after the garage fight, the steering wheel turns, Ethan's voice at the backyard TV.
# The real code of the script under lupa: py -3.12 tools/lua_1371_garage.py
import math, pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''NOW = 100 os = { clock = function() return NOW end } CFG = { ids = {}, jack = { s = {} }, dw = {} } tracer = { crumb = function() end } FLAG = false SAID, SENT = {}, {}
CFG.miawalk = { flag = function() return FLAG end } enemy = { roots = {} } function enemy_note() end function peer_present() return true end function net_send(k, t) SENT[#SENT + 1] = t end
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } ValueType = {}
function obj(addr, m) return { get_address = function() return addr end, call = function(s, k, ...) k = k:match("^[%w_]+") local f = m[k] if type(f) == "function" then return f(s, ...) end return f end } end''')

# 1. the target while he holds the host (the block of A.update as it is)
ex("A = { n = {} } function choose(who, w, grab, name) local pk, want, r, pstat = { who = who }, w, { name = name or 'Em3000' }, {} enemy.read_grab = function() return grab end do\n"
   + cut("                if A.grab_watch and A.grab_watch[r.name] then\n                    local whose", "                local c = T.think_of(r)") + "\nend return want end")
ok(ev('choose("me", "them", "CommonKnee_EM:Knee")') == "me", "he holds the host: he does not turn to the joiner")
ok(ev('choose("me", "them", nil)') == "them" and ev('choose("me", "them", "x", "Em3100")') == "them", "no hold, or another enemy: as before")
ex('A.grab_watch = { Em3000 = { real = true } }'); ok(ev('choose("them", "me", "CommonKnee_EM:Knee")') == "them", "a hold on the joiner stays on the joiner")

# 2. the end of a hold that stands on its last frame
ex(cut("enemy.GRAB_KINDS = {", " }\n") + " }" + '''\nENDED = 0 sdk = { typeof = function(t) return t end } A.GRAB_END, A.GRAB_END_S, A.GRAB_END_GAP_S, A.strikes, A.note = true, 1.5, 3, {}, function() end
A.grab_study = { cur = { Em3000 = { layer = obj(1, { get_Frame = 780, get_EndFrame = 780 }) } } } GO = obj(2, { getComponent = obj(3, { endGrapple = function() ENDED = ENDED + 1 end }) })\n'''
   + cut("function A.grab_end(name, w, now)", "\n-- (13.45, 22 Dec, measured"))
ex('w = { g = "Chapter3Battle1FinalClimax_EM:Climax", root = { go = GO } } for i = 0, 10 do A.grab_end("Em3000", w, i) end'); ok(ev("ENDED") == 0, "after the explosion he is left lying: the hold is the level's")
ex('w = { g = "CommonThrowL_EM:ThrowL", root = { go = GO } } for i = 0, 2 do A.grab_end("Em3000", w, i) end'); ok(ev("ENDED") == 1, "an ordinary throw that hangs is still ended")

# 3. asleep after the fight
ex('say, enemy.WAKE_EVERY = enemy_note, 1.0 ' + cut("enemy.garage_over = {", "\nenemy.we_woke") + cut("\nenemy.we_woke = {}", "\n-- rec: the driven record") + cut("\nenemy.wake = function(name, rec, go, now, kind)", "\n    if kind == \"copy\" then\n        local okd") + '''\n    return true end
UP = true go = obj(4, { get_UpdateSelf = function() return UP end, set_UpdateSelf = function(_, v) UP = v end }) rec = {} function look(t) return enemy.wake("Em3000", rec, go, t, "copy") end''')
ex("UP = false"); ok(ev("look(10)") is True, "before the end a sleeping copy is woken")
ex("look(12) FLAG = true look(14) UP = false"); ok(ev("look(20)") is False and ev("UP") is False, "put away by the level after the fight: left asleep")
ok(ev("look(80)") is True, "a minute later (he walks the house again): woken")
ex("enemy.garage_over.was, enemy.garage_over.at = nil, nil UP = false"); ok(ev("look(90)") is True, "a save from after the fight: as before")

# 4. the steering wheel
ex('S = { n = {}, note = function(t) SAID[#SAID + 1] = t end, claim = { by = "peer" }, puppet = {}, remote = { flags = 32, steer = 15 }, flags_of = function(r) return r.fl end }\n' + cut("S.wheel = {", "\nfunction S.tick_render") + '''
E = { x = 0.1, y = 0.2, z = 0 } H = obj(5, { get_LocalEulerAngle = function() return E end, set_LocalEulerAngle = function(_, v) E = v end })
F = { Handle = H, DefaultMaxSteeringAngle = 30, MaxAngleSteeringHandle = 90, SteeringAngle = -60 } S.car = { comp = { get_field = function(_, k) return F[k] end } }
function drive() for i = 1, 60 do NOW = NOW + 1 / 60 S.turn_wheel(NOW) end return E.z end''')
ok(abs(ev("drive()") + math.pi / 4) < 0.01 and ev("E.x") == 0.1 and ev("E.y") == 0.2, "the watcher's car: half lock is half the wheel's turn, the tilt of the wheel stays")
ex('S.puppet, S.claim.by, S.local_r = nil, "me", { fl = 32 }'); ok(abs(ev("drive()") - math.pi / 2) < 0.01, "the car that is really driven: past the lock it stops at the most")
ex("E.z = 7 S.local_r.fl = 96"); ok(ev("drive()") == 7, "a player at the wheel: left to the game"); ok(ev("S.wheel.errors") == 0, "no errors")

# 5. Ethan's voice at the TV
ex('ME, OTHER = obj(6, { get_Transform = obj(11, { get_Position = { x = 0, y = 0, z = 0 } }) }), obj(7, { get_Name = "x" }) function player_object() return ME end state = { local_pos = { x = 0, z = 0 }, render_pos = { x = 1, z = 0 } } CFG.jack.mine = function() return CFG.jack.s.path ~= nil end\n'
   + cut("CFG.speech = { on = true", "\nnet_on(CFG.speech.MSG"))
ex('''V = CFG.speech V.name_of = function() return nil end V.id_text = function() return "id" end V.hooked = true function line(who) V.started(obj(8, { get_Param = obj(9, { get_Speaker = who, get_MessageID = 1, get_IsUseGUIPreset = true }) }), nil) end line(ME)''')
ok(ev("#V.q") == 0, "what my Ethan says elsewhere is not told")
ex('CFG.jack.s.path = "Animation/Ingame/c03/c03e43_00/motlist/c03e43_00_pl0000.motlist" line(ME) line(OTHER)'); ok(ev("#V.q") == 1 and ev("V.q[1]").startswith("EthanAtTV|id|1"), "at the TV it is, and nobody else's line")
ex('CFG.jack.s.path = nil NOW = NOW + 16 V.own = {} line(ME)'); ok(ev("#V.q") == 1, "16 s after the move: no more")
ex('''sdk.get_managed_singleton = function() return obj(10, { drawMessage = function(_, id, par) SPOKE = par.who return {} end }) end V.id_make = function(t) return t end
sdk.create_instance = function() return { add_ref = function() end, release = function() end, call = function(s, k, v) if k == "set_SpeakerGameObject" then s.who = v end end } end
p = { name = V.TV_NAME, id = "a", at = NOW - 1, preset = true, untilend = true, over = 0 }''')
ok(ev("V.say(p, NOW)") is True and ev("SPOKE == ME"), "the other game says it with its own Ethan")
ex('SPOKE, p.id, state.render_pos.x = nil, "b", 90 V.say(p, NOW)'); ok(ev("SPOKE") is None, "90 m away: not said")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
