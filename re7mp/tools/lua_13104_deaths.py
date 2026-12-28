# 13.104: Marguerite's flames are shown in the other game (the look only), a dead swarm's insects go with it, a grab that leaves the player high above the map puts them back.
# The real code of the script under lupa: py -3.12 tools/lua_13104_deaths.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''NOW = 100 os = { clock = function() return NOW end } CALLS, SENT, SAID = {}, {}, {}
state = { role = "host" } enemy = { roots = {}, local_roots = {}, base = function(n) return n end } api = {}
CFG = { busy = { busy = false }, marg = { jobs = {} }, mold = { points = {}, small = function(n) return n:match("^Em5") ~= nil or n:match("^Em4") ~= nil end, falls = function() return nil end },
  molded = { copies = {}, dead_ids = {}, want = {}, n = {} } }
tracer = { crumb = function() end } function say(t) SAID[#SAID + 1] = t end function net_send(_, t) SENT[#SENT + 1] = t end function peer_present() return true end function player_object() return "me" end
function read_health() return 0 end function enemy_is_dead(r) return r.go.dead == true end
function jobs() local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end
-- an enemy: its own onSlipFireStart also changes what it does ("own"), the shared one only lights it ("base")
function body(name, addr)
  local go = { up = true, draw = true, insects = true }
  local slot = { on = false, call = function(s, k, v) if k == "set_isActive" then s.on = v else return s.on end end }
  local ac = { call = function(s, k, ...)
      if k == "get_isSlippingFire" then return slot.on end
      if k:find("^onSlipFireStart") then CALLS[#CALLS + 1] = "own start" slot.on = true elseif k:find("^onSlipFireEnd") then CALLS[#CALLS + 1] = "own end" end end,
    get_field = function() return { call = function() return slot end } end }
  go.ac, go.slot, go.get_address = ac, slot, function() return addr end
  go.call = function(s, k, v) if k == "get_address" then return addr elseif k == "get_Valid" then return true elseif k == "get_UpdateSelf" then return s.up elseif k == "get_DrawSelf" then return s.draw elseif k == "set_UpdateSelf" then s.up = v
    elseif k == "set_DrawSelf" then s.draw = v end end
  return { name = name, go = go }
end
function CFG.molded.find_comp(go, t)
  if t == "app.EnemyActionController" then return go.ac end
  if t == "app.DamageController" then return { call = function() return { call = function() return { set_field = function() end } end } end } end
  if t == "app.Em5520Think" then return { call = function(_, k, on) assert(k == "ChangeDrawGroupUpdaters") go.insects = on end } end end
sdk = { typeof = function(t) return t end, find_type_definition = function(t) return { get_method = function(_, m) return { call = function(_, ac)
  CALLS[#CALLS + 1] = "base " .. (m:find("Start") and "start" or "end") if m:find("Start") then ac.go_slot = true ac:get_field("slipWorks"):call("get_Item", 0).on = true end end } end } end }''')

ex(cut("CFG.burn = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (13.997, 25 Dec"))
ex('M = body("Em3600", 1) enemy.roots = { M } M.go.slot.on = true CFG.burn.step(NOW)')
ok(ev('table.concat(SENT, " ")').find("f1|Em3600") >= 0, "the host's Marguerite burns: told")
ex('M.go.slot.on = false NOW = NOW + 1 SENT = {} CFG.burn.step(NOW)')
ok(ev('table.concat(SENT, " ")') == "f0|Em3600", "and that it is out")
for role, lst in (("client", "local_roots"), ("host", "roots")):
    for fam in ("Em3600", "Em3100"):
        ex(f'''state.role = "{role}" enemy.roots, enemy.local_roots, CALLS, SENT = {{}}, {{}}, {{}}, {{}} CFG.burn.parts, CFG.burn.shown, CFG.burn.want = {{}}, {{}}, nil
        C = body("{fam}", 7) enemy.{lst} = {{ C }} CFG.burn.receive("f1|{fam}") CFG.burn.step(NOW) jobs()''')
        ok(ev('table.concat(CALLS, ",")') == "base start" and ev("C.go.slot.on") is False, f"{fam} at the {role}'s: lit by the shared call only, no damage of its own")
        ex("CFG.burn.step(NOW + 0.3)"); ok(ev("#SENT") == 0, "   the borrowed fire is not told back")
        ex(f'CFG.burn.receive("f0|{fam}") jobs()'); ok(ev('table.concat(CALLS, ",")') == "base start,base end", "   and put out the same way")
ex('''state.role = "host" CALLS = {} C = body("Em4000_aabb", 9) enemy.roots = { C } CFG.burn.receive("f1|Em4000_aabb") CFG.burn.step(NOW) jobs()''')
ok(ev('table.concat(CALLS, ",")') == "own start", "a Molded is lit as before")

ex(cut("CFG.deadhide = {", "\nfunction CFG.deadhide.report()"))
ex('''S = body("Em5520_c0de", 20) S.go.dead = true CFG.deadhide.mark(S, "molded copy", nil) CFG.deadhide.update(os.clock()) ''')
ok(ev("S.go.insects") is True, "a swarm just killed: its insects still fall")
ex("NOW = NOW + 7 CFG.deadhide.update(NOW)")
ok(ev("S.go.draw") is False and ev("S.go.insects") is False and ev("S.go.up") is False, "6 s later body and insects are gone, the body free")
ex("NOW = NOW + 1 CFG.deadhide.update(NOW)"); ok(ev("S.go.insects") is False, "asleep: they stay off")
ex("S.go.up, S.go.dead = true, false NOW = NOW + 1 CFG.deadhide.update(NOW)"); ok(ev("S.go.insects") is True and ev("next(CFG.deadhide.dark)") is None, "the game uses the body for a living swarm: drawn again")

ex("Y = 0 function give_pose() return 5, Y, 5 end give = { player_pose = give_pose } PUT = nil CFG.tp = { place = function(_, x, y, z) PUT = y end } CFG.guard = nil")
ex(cut("enemy.grab_net = {", "\nfunction enemy.grabber("))
ex("function go(s) for i = 1, s * 10 do NOW = NOW + 0.1 enemy.grab_net.tick(NOW) end end")
ex("enemy.grab_net.start(NOW) Y = 7 go(5)"); ok(ev("PUT") is None, "two floors up: left alone")
ex("enemy.grab_local = {} Y = 30 go(5)"); ok(ev("PUT") is None, "still held: left alone")
ex("enemy.grab_local = nil go(2)"); ok(ev("PUT") == 0.1 and "above" in ev("SAID[#SAID]"), "let go 30 m up: back where it took me")
ex("PUT, Y = nil, 0 enemy.grab_net.start(NOW) Y = -20 go(3)"); ok(ev("PUT") == 0.1 and "under" in ev("SAID[#SAID]"), "20 m down: as before")
ok(ev("enemy.grab_net.highest") == 30, "how high is written down")
# house Jack dies on the host while my copy has its own AI (an event, a grab)
ex("""CFG.ids = { family = function(n) return n:lower() end } NOTES = {} function enemy_note(x) NOTES[#NOTES + 1] = x end enemy.driven = {} Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
J = body("Em3000", 30) J.go.xf = { call = function(s, k, v) if k == "set_Position" then s.at = v end end } function start_driving(n, r) enemy.driven[n] = { xf = r.go.xf } end state.role = [[join]]""")
ex(cut("enemy.fallen = {", "\n----------------------------------------------------------------------------------------------\n-- (12.172"))
ex('E = { alive = true, rx = 1, ry = 0, rz = 2, qx = 0, qy = 0, qz = 0, qw = 1 } enemy.fallen.step(J, E, 10) enemy.fallen.step(J, nil, 11) E.alive = false enemy.fallen.step(J, E, 14)')
ok(ev("enemy.driven.Em3000 ~= nil and J.go.xf.at.x == 1"), "Jack died during my event: taken over again, at the host's place")
ex("E.rx = 3 enemy.fallen.step(J, E, 15)"); ok(ev("J.go.xf.at.x") == 3 and ev("#NOTES") == 1, "and held there while he falls")
ex("enemy.driven = {} enemy.fallen.m = {} enemy.fallen.step(J, E, 20)"); ok(ev("next(enemy.driven)") is None, "one never seen alive is left alone")
ex("E.alive = true enemy.fallen.step(J, E, 21) E.alive = false J.go.up = false enemy.fallen.step(J, E, 22)"); ok(ev("next(enemy.driven)") is None, "one my level has put away is left alone")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
