# Checks of build 13.54, the morgue's cooler, the grate and the two shared keys, against a small stand-in of the game: py -3.12 tools/lua_1354_morgue.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''SENT = {} NOW = 100 FLAG = {} HERE = true os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t end function net_on() end function say() end
    function peer_present() return HERE end tracer = { crumb = function() end } sdk = { typeof = function(n) return n end } state = {} function scene_object() return SCENE end
    CFG = { mold = { items = function(a) return a end }, busy = { busy = false }, sflags = { not_now = function() return nil end }, flow = {}, miawalk = { flag = function(n) return FLAG[n] end } }'''

# 1. the key's tray: it rests in NotOpenInteract; "Open" leads to OpenInteract by itself, the press opens it
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(BASE); L.execute("function as_text(v) return tostring(v) end")
L.execute(cut("CFG.tray = {", "\nCFG.gtl = {"))
L.execute(cut("do\nlocal T, GT, U = CFG.tray, CFG.gtl, CFG.unstick\n", "\n----------------------------------------------------------------------------------------------\n-- the saved story timelines (the bathtub)") + "end")
L.execute('''ST, PRESSED, PUT, KEY = "NotOpenInteract", 0, 0, "sm1750_MoldedTray01A_ItemTray@1.0,2.0,3.0"
    local tray = { fsm = { call = function(_, m, a) if m:find("^getCurrent") then return ST end PUT = PUT + 1 ST = a == "Open" and "OpenInteract" or a end },
        isf = { call = function() PRESSED = PRESSED + 1 if ST == "OpenInteract" then ST = "OpenEnd" end end } }
    CFG.tray.find = function() return { [KEY] = tray } end
    function tick(n) for _ = 1, n do NOW = NOW + 0.5 CFG.tray.update(NOW) end end''')
st = lambda: L.eval("ST")
L.execute("tick(4) CFG.tray.on_message('t|OpenEnd||' .. KEY, NOW) tick(60)"); ok(st() == "NotOpenInteract" and L.eval("PRESSED") == 0, "the puzzle not solved here and the story not past it: the tray is left alone")
L.execute("FLAG.c03_2_Main_OpenTrayInWorkshopKey = true tick(8)"); ok(st() == "NotOpenInteract", "the game's own check gets some seconds first")
L.execute("tick(20)"); ok(st() == "OpenEnd" and L.eval("PUT") == 1 and L.eval("PRESSED") == 1, "then it is half opened once and pressed once")
L.execute("tick(30)"); ok(L.eval("PRESSED") == 1 and L.eval("#SENT") == 0 and L.eval("next(CFG.tray.want)") is None, "nothing more, and nothing told back")
L.execute("ST = 'OpenInteract' CFG.tray.last = {} tick(4) CFG.tray.on_message('t|OpenEnd||' .. KEY, NOW) tick(4)"); ok(st() == "OpenEnd" and L.eval("PUT") == 1, "half open already: only the press (13.53)")
L.execute("ST = 'OpenInteract' tick(30) SENT = {} ST = 'OpenEnd' tick(20)"); ok(L.eval("#SENT") == 1, "opened by my own press: told once")

# 2. the grate
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(BASE); L.execute('''CFG.gsync = { n = { later_expired = 0 }, LATER_S = 120, END_KEEP_S = 600, SCENE_WAIT_S = 60, FOLLOW_S = 5, m = {} } GS = CFG.gsync GS.notes = {} function GS.note(t) GS.notes[#GS.notes + 1] = t end
    function GS.state(f) return f.st end function GS.put(f, s) f.st = s f.puts = (f.puts or 0) + 1 return true end function GS.end_only() end function GS.jack_follow() end function GS.scene_door() end
    TRIGGER = { on = true, call = function(s, m, v) if m == "set_UpdateSelf" then s.on = v end end } LOADED = true SCENE = { call = function(_, m, n) return LOADED and (n == "400_Active_MoldeadSpawn_Souko" or n == "400_MoldeadSpawn_Souko") and TRIGGER or nil end }''')
row = cut('    { pat = "^sm9435_DuctCover01A_FallwithEM$"', "\n}\n")
L.execute("GS.RUN_ON = {" + row + "}")
L.execute(cut("function GS.ran_out(u, st)", "\n-- the player's parts under the TV chair")); L.execute(cut("function GS.run_on(name)", "\n-- (12.154, the owner: \"marguerite first encounter")); L.execute(cut("function GS.serve(key, list, now)", "\n    local cur = GS.state(r.fsm)") + "return GS.serve_run(key, r, list, now, GS.run_on(nm)) end")
L.execute('''K = "x/sm9435_DuctCover01A_FallwithEM" function hear() Q = { { from = "StartState", to = "GimmickStart", at = NOW } } end function serve() if #Q > 0 then GS.serve(K, Q, NOW) end GS.spend_tick(NOW) end''')
L.execute("hear() for _ = 1, 600 do NOW = NOW + 1 serve() end"); ok(L.eval("#Q") == 1, "the hallway not loaded for ten minutes: the step is kept")
L.execute("F = { st = 'StartState' } GS.m[K] = { fsm = F, name = 'sm9435_DuctCover01A_FallwithEM' } serve()"); ok(L.eval("F.st") == "GimmickStart" and L.eval("F.puts") == 1, "loaded: it falls")
L.execute("NOW = NOW + 2 serve()"); ok(L.eval("TRIGGER.on") is False and L.eval("next(GS.to_spend)") is None, "my own trigger is spent: a key of my own does not make it fall again")
L.execute("F.st = 'EndState' hear() serve()"); ok(L.eval("F.puts") == 1, "their second message changes nothing")
L.execute("F2 = { st = 'EndState' } GS.m[K] = { fsm = F2, name = 'sm9435_DuctCover01A_FallwithEM' } TRIGGER.on = true hear() serve() NOW = NOW + 2 serve()"); ok(L.eval("F2.puts") is None and L.eval("TRIGGER.on") is True, "mine fell by itself: left alone")
L.execute("function late(role, wait) state.role = role F3 = { st = 'StartState' } GS.m[K] = nil TRIGGER.on = true hear() for _ = 1, wait do NOW = NOW + 1 serve() end GS.m[K] = { fsm = F3, name = 'sm9435_DuctCover01A_FallwithEM' } serve() NOW = NOW + 2 serve() return F3.st, TRIGGER.on end")
ok(L.eval("(function() local s, t = late('host', 300) return s == 'GimmickStart' and t == true end)()"), "13.56: the host comes five minutes later, the joiner's Molded was given up: it falls, the host's own trigger stays")
ok(L.eval("(function() local s, t = late('host', 20) return s == 'GimmickStart' and t == false end)()") and L.eval("(function() local s, t = late('join', 300) return s == 'GimmickStart' and t == false end)()"), "the host in time, or the joiner: spent as before")
L.execute("state.role = nil")
# 3. the two shared keys: the hatch key and the dissection room key
import re
names = src[src.index("items.SHARE_NAMES = {"):src.index("items.SHARE_NAMES_NOTE")]; code = re.sub(r"--[^\n]*", "", names)
ok("floordoorkey = true" in code and "workroomkey = true" in code and "masterkey" not in code, "the hatch key and the dissection room key are shared, the snake key is not (13.59: the scorpion and crow keys are: lua_1359_share.py)")
def keys():
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE)
    L.execute('''state.local_pos = { x = 0, y = 0, z = 0 } state.remote = { pos = { x = 50, y = 0, z = 0 } } DEAD, HAVE, READABLE = false, 0, true
    items = { removed = 0, have_count = function() return HAVE, READABLE end, remove_world = function(id, n) if KEYITEM.on then KEYITEM.on = false items.removed = items.removed + 1 end end }
    CFG.dw = { remote_dead = function() return DEAD end } CFG.iuse = { on = true, pend = {}, state_now = function(f) return f.st end, key_of = function() return "HATCH" end }
    CFG.door = { on = true, MSG = 13, NEVER = {}, get = function(o, n) return o:call(n) end, try = function(o, n) o:call(n) return true end, id_of = function() return "door-id" end, chapter = function() return 3 end }
    local function comp(ty, o) o.get_type_definition = function() return { get_full_name = function() return ty end } end return o end
    local function obj(name, x, comps) local o = { on = true, comps = comps } o.xf = { call = function(_, m) if m == "get_Position" then return { x = x, y = 0, z = 0 } elseif m == "get_Child" then return o.child end end }
        o.call = function(_, m) if m == "get_Transform" then return o.xf elseif m == "get_Components" then return comps elseif m == "get_Name" then return name elseif m == "get_UpdateSelf" then return o.on end end return o end
    LOCKED, HATCH = true, comp("via.fsm.Fsm", { st = "StartState", call = function(s, m, v) s.st = v end })
    local push = comp("app.DoorPush", { call = function(_, m) if m == "unlockDoor" then LOCKED = false end return LOCKED end })
    local door, leaf = obj("sm1727_FatherKeyDoor01A_ItemKeyLock", 100, {}), obj("Door", 100, { push }) door.child = { call = function(_, m) return m == "get_GameObject" and leaf or nil end }
    OBJ = { Fsm_KeyLockOpen = obj("Fsm_KeyLockOpen", 0, { HATCH, comp("app.ItemSelectReaction", {}) }), sm1727_FatherKeyDoor01A_ItemKeyLock = door }
    KEYITEM = obj("sm2050_workroomkey01A_Get", 105, {}) KEYITEM.on = false
    SCENE = { call = function(_, m, n) if m:find("^findGame") then return OBJ[n] end return { { call = function() return KEYITEM end } } end }
    function tick(n) for _ = 1, n do NOW = NOW + 1 CFG.sharedkey.update(NOW) end end''')
    L.execute(cut("CFG.sharedkey = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (12.11) BUTTON PRESSES")); return L
