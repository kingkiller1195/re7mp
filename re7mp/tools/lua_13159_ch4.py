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
L = LuaRuntime(); L.execute(BASE); L.execute("X = { ride_name = function() return false end } function f(e) local ride = false " + body + " return did end")
ok(L.eval('f({ key = "a" })') is None, "never pressed: brought")
L.execute("X.mine_pressed = { a = 50 }"); ok(L.eval('f({ key = "a" })') == 50, "pressed in this world, no load yet: left alone")
L.execute("CFG.busy.ended_at = 40"); ok(L.eval('f({ key = "a" })') == 50, "pressed after the load: left alone")
L.execute("CFG.busy.ended_at = 60"); ok(L.eval('f({ key = "a" })') is None, "pressed before the load: brought again")
ok(src.count("X.bring_name(e.key)) and not in_cage and did == nil and") == 1, "and that is what the move asks")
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
# --- the other player's bag goes into the item box: the real X.room on a made-up bag and box
room = cut("X.room = { FLAG =", "function X.report()")
L = LuaRuntime(); L.execute(BASE + ''' X = { MSG = 37, n = {}, guns = {}, pending = {}, on = true } CFG.ibox = X LOG, SENT, TURNS = {}, {}, {} function X.note(t) LOG[#LOG + 1] = t end function net_send(k, t) SENT[#SENT + 1] = t end
 tracer = { crumb = function() end } FL = { c03_4_Main_LucasEventStart = false } CFG.jackdo = { flag = function(n) return FL[n] end } CFG.stuck = { i_am_down = function() return DOWN end } CFG.dw = { state_code = function() return 0 end }
 CFG.menu = {} CFG.guard = { why = function() return GUARD end } CFG.aimfix = { aim_ids = function() return { [7] = "MeleeAim" } end } CFG.bal = { shown = {} } ACT = 0
 function X.at_box() return AT end function X.say_turn(on) TURNS[#TURNS + 1] = on end function X.is_weapon(id) return id:find("gun") ~= nil end
 local addr = 0 function list_elements(l) local o = {} for i, v in ipairs(l) do o[i] = v end return o end
 function gun(t) return { t = t } end
 function X.gun_text(it) local g = it:get_field("WeaponGunSaveData") return g and g.t or "0/0" end
 BAG, BOX, MAX, STORE, WEIRD, STUCK = {}, {}, 99, {}, nil, nil
 function item(id, num, g) addr = addr + 1 local a = addr local it = { ItemDataID = id, ItemStackNum = num } it.get_field = function(_, f) return it[f] end it.get_address = function() return a end
   it.call = function(_, m, n) if m == "get_ItemData" then return { get_field = function() return STORE[id] ~= false end } elseif m == "get_WeaponGun" then return g and { call = function() return gun(g) end } or nil
     elseif m == "get_weapon" then return g and { get_address = function() return "w" .. a end } or nil
     elseif m:find("^reduceNum") then if STUCK == id then error("refused") end it.ItemStackNum = it.ItemStackNum - n if it.ItemStackNum <= 0 then for i, x in ipairs(BAG) do if x.it == it then if HAND == "w" .. a then HAND = nil end table.remove(BAG, i) break end end end return true end end
   BAG[#BAG + 1] = { it = it, get_field = function() return it end } return it end
 inv = { get_field = function() return BAG end, call = function() return #BAG == 0 end }
 local function param(id, n, g) local p = { ItemDataID = id, Num = n, WeaponGunSaveData = g } p.get_field = function(_, f) return p[f] end return p end
 function put(id, n, g) BOX[#BOX + 1] = param(id, n, g) end
 bd = { call = function(_, m, id, n, g) if m == "get_Items" then return BOX elseif m:find("^isCanAddItem") then return #BOX < MAX
   elseif m:find("^addItem") then if WEIRD == id .. "!" then error("boom") end if WEIRD == id then n = n + 1 g = g and gun("9/9") end
     if not g then for _, e in ipairs(BOX) do if e.ItemDataID == id then e.Num = e.Num + n return true end end end put(id, n, g) return true
   elseif m == "removeItem(System.Int32)" then table.remove(BOX, id + 1) else for i = #BOX, 1, -1 do local e = BOX[i] if e.ItemDataID == id and n > 0 then local k = math.min(n, e.Num) e.Num, n = e.Num - k, n - k if e.Num == 0 then table.remove(BOX, i) end end end end end }
 function X.data() return bd, inv end
 function X.count() local t = {} for _, e in ipairs(BOX) do t[e.ItemDataID] = (t[e.ItemDataID] or 0) + e.Num if e.WeaponGunSaveData then X.guns[e.ItemDataID] = e.WeaponGunSaveData.t end end return t end
 function X.tell(parts) for _, p in ipairs(parts) do SENT[#SENT + 1] = "b|" .. p end end HAND = nil
 PL = { call = function(_, _, t) if t == "app.EquipManager" then return { call = function() return HAND and { get_address = function() return HAND end } or nil end } elseif t == "app.PlayerMelee" then return { call = function() return ACT end } end return nil end }
 function player_object() return PL end
 function all() local t = {} for _, b in ipairs(BAG) do t[b.it.ItemDataID] = (t[b.it.ItemDataID] or 0) + b.it.ItemStackNum end for _, e in ipairs(BOX) do t[e.ItemDataID] = (t[e.ItemDataID] or 0) + e.Num end
   local o = {} for k, v in pairs(t) do o[#o + 1] = k .. v end table.sort(o) return table.concat(o, " ") end
 state.local_pos = { x = 50.8, y = -0.6, z = 23.1 } function step(s) for _ = 1, (s or 1) * 4 do NOW = NOW + 0.25 X.room.tick(NOW) run() end end''')
