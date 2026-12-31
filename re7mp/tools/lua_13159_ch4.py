# 13.159, bug list chapter 4 (Lucas's testing area): the bag check, the birthday song, a press from before a load, the winding key, the way to the cake. Run: py -3.12 tools/lua_13159_ch4.py
import pathlib, re
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW = 100 os.clock = function() return NOW end PEER = true function peer_present() return PEER end function say() end sdk = { typeof = function(n) return n end }
 state = { role = "join" } CFG = { marg = { jobs = {} }, busy = {}, bday = { n = {}, notes = {} }, gsync = {} } P = CFG.bday function P.note(t) P.notes[#P.notes + 1] = t end
 function run() local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end'''
# --- the two scripts that ask for an empty bag are each game's own; the door's other scripts are not touched
L = LuaRuntime(); L.execute("GS = {}"); L.execute(cut('GS.OWN = {', "function GS.left_out"))
ok(L.eval('GS.own("1000_BoxEmpty_DoorOpen") and GS.own("1000_PazzleDoorUnLock_FFS")'), "the bag check and its text stay with each player")
ok(not L.eval('GS.own("1000_PazzleItemReduce") or GS.own("50_SlowOpen_SnakeDoorIn2FPlayRoom") or GS.own("1280_CakeBomb_DoorOpen")'), "other doors are shared as before")
ok(cut("function GS.left_out", "GS.NEVER").count("GS.own(name)") == 1 and 'pat = "^1000_' not in src, "no row shares them all the same")
# --- the birthday song: the rules of the real row, served by the real function
row = re.search(r'\{ pat = "\^%d\+_BDsongBGM_ON\$".*?done = \{ StateEnd = true \} \},', src, re.S).group(0)
L = LuaRuntime(); L.execute(BASE + ''' tracer = { crumb = function() end } GS = CFG.gsync GS.n, GS.notes, GS.SCENE_WAIT_S, GS.FOLLOW_S = {}, {}, 60, 5 function GS.note(t) GS.notes[#GS.notes + 1] = t end
 function GS.state(f) return f.st end function GS.put(f, s) f.st = s f.put = s return true end UP = false
 function R(st) return { go = { call = function() return UP end }, fsm = { st = st, call = function(f, m, v) f.woke = v end } } end''')
L.execute(cut("function GS.wake(r)", "\n")); L.execute(cut("function GS.ran_out(", "-- the player's parts under")); L.execute(cut("function GS.serve_run(", "-- (13.54) a trigger of mine"))
L.execute("U = ({ " + row + " })[1]")
ok(L.eval('("400_BDsongBGM_ON"):match(U.pat) and ("1060_BDsongBGM_ON"):match(U.pat) and not ("400_BDsongBGM_ON_Mes"):match(U.pat)'), "both rooms' song, not the text behind it")
ok(L.eval('GS.told_step(U, "newstate7CAC35A7", "StateEnd")'), "my walking in is told")
L.execute('r = R("newstate7CAC35A7") l = { { at = NOW, from = "newstate7CAC35A7", to = "StateEnd" } } a = GS.serve_run("k", r, l, NOW, U)')
ok(L.eval("a == false and #l == 1 and r.fsm.put == nil"), "its step of the story is still off here: it waits")
L.execute('UP = true NOW = 101 a = GS.serve_run("k", r, l, NOW, U)'); ok(L.eval("a and r.fsm.woke and r.fsm.put") == "newstate7CAC35A7", "then the machine is started and plays the song here")
L.execute('r = R("StateEnd") l = { { at = NOW, from = "newstate7CAC35A7", to = "StateEnd" } } a = GS.serve_run("k", r, l, NOW, U)'); ok(L.eval("a == false and r.fsm.put == nil and #l == 0"), "it has played here already: not a second time")
# --- a forced press: my own from before a load does not count
body = cut("    local did = (X.mine_pressed or {})[e.key]", "    if (forced or X.bring_name")
L = LuaRuntime(); L.execute(BASE); L.execute("X = {} function f(e) " + body + " return did end")
ok(L.eval('f({ key = "a" })') is None, "never pressed: brought")
L.execute("X.mine_pressed = { a = 50 }"); ok(L.eval('f({ key = "a" })') == 50, "pressed in this world, no load yet: left alone")
L.execute("CFG.busy.ended_at = 40"); ok(L.eval('f({ key = "a" })') == 50, "pressed after the load: left alone")
L.execute("CFG.busy.ended_at = 60"); ok(L.eval('f({ key = "a" })') is None, "pressed before the load: brought again")
ok(src.count("X.bring_name(e.key)) and did == nil and") == 1, "and that is what the move asks")
# --- the winding key's picture
L = LuaRuntime(); L.execute(BASE + ''' M = { on = true } M.call = function(_, _, v) M.on = v end items = { have_count = function() return 0, true end }
 GO = {} T = { call = function(_, w) if w == "get_GameObject" then return GO end return nil end } GO.call = function(_, w) if w == "get_Transform" then return T end return M end
 function scene_object() return { call = function() return GO end } end function P.pass() end function P.rot_tick() end''')
L.execute(cut("function CFG.bday.key_theirs()", "-- (13.93) the key that the other player turns")); L.execute(cut("function CFG.bday.key_tick(now)", "-- the clown writes on the other"))
L.execute("P.key_theirs() run()"); ok(L.eval("M.on") is False, "its move is over: out of sight")
L.execute("NOW = 115 P.key_tick(NOW) run()"); ok(L.eval("M.on") is False, "still out of sight while no word came")
L.execute("NOW = 121 P.key_tick(NOW) run()"); ok(L.eval("M.on") is True, "no word that they have it for 20 s: shown again")
L.execute("P.key_theirs() run() P.key_hid = nil NOW = 200 P.key_tick(NOW) run()"); ok(L.eval("M.on") is False, "they have it: it stays gone")
ok("CFG.bday.key_hid = nil -- (13.159: they have it)" in cut("function remove_world_item(", "if CFG.zoe.wait_removal"), "the word that they have it ends the wait")
# --- the way to the cake by the story flag
L = LuaRuntime(); L.execute(BASE + ' FL = {} CFG.jackdo = { flag = function(n) return FL[n] end } A, B = "FF040_Main_CandleSetCake", "FF040_Main_BurstCakeEvent"')
L.execute(cut("CFG.bday.CAKE, CFG.bday.CAKE_M", "function CFG.bday.bring_tick(now)"))
def go(setup): L.execute("P.bring, P.cake, P.cake_off, P.cake_look, FL = nil, nil, nil, nil, { [A] = false, [B] = false } state.local_pos = { x = 60, z = 0 } state.remote = { pos = { x = 41, z = 28 } } " + setup)
def tick(s=""): L.execute(s + " NOW = NOW + 1 P.far_from_cake(NOW)")
go(""); tick(); tick("FL[A] = true"); ok(L.eval("P.bring ~= nil"), "their candle, I am far: brought")
go("state.local_pos = { x = 42, z = 30 }"); tick(); tick("FL[A] = true"); ok(L.eval("P.bring") is None, "I am at the cake (my own candle, or beside them): not moved")
go("FL[A] = true"); tick(); tick(); ok(L.eval("P.bring") is None, "on before I looked (a load, joined later): not moved")
go("state.remote.pos.x = 70"); tick(); tick("FL[A] = true"); ok(L.eval("P.bring") is None, "the other player is not at the cake: not moved")
go(""); tick(); tick("FL[A] = true FL[B] = true"); ok(L.eval("P.bring") is None, "it has burst already: not moved")
go(""); tick(); tick("P.cake = {} FL[A] = true"); ok(L.eval("P.bring") is None, "their candle was set here in the usual way: that way decides")
raise SystemExit(1 if bad else 0)