L = keys(); L.execute("tick(200)"); ok(L.eval("HATCH.st") == "StartState" and L.eval("#CFG.iuse.pend") == 0, "nobody found the hatch key yet: the hatch stays shut however long I stand there")
L.execute("FLAG.c03_1_Main_GetFloorDoorKey = true HAVE = 1 tick(200)"); ok(L.eval("#CFG.iuse.pend") == 0, "with the key in my hands nothing is opened for me")
L.execute("HAVE = 0 READABLE = false tick(200)"); ok(L.eval("#CFG.iuse.pend") == 0, "my inventory cannot be read: nothing is guessed")
L.execute("READABLE = true tick(50)"); ok(L.eval("#CFG.iuse.pend") == 0, "the other player has it and is here: time to come and open it"); L.execute("tick(20)")
ok(L.eval("#CFG.iuse.pend") == 1 and L.eval("CFG.iuse.pend[1].state") == "SelectSuccess" and L.eval("CFG.iuse.pend[1].key") == "HATCH", "after a minute at the shut hatch it is opened by the item use, once")
L.execute("tick(100)"); ok(L.eval("#CFG.iuse.pend") == 1, "not a second time while that one waits")
L = keys(); L.execute("FLAG.c03_1_Main_GetFloorDoorKey = true CFG.sharedkey.taken('FloorDoorKey', 'x', 0, 0, 0, true) tick(3) HERE = false tick(15)"); ok(L.eval("HATCH.st") == "StartState", "the holder's connection drops for a moment: nothing")
L.execute("tick(12)"); ok(L.eval("HATCH.st") == "SelectSuccess", "the holder left the game: opened after a few seconds at it, on my own player")
L = keys(); L.execute("FLAG.c03_1_Main_GetFloorDoorKey = true CFG.sharedkey.taken('FloorDoorKey', 'x', 0, 0, 0, true) tick(3) DEAD = true tick(28)"); ok(L.eval("#CFG.iuse.pend") == 1, "the holder is dead: the same")
L = keys(); L.execute("FLAG.c03_objective_FloorDoor_Open = true state.local_pos.x = 30 tick(60)"); ok(L.eval("#CFG.iuse.pend") == 0, "opened by the other player long ago, my older save has it shut, I am far: nothing plays")
L.execute("state.local_pos.x = 5 tick(12)"); ok(L.eval("#CFG.iuse.pend") == 1, "I come near: it opens by the story flag")
L.execute("CFG.iuse.pend = {} HATCH.st = 'EndState' tick(60)"); ok(L.eval("#CFG.iuse.pend") == 0, "open: left alone")
L = keys(); L.execute("state.local_pos.x = 101 FLAG.c03_2_Main_OpenTrayInWorkshopKey = true tick(50)"); ok(L.eval("LOCKED") is True, "the dissection room's door waits for the holder"); L.execute("tick(20)"); ok(L.eval("LOCKED") is True, "13.178: a minute is not enough while the other player is here and was not seen taking the key"); L.execute("tick(540)"); ok(L.eval("LOCKED") is False, "and opens after ten minutes at it")
L = keys(); L.execute("LOCKED = false tick(5)"); ok(L.eval("#SENT") == 0, "unlocked here, the other player elsewhere: silent")
L.execute("state.remote.pos.x = 98 tick(20)"); ok(1 <= L.eval("#SENT") <= 2 and L.eval("SENT[1]") == "unlock|door-id|3", "the other player comes near it: the unlock is told again")
L.execute("CFG.busy.busy = true tick(1) CFG.busy.busy = false LOCKED, SENT = true, {} tick(40)"); ok(L.eval("#SENT") == 0, "after a load with the door shut nothing is told")
L = keys(); L.execute("state.local_pos.x = 100 CFG.sharedkey.taken('WorkroomKey', 'sm2050_workroomkey01A_Get', 100, 0, 0, false) tick(5) KEYITEM.on = true tick(2)"); ok(L.eval("KEYITEM.on") is False and L.eval("items.removed") == 1, "the tray opens later, the key further out than told: it goes")
L.execute("CFG.busy.busy = true tick(1) CFG.busy.busy = false KEYITEM.on = true tick(5)"); ok(L.eval("KEYITEM.on") is True, "after a load the key of my own save stays")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)