L.execute(cut("function X.tell_change(before, now)", "-- (13.159, 31 Dec, READ, not seen in a report) A CHANGE")); L.execute(room)
def fresh(extra=""):
    L.execute("BAG, BOX, SENT, LOG, TURNS, MAX, STORE, WEIRD, STUCK, HAND, GUARD, DOWN, AT, ACT = {}, {}, {}, {}, {}, 99, {}, nil, nil, nil, nil, nil, nil, 0 X.pending, CFG.menu, CFG.bal.shown, CFG.marg.jobs, X.room.kept = {}, {}, {}, {}, {} X.room.forget() X.room.again, X.room.put, X.room.back = nil, nil, nil "
              "FL = { c03_4_Main_LucasEventStart = false } state.local_pos.x = 50.8 put('Herb', 3) put('gunA', 1, gun('old')) step() item('Herb', 2) G = item('gunA', 1, '1/75*2') item('Ammo', 10) item('Key', 1) " + extra + " ALL = all()")
GO = "X.room.heard(NOW) FL.c03_4_Main_LucasEventStart = true "
fresh(); L.execute(GO + "HAND = 'w' .. G.get_address() step()")
ok(L.eval("#BAG == 0 and all() == ALL and HAND == nil"), "a full bag, the gun in the hand too: all of it in the box, nothing lost, nothing twice, the hand empty")
ok(L.eval("BOX[2].WeaponGunSaveData.t == 'old' and BOX[3].WeaponGunSaveData.t") == "1/75*2", "the gun with its ammo, beside the one of the same name")
ok(L.eval("table.concat(SENT, ' ')") == "b|Ammo:+10 b|Herb:+2 b|Key:+1 b|gunA:+1@1/75*2", "the other player's box hears the same")
ok(L.eval("TURNS[1] == true and TURNS[2] == false and #CFG.bal.shown") == 1, "the box is taken meanwhile, and one line on the screen")
L.execute("n = #SENT item('Coin', 1) X.room.heard(NOW) step(5)"); ok(L.eval("#BAG == 1 and #SENT == n"), "the message a second time: nothing more is taken")
fresh("MAX = 2"); L.execute(GO + "step()"); ok(L.eval("#BAG == 4 and all() == ALL and #SENT == 0"), "a full box: everything stays in the bag")
fresh("for i = 1, 200 do put('X' .. i, 1) end MAX = 999"); L.execute(GO + "step()"); ok(L.eval("#BAG == 4 and all() == ALL"), "a box too long to be checked: everything stays in the bag")
for what, w in (("Ammo", "a box that takes a wrong number"), ("gunA", "a gun whose ammo comes out wrong"), ("Ammo!", "a box that fails")):
    fresh(f"WEIRD = '{w and what}'"); L.execute(GO + "step()"); ok(L.eval("#BAG == 1 and all() == ALL and X.count().Ammo ~= 11"), w + ": put right, that thing stays in the bag, the rest goes")
