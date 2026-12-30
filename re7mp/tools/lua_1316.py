# (13.16) the spectator: body hidden and shown, no damage, no grab, bleed-out, both restart. The real script text with fake game objects: py -3.12 tools/lua_1316.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(head):
    i = src.index("\n" + head) + 1
    return src[i:src.index("\nend\n", i) + 5]
L = LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''
state = { remote_flags = 32 } FLAG_NOPOSE = 32 function has(f, b) return math.floor(f / b) % 2 == 1 end clock = 100 os.clock = function() return clock end
CFG = { real = {}, mp = { lobby4 = function() return false end, death_text = function(k) return k end }, dw = { ghost = nil, dead = false, n_died = 0, n_stopped = 0 }, busy = { busy = false }, tp = { AFTER_LOAD_S = 2 }, friend = { present = function() return BOT end } }
pstat = { bleed = { SECS = 40, n = { bled_out = 0 } }, remote = {} } death = { suppress_until = 0, sent = 0 } DEATH_MSG = 4 H = {} SENT = {} KILLED = 0
RE7 = { kill_local_player = function() KILLED = KILLED + 1 return true end }
function net_send(k, t) SENT[#SENT + 1] = k .. ":" .. t end function say() end function chat_add() end PRESENT = true function peer_present() return PRESENT end
function H.who_is_there() return "Bob" end function H.note() end function H.send_event(k) SENT[#SENT + 1] = "e:" .. k end function H.send_state() end
function CFG.dw.press() end function CFG.dw.float() end function CFG.dw.note() end function CFG.dw.cam_begin() end function CFG.dw.cam_end() end function CFG.dw.lock() end function CFG.dw.fill() FILLED = true end
ids = 0
function go(name, mesh, drawn, kids)
  ids = ids + 1 local o = { id = ids, name = name, drawn = drawn, kids = kids or {} }
  o.get_address = function() return o.id end
  o.call = function(_, m, v)
    if m == "get_Name" then return o.name elseif m == "get_DrawSelf" then return o.drawn elseif m == "set_DrawSelf" then o.drawn = v
    elseif m == "getComponent(System.Type)" then return v == "via.render.Mesh" and mesh and {} or nil elseif m == "get_Transform" then return xf(o) end end
  return o
end
function xf(o, sib, i) return { call = function(_, m)
  if m == "get_GameObject" then return o elseif m == "get_Child" then return o.kids[1] and xf(o.kids[1], o.kids, 1) elseif m == "get_Next" then return sib and sib[i + 1] and xf(sib[i + 1], sib, i + 1) end end } end
HOOK = {}
sdk = { typeof = function(t) return t end, PreHookResult = { SKIP_ORIGINAL = "skip", CALL_ORIGINAL = "call" }, to_ptr = function(v) return "ptr" .. v end, to_managed_object = function(o) return o end,
  find_type_definition = function(t) return { get_method = function(_, m) return m end } end, hook = function(m, a, b) HOOK[m] = { a, b } end }
function run(m, ...) local r = HOOK[m][1]({ 0, 0, ... }) return r, HOOK[m][2]("game") end
gun = go("wp", true, true) holstered = go("wp2", true, false) cam = go("Camera", false, true) arm = go("arm", true, true, { gun, holstered }) other = go("re7mp_body", true, true)
player = go("Pl0000", false, true, { arm, cam, other }) PL = player function player_object() return PL end
''')
i = src.index("\nCFG.dw.ghost = {") + 1
L.execute(src[i:src.index("\n\n", i)])
for h in ("ghost_each(player, fn)", "hide_body(now)", "show_body()", "ghost_install()", "restart_asked(now, why)", "whole(why)", "restart_tick(now)", "by_round()", "go_dead(why)", "stop(why)", "remote_dead(now)"):
    L.execute(fn("function CFG.dw." + h))
L.execute(fn("function H.address_of(obj)").replace('type(a) == "number"', "a") + fn("function H.reset_down(why, silent)") + fn("function pstat.bleed_out(now)"))
g = L.globals(); D = g.CFG.dw
L.execute('CFG.dw.ghost_install() a1, a2 = run("get_isEnableDamage") CFG.dw.hide_body(100)')
ok(g.a1 == "call" and g.a2 == "game", "alive: hits go through the game as before")
ok(not g.arm.drawn and not g.gun.drawn and g.cam.drawn and g.other.drawn and g.player.drawn, "arms and weapon hidden; camera and the other player's body are not")
L.execute('CFG.dw.dead = true b1, b2 = run("get_isEnableDamage") c1, c2 = run("requestGrapple", { call = function() return PL end }) d1, d2 = run("requestGrapple", { call = function() return other end }) gun.drawn = true CFG.dw.hide_body(101)')
ok(g.b1 == "skip" and g.b2 == "ptr0", "spectating: not hurt")
ok(g.c1 == "skip" and g.c2 == "ptr0" and g.d1 == "call" and g.d2 == "game", "spectating: my grab is refused, the other player's is not")
ok(not g.gun.drawn, "a weapon the game draws again is hidden again")
L.execute('CFG.dw.dead = false CFG.dw.show_body()')
ok(g.arm.drawn and g.gun.drawn and not g.holstered.drawn, "alive again: what was hidden is back, a put-away weapon stays away")
L.execute('CFG.dw.hide_body(200) PL = go("Pl0000", false, true, {}) CFG.dw.show_body()')
ok(not g.arm.drawn and L.eval("next(CFG.dw.ghost.off)") is None, "after a reload the old body is left alone")
L.execute('SENT = {} pstat.downed = true pstat.bleed_out(300)')
ok(D.dead and g.KILLED == 0 and g.SENT[1] == "e:dead", "bled out, the other one up: I spectate, nobody's game ends")
L.execute('pstat.remote = { dead = true, at = 0 } rd = CFG.dw.remote_dead(9999)')
ok(g.rd is True, "a dead player stays dead here through a long silence")
L.execute('CFG.dw.restart_asked(310, "x") CFG.dw.restart_tick(311) w0 = CFG.dw.dead CFG.busy.busy = true CFG.dw.restart_tick(312) w1, w2, w3 = CFG.dw.dead, pstat.downed, pstat.remote.dead CFG.busy.busy = false CFG.dw.restart_tick(315) pstat.hi, pstat.go_addr, pstat.hp = {}, PL.id, 1 CFG.dw.restart_tick(318)')
ok(g.w0 is True and g.w1 is False and g.w2 is False and g.w3 is False and D.restarting is None and g.FILLED, "a restart makes both alive when its load starts, and fills the health after it")
L.execute('pstat.downed, pstat.remote = true, { downed = true, at = 400 } SENT = {} pstat.bleed_out(400)')
ok(g.KILLED == 1 and g.SENT[1] == "4:bleed" and not D.dead, "both down: the game is over for both")
L.execute('BOT, pstat.remote = true, {} pstat.bleed_out(500)')
ok(g.KILLED == 2 and not D.dead, "with Ethan's friend (never saves): game over, as before")
sys.exit(bad)
