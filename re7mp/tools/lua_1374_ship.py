# 13.74: the ship's fuse boxes and the captain's locker are the same in both games, the mine's lift answers every press, the bombs are carried low. The real code of the script under lupa,
# against a small stand-in of the game: py -3.12 tools/lua_1374_ship.py
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. fuse boxes and locker, two games
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW, SENT, HERE = 100, {}, true os.clock = function() return NOW end function peer_present() return HERE end function net_send(_, t) SENT[#SENT + 1] = t end
    CFG = { guard = { why = function() return WHY end } }
    GS = { MSG = 1, seq = 0, note = function() end, state = function(f) return f.at end, has = function(f, n) return f.names[n] == true end, put = function(f, n) f.at = n f.puts = f.puts + 1 return true end }
    function fsm(at, names) local f = { at = at, names = {}, puts = 0, refs = 0, add_ref = function(s) s.refs = s.refs + 1 end, release = function(s) s.refs = s.refs - 1 end } for _, n in ipairs(names) do f.names[n] = true end return f end
    function place(f, nm, par, x) local S = { twins = {} } CFG.twin.look(S, nm, par, tostring(x), f, { call = function() return { call = function() return { x = x, y = -3.04, z = 7.26 } end } end }) return S.twins[1] end
    FUSE, LOCKER = fsm("On", { "On", "Off" }), fsm("Default", { "SelectSuccess" })
    function level() local t = {} t[1] = place(FUSE, "Gimmick", "sm9247_FuseBox02A_OnOff", -12.3) t[2] = place(LOCKER, "Fsm_InventorySelect", "sm1581_Locker01A_Ch4KeyLock", 40) CFG.twin.found(t) end
    function run(n) for _ = 1, n do NOW = NOW + 0.1 CFG.twin.tick(NOW) end end''')
    L.execute(cut("CFG.twin = { on = true", "function GS.report()")); return L
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1):
        import re
        m = re.match(r"^(\d+)\|([^|]+)\|(\d+)\|(\w+)\|(\w+)\|?(\d*)$", a.eval(f"SENT[{i}]")); assert m, "the message does not fit GS.receive"
        par, nm = m[2].split("/"); assert par == "twin"; b.eval("CFG.twin.heard")(nm, m[5])
    a.execute("SENT = {}"); return n
def two(load_b=True):
    a, b = game(), game(); a.execute("level() run(5)")
    if load_b: b.execute("level() run(5)")
    return a, b
a, b = two(); ok(carry(a, b) + carry(b, a) == 0, "nothing happened yet: nothing is told")
a.execute("FUSE.at = 'Off' run(2)"); n = carry(a, b); b.execute("run(3)")
ok(n == 1 and b.eval("FUSE.at") == "Off", "the fuse is taken in one game: the other game's box is empty too (its door locks itself)")
b.execute("run(50)"); ok(carry(b, a) == 0, "and that is not told back")
b.execute("FUSE.at = 'On' run(3)"); n = carry(b, a); a.execute("run(10)"); x = a.eval("FUSE.at"); a.execute("run(30)")
ok(n == 1 and x == "Off" and a.eval("FUSE.at") == "On", "a fuse put in: the item use has 3 s to do it, then this does")
a, b = two(False); a.execute("FUSE.at = 'Off' LOCKER.at = 'EndState' run(2)"); carry(a, b); b.execute("run(3000) level() run(40)")
ok(b.eval("FUSE.at") == "Off" and b.eval("LOCKER.at") == "SelectSuccess", "the room is loaded 5 minutes later: both are put right then")
a, b = two(); b.execute("LOCKER.at = 'InventorySelect'"); a.execute("LOCKER.at = 'SelectSuccess' run(2)"); carry(a, b); b.execute("run(60)"); x = b.eval("LOCKER.puts"); b.execute("LOCKER.at = 'Default' run(3)")
ok(x == 0 and b.eval("LOCKER.puts") == 1, "my own item menu is open at the locker: it waits for that")
a, b = two(); a.execute("LOCKER.at = 'SelectSuccess' run(2)"); carry(a, b); b.execute("LOCKER.at = 'DrawerOpen' run(60)"); ok(b.eval("LOCKER.puts") == 0, "the item use opened it already: not opened twice")
a = game(); a.execute("HERE = false LOCKER.at = 'EndState' level() run(5) HERE = true run(2)"); ok(a.eval("#SENT") == 1, "opened while alone: told when the other player comes")
a.execute("CFG.twin.forget()"); ok(a.eval("FUSE.refs") == 0 and a.eval("LOCKER.refs") == 0, "a load lets go of the machines")

# 2. the lift
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''X = { n = {}, event = function(t) LOG[#LOG + 1] = t end, lift_moving = function() return RUNS end, mine_pressed = {}, SAME_PRESS_S = 2, REPEAT_FRESH_S = 6 } LOG = {} RUNS = false
CFG = { marg = { jobs = {} }, mold = { items = function(a) return a end } } sdk = { typeof = function(n) return n end }
function at(y, more) local o = more or {} o.call = function(s, m, v) if m == "get_GameObject" or m == "get_Transform" then return s elseif m == "get_Position" then return { x = 0, y = y, z = 0 } end return s[m](s, v) end return o end
LIFT = at(0, { move = true, shut = true, floor = 1, get_IsMove = function(s) return s.move end, ["set_IsMove(System.Boolean)"] = function(s, v) s.move = v end,
  ["openDoor(System.Boolean)"] = function(s, f) if s.move and not f then return false end local was = s.shut s.shut = false return was end })
function button(y, floor, inside) return at(y, { floor = floor, get_field = function() return inside end, ["get_Elevator()"] = function() return LIFT end, ["get_IsSameFloor()"] = function(s) return LIFT.floor == s.floor end,
  ["callElevator()"] = function(s) CALLED = (CALLED or 0) + 1 LIFT.floor, LIFT.shut = s.floor, true end }) end
B = { button(2, 1, false), button(-9, 2, false), button(1.9, 1, true) }
function scene_object() return { call = function(_, _, t) return t == "app.Elevator" and { LIFT } or B end } end
function go(y, t) X.lift_look = { c = at(y), key = "k", at = t, tries = 0 } end function tick(t) X.lift_look_tick(t) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end''')
L.execute(cut("X.DOOR_NAMES = {", "-- (12.168")); L.execute(cut("X.LIFT_LOOK_S, X.LIFT_LOOKS", "function X.own_press_name"))
f = cut("function X.reusable(r, e, now, all)", "    if r.lock or r.auto or e.pick or now"); L.execute(f + "return nil end")
E = L.eval
L.execute("go(2, 5) tick(4)"); x = E("LIFT.shut"); L.execute("tick(5)"); ok(x and not E("LIFT.shut") and E("X.lift_look == nil"), "the lift is here and stayed shut: its door is opened")
L.execute("go(-9, 5) tick(5) tick(10)"); ok(E("CALLED") == 1 and not E("LIFT.shut") and not E("LIFT.move"), "it stands on the other floor, still 'moving' by its flag: called once, opened when it is there")
L.execute("LIFT.shut = true RUNS = true go(2, 5) for t = 5, 60, 5 do tick(t) end"); ok(E("LIFT.shut") and E("X.lift_look == nil"), "it really moves: left alone, given up after 5 looks")
key = "'InteractSendFsm<sm1909_SaltMineLiftSwitch01A_Push_1F@46.3,2.5,-75.1'"
def again(mine, t): L.execute(f"X.mine_pressed[{key}] = {mine}"); return E(f"X.reusable({{}}, {{ key = {key}, t = {t} }}, 200, {key})")
ok(again("nil", 100) and again(181, 200) and not again(199, 200), "the switch: every press counts, also 19 s after my own (the report); both at once is one press")

# 3. the bombs
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("CFG = { gmot = { GUN = { AIM_MIN = 2100 } }, mbank = { ACT_TTL = 1 } } os.clock = function() return 10 end"); L.execute(cut("CFG.gmot.GUN.LOW = {", "CFG.gmot.gun_has"))
def low(t, m): L.execute(f"CFG.mbank.remote = {{ type = {t} }} CFG.mbank.gun_remote = {{ motion = {m}, at = 10 }}"); return L.eval("CFG.gmot.carried_low()")
ok(low(230, 2001) and low(240, 2020) and not low(230, 2150) and not low(100, 2001) and not low(200, 2001), "the bombs are carried low until they are aimed; the handgun and the candle are held as before")
ok('c04e75_00 = "own"' in src, "Eveline's scare after the ship's PC is each player's own")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
