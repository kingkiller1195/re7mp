# 13.165: fire on the insects of doors and cabinets, the D-series head for one, the pendulum, the snake key's height, a Molded left with its last point.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13165.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the fire: two games, each with the same door
def game():
    L = LuaRuntime(); L.execute('''NOW, SENT, JOBS, LIT, OUT = 0, {}, {}, 0, 0 os = { clock = function() return NOW end } function say() end PEER = true function peer_present() return PEER end
 function net_send(k, m) SENT[#SENT + 1] = m end function net_on(k, f) GET = f end function scene_object() return { call = function() return DOORS end } end
 sdk = { typeof = function(t) return t end } CFG = { mold = { items = function(a) return a end }, molded = { is_there = function() return true end }, marg = { jobs = JOBS }, busy = {} }
 CFG.burn = { on = true, shown = {}, light = function(n, go) LIT = LIT + 1 end, put_out = function(n) if CFG.burn.shown[n] then OUT = OUT + 1 CFG.burn.shown[n] = nil end end }
 FIRE, HP = false, 100 local P = { x = 5, y = 1, z = 7 } GO = {} local DC = { add_ref = function() end, call = function(_, m) return HP end }
 local AC = { add_ref = function() end, call = function(_, m) if m == "get_isSlippingFire" then return FIRE elseif m == "get_GameObject" then return GO end end }
 GO.call = function(_, m, t) if m == "get_Transform" then return { call = function() return P end } elseif m:find("getComponent") then return t:find("Damage") and DC or AC end end
 local TH = { get_address = function() return 77 end, add_ref = function() end, call = function(_, m) if m == "get_GameObject" then return GO end return {} end } DOORS = { TH }
 function go(t) for _ = 1, math.floor(t / 0.5) do NOW = NOW + 0.5 CFG.doorbugs.update(NOW) while #JOBS > 0 do table.remove(JOBS, 1)() end end end''')
    L.execute(cut("CFG.doorbugs = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (13.8, 19 Dec) FLAMES"))
    return L
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1): b.eval("GET")(a.eval(f"SENT[{i}]"))
    a.execute("SENT = {}"); return n
a, b = game(), game(); a.execute("DOORS2 = DOORS DOORS = { DOORS[1] } go(4)"); b.execute("go(4)")
a.execute("FIRE = true go(1)"); m = a.eval("SENT[1]"); carry(a, b); b.execute("go(1)")
ok(m == "f1|5.00|1.00|7.00" and b.eval("LIT") == 1, "the insects on a door burn: told by place and lit in the other game")
for _ in range(4): a.execute("go(3)"); carry(a, b); b.execute("go(3)")
ok(b.eval("LIT == 1 and OUT == 0 and #SENT == 0"), "told again while it burns: lit once, nothing comes back")
a.execute("FIRE = false go(1)"); carry(a, b); b.execute("go(1)"); ok(b.eval("OUT") == 1, "it goes out there: out here too")
a.execute("FIRE = true go(1)"); carry(a, b); b.execute("go(1) n = OUT go(12)"); ok(b.eval("LIT == 2 and OUT == n + 1"), "the other game says nothing more: out after a while")
b.execute("GET('f1|50.00|1.00|7.00') go(5)"); ok(b.eval("LIT == 2 and #CFG.doorbugs.pend == 0"), "a door that is not here: dropped, not lit a minute later")
b.execute("HP = 0 go(1) GET('f1|5.00|1.00|7.00') go(1)"); ok(b.eval("LIT == 2"), "dead ones are not lit")
ok(a.eval("CFG.doorbugs.n.errors") == 0 and b.eval("CFG.doorbugs.n.errors") == 0, "no errors")
# --- the head
KEY = "InteractSendFsm<sm1843_RecipeBox_MaterialGet@-20.0,1.0,30.0"
def head():
    L = LuaRuntime(); L.execute('''NOW, JOBS, FLAGS, SENT, GONE = 10, {}, {}, {}, 0 os = { clock = function() return NOW end } function say() end function as_text(v) return v end function peer_present() return true end
 function net_send(k, m) SENT[#SENT + 1] = m end function net_on() end state = { role = "join", local_pos = { x = -20, y = 0, z = 31 } }
 BOX = { on = true, call = function(s, m, v) if m == "set_UpdateSelf" then s.on = v elseif m == "get_Valid" then return true end end, add_ref = function(s) return s end } LOADED = true
 function scene_object() return { call = function(_, _, n) return LOADED and n == "sm1843_RecipeBox_MaterialGet" and {} or nil end } end
 sdk = { hook = function() end, find_type_definition = function() return { get_method = function() end } end }
 CFG = { marg = { jobs = JOBS }, gsync = { child = function(g, n) return n == "Fsm_InteractGet" and { call = function() return BOX end } end }, intr = { mine_pressed = {} }, busy = {}, sflags = {},
  door = { chapter = function() return 5 end }, miawalk = { flag = function(f) return FLAGS[f] end } } items = { have_count = function() return 0, true end, remove_world = function() GONE = GONE + 1 end }
 function go(t) for _ = 1, t do NOW = NOW + 1 CFG.zoe.update(NOW) while #JOBS > 0 do table.remove(JOBS, 1)() end end end''')
    L.execute(cut("CFG.zoe = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (12.11) BUTTON PRESSES")); L.execute(f"KEY = '{KEY}'"); return L
