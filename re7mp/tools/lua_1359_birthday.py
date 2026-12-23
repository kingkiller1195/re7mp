# Checks of 13.59's birthday room (winding key, clown, bomb, the watcher of the cake) against machines built like the level files' own: py -3.12 tools/lua_1359_birthday.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW = 100 os.clock = function() return NOW end NOTES, NAMED, SENT, FLAG, POINTED, HAVE = {}, {}, {}, {}, 0, 0 function say(t) NOTES[#NOTES + 1] = t end tracer = { crumb = function() end }
  function net_send(k, t) SENT[#SENT + 1] = t end function net_on() end function peer_present() return HERE ~= false end function as_text(v) return v end
  sdk = { typeof = function(t) return t end, find_type_definition = function() return nil end } state = { role = "joiner", local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 1, y = 0, z = 1 } }
  -- an object: only the methods it has, anything else is an error; children in order
  function O(name, comps, kids) local o = { name = name, comps = comps or {}, kids = kids or {}, on = true } local t = { o = o } o.t = t
    for i, k in ipairs(o.kids) do k.t.up = t k.t.nxt = o.kids[i + 1] and o.kids[i + 1].t end for _, c in pairs(o.comps) do c.go = o end
    function o:call(m, v) if m == "get_Transform" then return t elseif m == "get_Name" then return name elseif m == "set_UpdateSelf" then assert(type(v) == "boolean") o.on = v elseif m == "getComponent(System.Type)" then return o.comps[v] else error("GameObject has no " .. m) end end
    function t:call(m) if m == "get_GameObject" then return o elseif m == "get_Child" then return o.kids[1] and o.kids[1].t elseif m == "get_Next" then return t.nxt elseif m == "get_Position" then return { x = 0, y = 0, z = 0 } else error("Transform has no " .. m) end end
    NAMED[name] = o return o end
  -- a machine: state > the state that follows by itself (false: it waits)
  function M(at, steps) local f = { at = at, steps = steps, been = {}, refs = 0 } function f:add_ref() f.refs = f.refs + 1 end function f:release() f.refs = f.refs - 1 end
    function f:call(m, n) if m:find("^hasState") then return steps[n] ~= nil elseif m == "setCurrentState(System.String)" then if steps[n] ~= nil then f.at = n f.been[#f.been + 1] = n end elseif m:find("^getCurrentState") then return f.at elseif m == "get_GameObject" then return f.go else error("Fsm has no " .. m) end end
    function f:step() local n = steps[f.at] if n then f.at = n f.been[#f.been + 1] = n end end function f:run() while steps[f.at] do f:step() end return table.concat(f.been, ">") end return f end
  function scene_object() return { call = function(_, m, n) assert(m == "findGameObject(System.String)") return NAMED[n] end } end
  INV = { call = function(_, m, id, n, b) if m == "hasItem" then return HAVE > 0 elseif m == "reduceItem" then assert(TURN, "taken out of the bag from the frame") assert(id == "SpringCoil" and n == 1 and b == false) HAVE = HAVE - 1 return true end error(m) end }
  LOCKED, PLAYING = false, false PO = { call = function(_, m, v, l) if m == "get_isPlayerNoneOperatable" then return LOCKED elseif m:find("^switch") then assert(v == true and l == 0) if m:find("Player") == 7 then LOCKED = false end else error(m) end end }
  PLAYER = O("Pl0000", { ["app.Inventory"] = INV, ["app.PlayerOrder"] = PO, ["app.GameEventActionController"] = { call = function(_, m) assert(m == "get_isPlay") return PLAYING end } }) function player_object() return PLAYER end
  items = { have_count = function(id) assert(id == "SpringCoil") return HAVE, true end } function turn() TURN = true local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end TURN = false end
  GS = { n = {}, m = {}, their_from = {}, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, LATER_S = 120, END_KEEP_S = 900, FLAG_S = 8, flag_at = -100, to_spend = {}, note = function(t) NOTES[#NOTES + 1] = t end, mend_tick = function() end, tv_tick = function() end }
  CFG = { gsync = GS, marg = { jobs = {} }, guard = { why = function() return nil end }, jackdo = { flag = function(n) return FLAG[n] end }, molded = { find_comp = function(go, ty) assert(go.comps, "not a GameObject") return go.comps[ty] end }, busy = {},
    anchor = { on = true, buttons = true, ready = function() return STANDIN ~= false end, retarget = function(c, key) assert(c:call("get_GameObject")) POINTED = POINTED + 1 CFG.anchor.event = { key = key } return 2 end } }'''
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True); new = L.execute; new(BASE); new(cut("function items.take_out(", "\nitems.add_copy"))
    new(cut("GS.RUN_ON = {", "\n-- (13.54) the safe's door")); new(cut("function GS.flag_tick(", "\n-- the player's parts under the TV chair")); new(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine"))
    new("function GS.scene_door() return false end"); new(cut("function GS.full(", "\n-- (13.51) WHICH UNNAMED")); new(cut("function GS.child(go, name)", "\nlocal function release(r)")); new(cut("function GS.serve(key, list, now)", "\nfunction GS.apply(now)"))
    new(cut("CFG.bday = { on = true", "\nfunction CFG.statue.update(now)")); new("CFG.bday.arm_tick = function() end")
    new('''Q = {} function add(o) local f = o.comps["via.fsm.Fsm"] GS.m[o.name] = { fsm = f, go = o, name = o.name, st = f.at, since = NOW - 5 } return f end
      function told(name, from, to) local u = GS.run_on(name) return u ~= nil and GS.told_step(u, from, to) end
      function hear(name, from, to) assert(told(name, from, to), "the other game would not tell this") Q[name] = Q[name] or {} table.insert(Q[name], { from = from, to = to, at = NOW }) end
      function tick(s) for _ = 1, math.floor(s * 20 + 0.5) do NOW = NOW + 0.05 for _, r in pairs(GS.m) do if r.st ~= r.fsm.at then r.st, r.since = r.fsm.at, NOW end end
        for k, l in pairs(Q) do if #l > 0 then GS.serve(k, l, NOW) end end GS.flag_tick(NOW) CFG.bday.update(NOW) turn() assert(not CFG.bday.last_error, CFG.bday.last_error) end end''')
    return L

# 1. the winding key
BARREL = '''B = add(O("sm1810_CoilSpring_DetailSearchItem", { ["via.fsm.Fsm"] = M("Init", { Init = false, Rot = false, getCoilSpring = false }) }))
  for _, n in ipairs({ "1040_Oil_More" }) do OIL = M("new state D148C5E6", { ["new state D148C5E6"] = false, ["new state 2245334"] = "new state EC58F1BD", ["new state EC58F1BD"] = "new state 5EEE7178", ["new state 5EEE7178"] = false }) O(n, { ["via.fsm.Fsm"] = OIL }) end'''
def state_ok(L): L.execute("GS.state = function(f) local s = f.at:gsub('[^%w_]', '') return s end"); return L
L = state_ok(game()); L.execute(BARREL + ' hear("sm1810_CoilSpring_DetailSearchItem", "Rot", "getCoilSpring") tick(0.1)')
ok(L.eval("B.at") == "getCoilSpring" and L.eval("OIL:run()") == "new state EC58F1BD>new state 5EEE7178", "they took the winding key: my oil runs, the step that hands a key to my player is passed")
L.execute("HAVE = 1 tick(4)"); ok(L.eval("HAVE") == 0 and L.eval("CFG.bday.n.keys_taken_back") == 1, "a key that came all the same is taken out of my bag, once"); L.execute("tick(20)"); ok(L.eval("HAVE") == 0, "and never again")

# 2. the clown
CLOWN = '''COIL = M("InteractTest_CoilSet", { InteractTest = false, SelectSuccess = "InteractPause2", InteractPause2 = "StateCheck_Pen", StateCheck_Pen = "AirWrite", AirWrite = false, InteractTest_CoilSet = false, EndState = false })
  CO = O("Fsm_InventorySelect1_Coil", { ["via.fsm.Fsm"] = COIL }) add(CO) DOLL = M("InteractTest", { InteractTest = false, Interact_Written_Word = "GlobalVariable", GlobalVariable = false, InteractEventSet = "StateCheck", InteractEventSet_v1 = "StateCheck", StateCheck = false })
  add(O("sm1685_TattooDoll_ItemSetGimmick", { ["via.fsm.Fsm"] = DOLL }, { O("Interact_Written_Word"), CO })) GUARD = M("new state 5EB269E2", { ["new state 5EB269E2"] = false, StateEnd = false }) O("1040_GuardTattoo", { ["via.fsm.Fsm"] = GUARD }) D = "sm1685_TattooDoll_ItemSetGimmick"'''
L = state_ok(game()); L.execute(CLOWN); ok(not L.eval('told(D, "InteractTest", "Interact_Written_Word")') and L.eval('told(D, "GlobalVariable", "InteractEventSet_v1")'), "the writing is told by the step that says whose version it is")
L.execute('hear(D, "GlobalVariable", "InteractEventSet_v1") tick(0.5)'); ok(L.eval("DOLL:run()") == "InteractEventSet_v1>StateCheck" and L.eval("POINTED") == 1, "the clown writes here too, on the stand-in")
ok(L.eval("COIL.at") == "EndState" and L.eval("GUARD.at") == "StateEnd", "its key can not be pressed here meanwhile, and my guard does not show an arm without writing")
L = state_ok(game()); L.execute(CLOWN + ' STANDIN = false hear(D, "GlobalVariable", "InteractEventSet") tick(10)'); ok(L.eval("DOLL.at") == "InteractTest" and L.eval("COIL.at") == "InteractTest_CoilSet", "no stand-in: nothing is done, I can still use it myself")
L = state_ok(game()); L.execute(CLOWN + ' DOLL.at = "InteractEventSet_v1" hear(D, "GlobalVariable", "InteractEventSet_v1") tick(1)'); ok(L.eval("#DOLL.been") == 0 and L.eval("POINTED") == 0, "both pressed at once: mine goes on")
L = state_ok(game()); L.execute(CLOWN + ' hear("Fsm_InventorySelect1_Coil", "StateCheck_Pen", "AirWrite") tick(1)'); ok(L.eval("COIL.at") == "AirWrite", "they turn its key: it waves here too")
L = state_ok(game()); L.execute(CLOWN + ' COIL.at = "InteractTest" hear("Fsm_InventorySelect1_Coil", "StateCheck_Pen", "AirWrite") tick(1) COIL.at = "SelectSuccess" COIL:run() COIL.been = {} tick(1) COIL.at = "InteractTest_CoilSet" tick(10)')
ok(L.eval("#COIL.been") == 0, "the key's own first wave is not played a second time")

# 3. the bomb
BOMB = '''FALL = M("ItemOn", { MotionPlay = "InterctON", InterctON = "ItemOn", ItemOn = false, wait = "Motion", Motion = "EndState", EndState = false, Finish = false }) LYING = O("sm2130_Timebomb_Get") add(O("sm2130_Timebomb_FallingGet", { ["via.fsm.Fsm"] = FALL }, { LYING }))
  READY = M("new state 10856386", { ["new state 10856386"] = false, AdvancedEnd = "new state 596F08E", ["new state 596F08E"] = "StateEnd", StateEnd = false }) add(O("1280_BumbGetDoorIntearactOn", { ["via.fsm.Fsm"] = READY }))
  WALL = M("BombGetState", { StartState = false, BombGetState = false, InteractEvent_Remove1 = false, Message = false, Remove_sm9324 = false, StateCheck_Remove_sm9324 = "BombSoundStart", BombSoundStart = "RemoveEvent_Start", RemoveEvent_Start = false, BombEvent_Start = "BumbIn", BumbIn = false, BumbSet = false, EndState = false })
  add(O("sm2144_BrokenSecretDoor01A_GimmickDoor", { ["via.fsm.Fsm"] = WALL })) CLOCK = M("Count", { Count = false, ["new state BF68B2E1"] = false, ["new state 47C7E143"] = false, Transfer = false }) O("1280_BumbTimeCountStart", { ["via.fsm.Fsm"] = CLOCK })
  F, W, R = "sm2130_Timebomb_FallingGet", "sm2144_BrokenSecretDoor01A_GimmickDoor", "1280_BumbGetDoorIntearactOn"'''
L = state_ok(game()); L.execute(BOMB + ' FALL.at = "InterctON" hear(F, "ItemOn", "wait") tick(1) FALL.at = "ItemOn" tick(0.3)'); ok(L.eval("FALL.at") == "ItemOn", "they were very quick: my clock first gets to see the bomb lying there")
L.execute("tick(1)"); ok(L.eval("FALL:run()") == "wait>Motion>EndState", "then it goes the way it goes when it is taken")
L.execute('hear(R, "newstate596F08E", "StateEnd") tick(1)'); ok(L.eval("READY:run()") == "AdvancedEnd>new state 596F08E>StateEnd", "told by its last step only: my wall is made ready all the same")
L.execute('hear(W, "BombGetState", "BombSoundStart") tick(0.1) WALL:run() tick(1)'); ok(L.eval("WALL.at") == "RemoveEvent_Start" and L.eval("POINTED") == 1, "they put it in: the plate comes off here, by the stand-in")
L.execute('CFG.anchor.event = nil tick(0.1)'); ok(L.eval("POINTED") == 2, "the first move ends and lets go: the parts are the stand-in's again before the second one")
L.execute('FLAG.BumbTimeSafe = true WALL.at = "BumbIn" tick(5) WALL.at = "BumbSet" WALL.been = {} CFG.anchor.event = nil tick(40)'); ok(L.eval("WALL.at") == "BumbSet" and L.eval("#WALL.been") == 0 and L.eval("POINTED") == 2, "it is in: left alone, nothing is pointed any more")
ok(L.eval("LYING.on") is True and L.eval("CFG.bday.n.keys_taken_back") is None, "nothing else is touched")
for at in ("BombGetState", "StartState", "RemoveEvent_Start"):
    L = state_ok(game()); L.execute(BOMB + f' STANDIN = false WALL.at = "{at}" FLAG.BumbTimeSafe = true tick(15)'); ok(L.eval("WALL.at") == at, f"no stand-in, my wall in {at}: it gets its time"); L.execute("tick(7)"); ok(L.eval("WALL.at") == "BumbSet", "then the bomb counts here too (no wall that stays shut)")
L = state_ok(game()); L.execute(BOMB + ' WALL.at = "StartState" FLAG.BumbTimeSafe = true FLAG.c03_4_Main_CakeBomb_DoorOpen = true tick(60)'); ok(L.eval("WALL.at") == "StartState", "a save from after it: left alone")
L = state_ok(game()); L.execute(BOMB + ' hear(F, "ItemOn", "wait") tick(1) FALL:run() LYING.on = false tick(5) CLOCK.at = "new state 47C7E143" tick(0.3)'); ok(L.eval("LYING.on") is True and L.eval("CLOCK.refs") == 0, "nobody put it in: it goes off here as well, nobody is left alive in the shut room")
L = state_ok(game()); L.execute(BOMB + ' hear(F, "ItemOn", "wait") tick(1) FALL:run() LYING.on = false FLAG.BumbTimeSafe = true tick(5) CLOCK.at = "new state 47C7E143" tick(0.3)'); ok(L.eval("LYING.on") is False, "it is in the wall: the one that lay here stays off")

# 4. the watcher of the cake
CAKE = '''CAKE = M("CandleStart1", { CandleStart1 = false, ["new state 3B2A837F"] = false, ["new state A1920754"] = false, BombEnd = false }) CFG.bday.theirs("sm1779_Cake01A_Explosion<c03@41.0", "CandleStart1", CAKE, NOW)'''
L = state_ok(game()); L.execute(CAKE + ' LOCKED = true tick(4)'); ok(L.eval("LOCKED") is True, "a lock from something else before the cake's step: left alone")
L.execute('CAKE.at = "new state A1920754" PLAYING = true tick(1)'); ok(L.eval("LOCKED") is True, "a scene of my own plays: left alone"); L.execute("PLAYING = false tick(0.1)"); ok(L.eval("LOCKED") is False and L.eval("CAKE.refs") == 0, "the cake's step locked me for their candle: free at once")
L.execute("LOCKED = true tick(30)"); ok(L.eval("LOCKED") is True, "once only")

# 5. the clown's lock without the key (the net of the shared keys)
L = state_ok(game()); L.execute("CFG.sflags = {} CFG.iuse = { on = true, out = {}, pend = {}, menu_hooks = function() end, state_now = function(f) return f.at end, key_of = function() return 'k' end } CFG.miawalk = { flag = function(n) return FLAG[n] end } CFG.door = { NEVER = {} } CFG.mold = { items = function(a) return a end }")
L.execute(cut("CFG.sharedkey = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (12.11) BUTTON PRESSES"))
L.execute('''local function ty(o, n) o.get_type_definition = function() return { get_full_name = function() return n end } end return o end
  C = ty(M("InteractTest", { InteractTest = false, InventoryItemSelect = false, SelectSuccess = "AirWrite", AirWrite = "InteractTest_CoilSet", InteractTest_CoilSet = false }), "via.fsm.Fsm") REACT = ty({ add_ref = function() end }, "app.ItemSelectReaction")
  local o = O("Fsm_InventorySelect1_Coil", { ["via.fsm.Fsm"] = C }) local old = o.call o.call = function(s, m, v) if m == "get_Components" then return { C, REACT } end return old(s, m, v) end o.get_address = function() return 5 end
  sdk.to_managed_object = function() return { call = function() return o end } end K = CFG.sharedkey function go(s) for _ = 1, s * 10 do NOW = NOW + 0.1 K.update(NOW) end end
  function press() C.at = "InventoryItemSelect" return K.pressed(1) end''')
L.execute("go(8)"); ok(L.eval("press()") is False, "nobody has the winding key yet: the game's own menu"); L.execute("C.at = 'InteractTest' FLAG.OlicanInteract = true HAVE = 1 go(8)"); ok(L.eval("press()") is False, "I have it: the game's own menu")
L.execute("C.at = 'InteractTest' HAVE = 0 go(100)"); ok(L.eval("C.at") == "InteractTest", "the other player has it and is here: standing about does nothing"); ok(L.eval("press()") is True, "a press uses theirs, no empty menu")
L.execute("go(1)"); ok(L.eval("C.been[1]") == "SelectSuccess" and L.eval("#CFG.iuse.out") == 1 and L.eval("CFG.iuse.out[1].id") == "SpringCoil", "the clown gets it, and it is told as an item use"); L.execute("C:run() C.been = {} go(100)"); ok(L.eval("#C.been") == 0, "once")
L.execute("C.at = 'InteractTest' K.taken('SpringCoil', 'x', 0, 0, 0, false) HERE = false go(35)"); ok(L.eval("C.been[1]") == "SelectSuccess" and L.eval("K.took.SpringCoil.done") is True, "the holder is gone: it is fitted for whoever stands there")
L.execute('HERE = true HAVE = 1 CFG.bday.theirs("Fsm_InventorySelect1_Coil<sm1685", "SelectSuccess", C, NOW) tick(2)'); ok(L.eval("HAVE") == 0, "the one I carried is used up when the other player used it")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