fresh("STUCK = 'Ammo'"); L.execute(GO + "step()"); ok(L.eval("all() == ALL and X.count().Ammo == nil"), "a bag that does not give it: taken out of the box again")
fresh("STORE.Key = false item('Candle_Lighted', 1)"); L.execute(GO + "step()"); ok(L.eval("#BAG == 2 and all()") == L.eval("ALL"), "what the box may not hold and the room's candle stay")
fresh(); L.execute(GO + "GUARD = 'a cutscene is playing' step(3) item('Balloon', 1) GUARD = nil step()"); ok(L.eval("#BAG == 1 and BAG[1].it.ItemDataID") == "Balloon", "found in the room while it waited: stays")
for name, on, off in (("a scene", "GUARD = 'x'", "GUARD = nil"), ("a menu", "CFG.menu.open = true", "CFG.menu.open = nil"), ("down", "DOWN = true", "DOWN = nil"), ("somebody at the box", "AT = 1", "AT = nil"), ("aiming", "ACT = 7", "ACT = 0"), ("still outside", "state.local_pos.x = 55.5", "state.local_pos.x = 50"), ("their change waits", "X.pending[1] = {}", "X.pending[1] = nil")):
    fresh(); L.execute(GO + on + " step(20)"); a = L.eval("#BAG == 4"); L.execute(off + " step()"); ok(a and L.eval("#BAG == 0"), name + ": waited, then done")
fresh(); L.execute(GO + "GUARD = 'x' step(130) GUARD = nil step(5)"); ok(L.eval("#BAG") == 4, "120 s in the room and never free: left alone")
fresh(); L.execute(GO + "GUARD = 'x' step(2) CFG.busy.busy = true step(3) CFG.busy.busy = nil GUARD = nil step(5)"); ok(L.eval("#BAG") == 0, "a load in the middle, the room still on: done after it (13.179; was forgotten)")
fresh(); L.execute(GO + "NOW = NOW + 1 X.room.tick(NOW) CFG.busy.busy = true run() CFG.busy.busy = nil"); ok(L.eval("#BAG") == 4, "a load between the look and the move: nothing is touched")
fresh(); L.execute("X.room.heard(NOW) step(62)"); ok(L.eval("#BAG == 4 and X.room.due == nil"), "the room was never begun here: left alone")
fresh("BAG = {}"); L.execute("FL.c03_4_Main_LucasEventStart = true step(10)"); ok(L.eval("#SENT == 3 and SENT[1]") == "e|1", "an empty bag as the scene begins: told, three times in 4 s")
fresh(); L.execute("FL.c03_4_Main_LucasEventStart = true step(10)"); ok(L.eval("#SENT") == 0, "a full bag: not told")
fresh("BAG = {} X.room.forget() FL.c03_4_Main_LucasEventStart = true"); L.execute("step(10)"); ok(L.eval("#SENT") == 0, "a save from inside the room: not told")
# --- changes that waited over a load of both
L = LuaRuntime(); L.execute(BASE + " X = { n = {}, pending = {} } CFG.retry = { shared_at = 50 } CFG.together = {}"); L.execute(cut("function X.forget_old(now)", "function X.update(now)"))
L.execute("X.pending = { { at = 40 }, { at = 60 } } X.forget_old(70)"); ok(L.eval("#X.pending") == 2, "no load since: kept")
L.execute("CFG.busy.ended_at = 65 X.forget_old(70)"); ok(L.eval("#X.pending == 1 and X.pending[1].at") == 60, "both went back to the save: what came before it is dropped, what came after stays")
L.execute("X.pending = { { at = 66 } } CFG.busy.ended_at = 80 X.forget_old(90)"); ok(L.eval("#X.pending") == 1, "only my game loaded: kept")
raise SystemExit(1 if bad else 0)