L = head(); L.execute("CFG.zoe.heard_press(KEY, NOW) go(1)"); ok(L.eval("BOX.on") is False, "they press the box: the part that makes my player take the head is stopped")
L.execute("CFG.zoe.played(KEY, NOW) go(3) CFG.zoe.receive('z|0|1') W = CFG.zoe.wait_removal('SerumMaterialB', 'x', 0, 0, 0) go(100)")
ok(L.eval("W == false and BOX.on == false and CFG.zoe.pass.SerumMaterialB == true"), "they have it: it goes from my world at once, counts for both, and the box never starts on me")
L = head(); L.execute("CFG.zoe.heard_press(KEY, NOW) go(2) CFG.intr.mine_pressed[KEY] = NOW go(1)"); ok(L.eval("BOX.on") is True, "I press it myself after all: it runs")
L = head(); L.execute("CFG.zoe.heard_press(KEY, NOW) CFG.zoe.played(KEY, NOW) go(50)"); s1 = L.eval("BOX.on"); L.execute("state.local_pos.x = 0 go(20)"); s2 = L.eval("BOX.on"); L.execute("state.local_pos.x = -20 go(2)")
ok(s1 is False and s2 is False and L.eval("BOX.on") is True, "nobody took it for a minute: whoever stands at it gets it")
L = head(); L.execute("LOADED = false CFG.zoe.heard_press(KEY, NOW) go(3) LOADED = true go(2)"); ok(L.eval("BOX.on") is False, "the room was not loaded yet: stopped as soon as it is")
L.execute("CFG.busy.busy = true go(1)"); ok(L.eval("CFG.zoe.box == nil"), "a load: forgotten")
L = head(); L.execute("CFG.zoe.heard_press('InteractSendFsm_GetMaterial<sm1688_EvelinDoll_GetMaterial@1.0,1.0,1.0', NOW) go(3)"); ok(L.eval("BOX.on == true and CFG.zoe.copy.SerumMaterialA ~= nil"), "the arm is as it was: both take it")
# --- the height
L = LuaRuntime(); L.execute('''X = { FORCE_NEAR_M = 3, lift_name = function(k) return k:find("Elevator") ~= nil end, bring_name = function(k) return k:find("Elevator") ~= nil end, force_name = function(k) return k:find("Stretcher") ~= nil end } Y = 0
 function player_object() return {} end give = { player_pose = function() return 0, Y, 0 end } K = "B<sm1289_Stretcher01A_ItemGetGimmick@-12.0,-4.1,8.5" ME = { x = -12, z = 8 }''')
L.execute(cut("X.LIFT_LOW_M, X.LIFT_HIGH_M", "\nfunction X.not_there")); L.execute(cut("function X.not_there", "\n-- (13.97, 24 Dec, the owner: \"Elevator door"))
def nt(y, k="K"): L.execute(f"Y = {y}"); return L.eval(f"X.not_there({k}, ME)")
ok(nt(-5.3) is False and nt(0.0) is True and nt(-9) is True, "the snake key: beside it = there, in the hall above it = to be brought")
ok(nt(-5.3, "'P<sm1874_ShipElevatorControlPanel01A@-12.0,-4.1,8.5'") is False and nt(-3.0, "'P<sm1874_ShipElevatorControlPanel01A@-12.0,-4.1,8.5'") is True and nt(20, "'Other@-12.0,-4.1,8.5'") is False, "lifts and other buttons as before")
# --- the last point
L = LuaRuntime(); L.execute('''NOW, HIT_N = 0, 0 function say() end state = { role = "host" } PEER = true function peer_present() return PEER end FULL, GRAB = 900, false function read_health(e) return e.hp end function enemy_is_dead(e) return e.hp <= 0 end
 local dc = { call = function() return FULL end } A, J = { name = "Em4000_a", go = {}, hp = 0.4, dmg_comp = dc }, { name = "Em3000", go = {}, hp = 1, dmg_comp = dc }
 enemy = { roots = { A, J }, hit = { joiner_hit = {}, apply = function(e, d) HIT_N = HIT_N + 1 enemy.hit.joiner_hit[e.name] = 1 if GRAB then return false, "it is in a grab" end e.hp = 0 return true, "addManualDamage" end } }
 CFG = { busy = {}, mold = { molded = function(n) return n:match("^Em4") ~= nil end } } function go(t) for _ = 1, t * 2 do NOW = NOW + 0.5 CFG.last_point.tick(NOW) end end''')
L.execute(cut("CFG.last_point = { on = true", "\n-- (13.122, 29 Dec, docs/ENDLESS.md"))
L.execute("go(1)"); n0 = L.eval("HIT_N"); L.execute("go(2)"); ok(n0 == 0 and L.eval("HIT_N == 1 and A.hp == 0 and J.hp == 1 and enemy.hit.joiner_hit.Em4000_a == nil"), "a Molded with a rest of a point is ended after a moment, Jack is left alone")
L.execute("A.hp, GRAB, HIT_N = 1, true, 0 go(5) GRAB = false go(4)"); ok(L.eval("A.hp == 0 and HIT_N >= 2"), "in a grab: not now, asked again after it")
L.execute("A.hp, FULL, HIT_N = 1, 1, 0 go(5)"); ok(L.eval("HIT_N") == 0, "one that never had more: not touched")
L.execute("FULL, A.hp = 900, 500 go(5)"); ok(L.eval("HIT_N") == 0, "a healthy one: not touched"); L.execute("A.hp, state.role = 1, 'join' go(5) state.role, PEER = 'host', false go(5)"); ok(L.eval("HIT_N == 0 and CFG.last_point.n.errors == 0"), "only on the host, only with somebody there")
# --- the pendulum
ok("pendulumclock = true," in cut("items.SHARE_NAMES = {", "items.SHARE_NAMES_NOTE") and 'key = "PendulumClock", reader = "sm0710_Clock01A_SetPendulum"' in src and "PendulumClock = true" in src, "the pendulum is one for both, with the shared keys' net")
ok("pcall(CFG.last_point.tick, now)" in src, "the last point is looked at")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
