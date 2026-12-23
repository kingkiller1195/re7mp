# Checks of build 13.59, the items that are one for both players (scorpion and crow key, the two statues, the lantern), the spider puzzle's gap and the fridges, against a small stand-in of the
# game: py -3.12 tools/lua_1359_share.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''SENT, SAID, NOW, FLAG, HERE, FILE = {}, {}, 100, {}, true, nil os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = k .. ":" .. t end function net_on() end
    function say(t) SAID[#SAID + 1] = t end function peer_present() return HERE end function as_text(v) return tostring(v) end tracer = { crumb = function() end } state = { local_pos = { x = 0, y = 0, z = 0 } }
    sdk = { typeof = function(n) return n end } NAMED, LIST = {}, {} json = { load_file = function() return FILE end, dump_file = function(_, t) FILE = t end }
    function scene_object() return { call = function(_, m, n) if m:find("^findComp") then return LIST[n] or {} end assert(m == "findGameObject(System.String)", m) return NAMED[n] end } end
    CFG = { mold = { items = function(a) return a end }, busy = { busy = false }, sflags = { not_now = function() end }, flow = {}, miawalk = { flag = function(n) assert(type(n) == "string", "a flag without a name") return FLAG[n] end } }
    local id = 0
    function comp(ty, o) id = id + 1 local a = id o.get_type_definition = function() return { get_full_name = function() return ty end } end o.get_address = function() return a end o.add_ref = function() end return o end
    function obj(name, x, y, z, parent, comps) id = id + 1 local o = { id = id, on = true, kids = {} } o.get_address = function() return o.id end
        o.xf = { call = function(s, m) if m == "get_Position" then return { x = x, y = y, z = z } elseif m == "get_Parent" then return parent and parent.xf elseif m == "get_GameObject" then return o
            elseif m == "get_Child" then return o.kids[1] and o.kids[1].xf elseif m == "get_Next" then return o.nx and o.nx.xf end error("a Transform has no " .. m) end }
        o.call = function(_, m) if m == "get_Transform" then return o.xf elseif m == "get_Components" then return comps or {} elseif m == "get_Name" then return name elseif m == "get_UpdateSelf" then return o.on end error("a GameObject has no " .. m) end
        if parent then if #parent.kids > 0 then parent.kids[#parent.kids].nx = o end parent.kids[#parent.kids + 1] = o end
        for _, c in ipairs(comps or {}) do c.go = o end NAMED[name] = NAMED[name] or o return o end
    -- a level machine: only the states it really has can be set
    function machine(st, has) return comp("via.fsm.Fsm", { st = st, puts = 0, call = function(s, m, v) if m == "get_GameObject" then return s.go elseif m:find("^getCurrent") then return s.st elseif m:find("^hasState") then return has:find(" " .. v .. " ", 1, true) ~= nil
        elseif m:find("^setCurrent") then assert(has:find(" " .. v .. " ", 1, true), "no state " .. tostring(v)) s.puts = s.puts + 1 s.st = v return end error("no " .. m) end }) end
    function push(id) return comp("app.DoorPush", { locked = true, id = id, call = function(s, m) if m == "unlockDoor" then s.locked = false elseif m == "get_isLocked" then return s.locked elseif m == "get_GameObject" then return s.go else error("no " .. m) end end }) end'''
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE); return L

# 1. which items
L = game(); L.execute("items = { personal = true }"); L.execute(cut("items.SHARE_NAMES = {", "\n-- (13.54, 23 Dec) DISCARDED FUEL IS ONE CAN"))
S, P = L.eval("items.name_shared"), L.eval("items.is_personal")
ok(all(S(i) and not P(i, 4) for i in ("CabinKey", "MorgueKey", "TalismanKey", "SilhouettePazzlePiece", "SilhouettePazzlePieceOldHouse", "Lantern")), "scorpion key, crow key, eagle, spider and lantern: one for both, nobody's own")
ok(P("Lantern_C", None) and P("Lighter_Z", None) and not S("Lantern_C") and not S("MasterKey"), "the DLC's lantern and lighter stay each player's own, the snake key is as before")

# 2. nobody gets stuck
def net(setup=""):
    L = game(); L.execute('''HAVE, DEAD, CH, THEIRS = {}, false, 5, 5
        items = { removed = 0, have_count = function(id) return HAVE[id] or 0, true end, remove_world = function() end }
        CFG.dw = { remote_dead = function() return DEAD end } CFG.story = { their_chapter = function() return THEIRS end }
        CFG.iuse = { on = true, pend = {}, state_now = function(f) return f.st or "" end, key_of = function() return "SCALE" end, menu_hooks = function() end }
        CFG.puzzle = { is_solved = function(st) return st:find("PauseStart", 1, true) == nil and (st:find("^Open") ~= nil or st:find("^StateCheck_Open") ~= nil) end }
        CFG.gsync = {} GS = CFG.gsync
        CFG.door = { on = true, MSG = 13, NEVER = {}, doors = {}, get = function(o, n) return o:call(n) end, try = function(o, n) o:call(n) return true end, id_of = function(o) return o.id end, chapter = function() return CH end }
        function door(name, id, x, z) local d = push(id) local top = obj(name, x, 0, z) obj("Door", x, 0, z, top, { d }) CFG.door.doors[id] = { d = d } return d end
        HALL, PLAY = door("sm2021_FatherKeyDoor03A_ItemKeyLockBoth", "hall", 0, 0), door("sm1755_FatherKeyDoor02A_ItemKeyLockInverse", "play", 50, 0)
        CROW1, CROW2 = door("sm0390_TalismanDoor01A_Key", "crow1", 0, 100), door("sm0390_TalismanDoor01A_Key", "crow2", 0, 200)
        B2 = door("sm1951_ShipDoor04B_GimmickOpen", "b2", 0, 700) CAB = machine("Default", " Default InventorySelect SelectSuccess DrawerOpen EndState ")
        obj("Fsm_InventorySelect", 0, 0, 600, obj("sm1581_Locker01A_Ch4KeyLock", 0, 0, 600), { CAB, comp("app.ItemSelectReaction", {}) })
        SCALE = push("scale") local top = obj("sm2067_LanternBalanceDoor01A_Open", 0, 0, 300, nil, { SCALE }) local item = obj("Item", 0, 0, 300, top)
        REACT = machine("StateCheck_Reaction", " SelectSuccess StateCheck_Reaction ") obj("ItemReaction", 0, 0, 300, item, { REACT, comp("app.ItemSelectReaction", {}) })
        STAND = " Open Open_PauseEnd Open_PauseStart SelectSuccess SelectSuccess_End "
        EAGLE, SPIDER = machine("Open_PauseStart", STAND), machine("Open_PauseStart", STAND) obj("sm9091_ShadowPuzzle02A_Gimmick", 0, 0, 400, nil, { EAGLE }) obj("sm9071_ShadowPuzzle01A_Up", 0, 0, 500, nil, { SPIDER })
        EPLAY, SPLAY = machine("State00", " State00 PuzzlePlay WallOpen State_Effect StateCheck cancel "), machine("State00", " State00 PuzzlePlay OpenDoor State_Effect StateCheck ")
        obj("100_sm9091_ShadowPuzzlePlay", 0, 0, 400, nil, { EPLAY }) obj("150_sm9071_ShadowPuzzle_Play", 0, 0, 500, nil, { SPLAY })
        function at(x, z) state.local_pos = { x = x, y = 0, z = z } end function tick(n) for _ = 1, n do NOW = NOW + 1 CFG.sharedkey.update(NOW) end end
        function load() CFG.busy.busy = true tick(1) CFG.busy.busy = false end function took(id) CFG.sharedkey.taken(id, "x", 0, 0, 0, true) end''')
    L.execute(cut("function GS.child(go, name)", "\nfunction GS.state(fsm)"))
    L.execute(cut("CFG.sharedkey = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (12.11) BUTTON PRESSES")); L.execute(setup); return L
L = net("tick(400)"); ok(L.eval("HALL.locked"), "nobody has found the scorpion key: its door stays shut however long I stand there")
L = net("took('MorgueKey') tick(50)"); ok(L.eval("HALL.locked"), "the other player has it and is here: time to come"); L.execute("tick(20)"); ok(not L.eval("HALL.locked") and L.eval("PLAY.locked"), "after a minute at the door it opens, the other scorpion door does not")
L = net("HAVE.MorgueKey = 1 tick(200)"); ok(L.eval("HALL.locked"), "with the key in my bag nothing is opened for me")
L = net("took('MorgueKey') tick(3) HERE = false tick(28)"); ok(not L.eval("HALL.locked"), "the holder left the game: some seconds at the door")
L = net("took('MorgueKey') tick(3) DEAD = true tick(28)"); ok(not L.eval("HALL.locked"), "the holder is dead: the same")
L = net("took('MorgueKey') tick(3) THEIRS = 6 tick(28)"); ok(not L.eval("HALL.locked"), "the holder is in another chapter: the same")
L = net("took('MorgueKey') tick(3) load() HERE = false at(50, 0) tick(100)"); ok(not L.eval("PLAY.locked"), "I go on alone from a save after the pickup: no flag of the story says so, the small file does")
kept = L.eval("FILE"); L2 = net(); L2.execute("FILE = { found = { MorgueKey = true } } HERE = false CFG.sharedkey.kept = nil tick(100)"); ok(kept.found.MorgueKey and not L2.eval("HALL.locked"), "the same after a restart of the game")
L = net("FILE = { found = { MorgueKey = true } } CH = 4 tick(15) CH = 5 HERE = false tick(150)"); ok(L.eval("HALL.locked") and L.eval("next(FILE.found)") is None, "a new game forgets it")
L = net("FILE = 'broken' HERE = false tick(150)"); ok(L.eval("HALL.locked") and L.eval("CFG.sharedkey.last_error") is None, "a broken file is no error")
L = net("HAVE.MorgueKey = 1 tick(15) HAVE.MorgueKey = 0 HERE = false tick(100)"); ok(not L.eval("HALL.locked"), "I had it, the other player took it out of the box and left: it opens")
L = net("FLAG.c03_3_Main_TalismanKeyGet = true at(0, 200) tick(80)"); ok(L.eval("CROW1.locked") and not L.eval("CROW2.locked"), "two crow doors of one name: the one I stand at")
L.execute("SENT = {} state.render_pos = { x = 0, y = 0, z = 199 } tick(10)"); ok(L.eval("#SENT") >= 1 and L.eval("SENT[1]") == "13:unlock|crow2|5", "its unlock is told to the other player who comes to it")
L = net("took('CabinKey') at(0, 600) tick(50)"); a = L.eval("CAB.puts"); L.execute("tick(20)")
ok(a == 0 and L.eval("CAB.puts") == 0 and L.eval("CFG.iuse.pend[1].item") == "CabinKey", "13.75: the captain's locker, the holder is here: a minute's time, then by the item use")
L = net("took('CabinKey') tick(3) HERE = false at(0, 600) tick(28)"); ok(L.eval("CAB.st") == "SelectSuccess" and L.eval("B2.locked"), "the holder left: the locker opens after some seconds, the B2 door does not")
L = net("took('CabinKey') tick(3) HERE = false at(0, 700) tick(28)"); ok(not L.eval("B2.locked") and L.eval("CAB.puts") == 0, "the B2 door the same")
L = net("took('CabinKey') at(0, 600) CAB.st = 'InventorySelect' tick(200)"); ok(L.eval("CAB.puts") == 0 and L.eval("#CFG.iuse.pend") == 0, "not while my own item menu is open at the locker")
L = net("at(0, 600) tick(400)"); ok(L.eval("CAB.puts") == 0 and L.eval("#CFG.iuse.pend") == 0, "nobody has the key: it stays shut")
L = net("took('CabinKey') CAB.st = 'EndState' at(0, 600) tick(200)"); ok(L.eval("CAB.puts") == 0 and L.eval("#CFG.iuse.pend") == 0, "open already: left alone")
L = net("FLAG.c03_3_Main_GetLantern = true HERE = false at(0, 300) tick(66)"); ok(L.eval("REACT.st") == "SelectSuccess" and L.eval("SCALE.locked"), "the lantern's scale: its own machine takes it (the scale drops, then it unlocks by itself)")
L = net("FLAG.c03_3_Main_GetLantern = true at(0, 300) tick(66)"); ok(L.eval("REACT.puts") == 0 and L.eval("CFG.iuse.pend[1].item") == "Lantern", "with the other player here: by the item use, on the stand-in")
L = net("took('SilhouettePazzlePieceOldHouse') at(0, 500) tick(200)"); ok(L.eval("SPLAY.puts") == 0 and L.eval("SPIDER.puts") == 0, "the spider puzzle does not solve itself while the other player walks over")
L.execute("SPIDER.st = 'SelectSuccess_End' tick(350)"); ok(L.eval("SPIDER.puts") == 0 and L.eval("SPLAY.puts") == 0, "nor while they turn the piece")
L3 = net("took('SilhouettePazzlePieceOldHouse') at(0, 500) SPIDER.st = 'SelectSuccess_End' tick(650)"); ok(L3.eval("SPIDER.puts") + L3.eval("SPLAY.puts") > 0, "13.61: but not for ever: ten minutes at it opens it, their word can be lost")
L3 = net("HERE = false tick(150)"); a = L3.eval("HALL.locked"); L3.execute("tick(60)"); ok(a and not L3.eval("HALL.locked"), "13.61: alone, and nothing knows of the key: three minutes at the door")
L.execute("HERE = false tick(28)"); ok(L.eval("SPLAY.st") == "OpenDoor" and L.eval("SPLAY.puts") == 1 and L.eval("SPIDER.puts") == 0, "they leave in the middle of it: the game's own last step solves it")
L.execute("SPIDER.st = 'StateCheck_Open_PauseEnd' tick(200)"); ok(L.eval("SPLAY.puts") == 1, "never twice")
L = net("FLAG.c03_2_Main_GetPazzleObject = true HERE = false at(0, 400) EPLAY.st = nil tick(100)"); ok(L.eval("EAGLE.st") == "Open_PauseEnd", "the hall's script is not running: the wall itself opens")
L = net("FLAG.c03_2_Main_GetPazzleObject = true HERE = false at(0, 400) tick(66)"); ok(L.eval("EPLAY.st") == "WallOpen", "the eagle, found long ago by a player who is gone: the game's own last step (it sets the story's flag)")

# 3. the spider puzzle's gap, with the real item use
def use():
    L = game(); L.execute("POINTED, SOLVED = 0, false give = {}"); L.execute(cut("CFG.iuse = {", "\n-- (13.54, 23 Dec) THE NET UNDER THE TWO SHARED KEYS"))
    L.execute('''sdk.to_managed_object = function(a) return a end sdk.find_type_definition = function() end CFG.anchor = { on = true, buttons = true, n = {}, ready = function() return true end, retarget = function() POINTED = POINTED + 1 return 2 end }
        CFG.puzzle = { theirs = function() end, theirs_solved = function() return SOLVED end } CFG.jackdo = { flag = function(n) return n == "c03_2_Main_SolvePazzle" end } CFG.bday = { theirs = function() end } CFG.marg = { jobs = {} }
        CFG.sharedkey = { pressed = function() return false end } CFG.iuse.key_show = function() end
        function thing(name, room) local f = machine("Open_PauseStart", " Open Open_PauseEnd Open_PauseStart SelectSuccess SelectSuccess_End ")
            local c = comp("app.ItemSelectReaction", { get_field = function() end }) c.call = function(s, m) if m == "get_GameObject" then return s.go end end obj(name, -20, -3, 93, obj(room, 0, 0, 0), { f, c })
            LIST["app.ItemSelectReaction"] = { c } KEY = CFG.iuse.key_of(c) return f end
        function hear(item) CFG.iuse.on_message("i|SelectSuccess||" .. item .. "|" .. KEY, NOW) end
        function tick(s) for _ = 1, s * 10 do NOW = NOW + 0.1 CFG.iuse.update(NOW) if F.st == "SelectSuccess" then F.st = "SelectSuccess_End" end end end''')
    return L
L = use(); L.execute("F = thing('sm9071_ShadowPuzzle01A_Up', 'c03_OldHouse1FPuzzle01_dynamic') hear('SilhouettePazzlePieceOldHouse') tick(120)")
ok(L.eval("F.st") == "SelectSuccess_End" and L.eval("F.puts") == 1, "the host places the spider and turns it for two minutes: my wall waits, although the hall's flag is long on"); ok(L.eval("POINTED") == 0, "the gap behind the wall stays mine")
L.execute("SOLVED = true tick(3)"); ok(L.eval("F.st") == "Open_PauseEnd", "solved: it opens")
L = use(); L.execute("F = thing('sm0245_FuseBox01A_SetFuse', 'c01_Living01_dynamic') hear('Fuse') tick(3)"); ok(L.eval("POINTED") == 1, "the fuse box still plays on the stand-in")

# 4. the level scripts that ask for the scorpion key
L = game(); L.execute('''CFG.gsync = { n = { later_expired = 0 }, LATER_S = 120, END_KEEP_S = 600, SCENE_WAIT_S = 60, FOLLOW_S = 5, m = {} } GS = CFG.gsync function GS.note() end function GS.state(f) return f.st and (f.st:gsub("%s", "")) or nil end
    function GS.put(f, s) f:call("setCurrentState(System.String)", s) return true end function GS.end_only() end function GS.jack_follow() end function GS.scene_door() end
    ZONES = { ["400_Active_MoldeadSpawn_Souko"] = true, ["400_MoldeadSpawn_Souko"] = true } scene_object = function() return { call = function(_, m, n) if ZONES[n] == nil then return nil end return { call = function(_, m2, v) assert(m2 == "set_UpdateSelf") ZONES[n] = v end } end } end''')
rows = cut('    { pat = "^sm9435_DuctCover01A_FallwithEM$"', "\n}\n"); L.execute("GS.RUN_ON = {" + rows + "}")
L.execute(cut("function GS.ran_out(u, st)", "\n-- the player's parts under the TV chair")); L.execute(cut("function GS.run_on(name)", "\n-- (12.154, the owner: \"marguerite first encounter")); L.execute(cut("function GS.serve(key, list, now)", "\n    if GS.end_only(nm) then -- (12.101)") + "end")
L.execute('''TEST = " new state E8787EC8 new state 519587A " function row(name, st, has, from, to) local f = machine(st, has) GS.m["-/" .. name] = { fsm = f, name = name } local q = { { from = from, to = to, at = NOW } }
    for _ = 1, 5 do NOW = NOW + 1 if #q > 0 then GS.serve("-/" .. name, q, NOW) end GS.spend_tick(NOW) end return f.st, f.puts end''')
for n in ("400_Active_Rouka_Mimicry", "400_Active_MoldeadSpawn_Souko"):
    ok(L.eval(f"row('{n}', 'new state E8787EC8', TEST, 'newstateE8787EC8', 'newstate519587A')") == ("new state 519587A", 1), f"{n}: the holder's step is done here")
    ok(L.eval(f"row('{n}', 'new state 519587A', TEST, 'newstateE8787EC8', 'newstate519587A')")[1] == 0, "  both hold a key (an old save): mine is done already, not again")
OLD = "' State00 StateEnd AdvancedEnd ActiveOff '"
ok(L.eval(f"row('400_em3300_ActiveOff_AfterScorpionKeyGet', 'State00', {OLD}, 'State00', 'AdvancedEnd')") == ("AdvancedEnd", 1) and L.eval(f"row('400_em3300_ActiveOff_AfterScorpionKeyGet', 'StateEnd', {OLD}, 'State00', 'ActiveOff')") == ("AdvancedEnd", 1), "the old woman goes away here too")
L.execute("state.role = 'join'"); L.eval("row('sm9435_DuctCover01A_FallwithEM', 'StartState', ' StartState GimmickStart EndState ', 'StartState', 'GimmickStart')"); ok(L.eval("ZONES['400_Active_MoldeadSpawn_Souko'] == false and ZONES['400_MoldeadSpawn_Souko'] == false"), "the duct cover has fallen for the other player: my zone and its script are off, it does not fall twice")

# 5. the fridges, by state
def fridge(st="Gimmick_Open_PauseStart"):
    L = game(); L.execute(cut("CFG.tray = {", "\nCFG.gtl = {")); L.execute(cut("do\nlocal T, GT, U = CFG.tray, CFG.gtl, CFG.unstick\n", "\n----------------------------------------------------------------------------------------------\n-- the saved story timelines (the bathtub)") + "end")
    L.execute(f'''CFG.intr = {{ mine_pressed = {{}} }}
        F = machine("{st}", " Gimmick_Slightly_Open_PauseStart Gimmick_Slightly_Open Gimmick_Open_PauseEnd Gimmick_Close Gimmick_Open_PauseStart Gimmick_Open ")
        local body = obj("sm0097_Refrigerator01A_HorrorEvent", 21, 1, 8, nil, {{ F }}) local l = {{}}
        for _, n in ipairs({{ "Open", "Close" }}) do local g = obj("InteractSendFsm_" .. n, 21, 1, 8, body) l[#l + 1] = {{ call = function(_, m) assert(m == "get_GameObject", m) return g end }} end LIST["app.InteractSendFsm"] = l
        function tick(n) for _ = 1, n * 2 do NOW = NOW + 0.5 CFG.tray.update(NOW) if F.st == "Gimmick_Open" or F.st == "Gimmick_Slightly_Open" then F.st = "Gimmick_Open_PauseEnd" elseif F.st == "Gimmick_Close" then F.st = "Gimmick_Open_PauseStart" end end end
        function press(n) CFG.intr.mine_pressed["InteractSendFsm_" .. n .. "<sm0097_Refrigerator01A_HorrorEvent@22.1,1.1,8.6"] = NOW end tick(3)'''); return L
L = fridge("Gimmick_Slightly_Open_PauseStart"); L.execute("press('Open') F.st = 'Gimmick_Slightly_Open' tick(3)"); ok(L.eval("#SENT") == 1 and L.eval("SENT[1]").startswith("32:t|OpenEnd|"), "I open the kitchen fridge: where it came to rest is told once"); M = L.eval("SENT[1]")[3:]
L = fridge("Gimmick_Slightly_Open_PauseStart"); L.execute(f"CFG.tray.on_message('{M}', NOW) tick(10)"); ok(L.eval("F.st") == "Gimmick_Open_PauseEnd" and L.eval("F.puts") == 1 and L.eval("#SENT") == 0, "their press was lost here: mine opens by its own step, once, and nothing is told back")
L.execute(f"CFG.tray.on_message('{M.replace('OpenEnd', 'CloseEnd')}', NOW) tick(10)"); ok(L.eval("F.st") == "Gimmick_Open_PauseStart" and L.eval("F.puts") == 2, "and shuts with theirs")
L = fridge(); L.execute(f"F.st = 'Gimmick_Open' tick(2) CFG.tray.on_message('{M}', NOW) tick(10)"); ok(L.eval("F.puts") == 0 and L.eval("#SENT") == 0, "their press worked: nothing more is done or told")
L = fridge(); L.execute(f"CFG.sflags.not_now = function() return 'a menu is open' end CFG.tray.on_message('{M}', NOW) tick(5) press('Open') F.st = 'Gimmick_Open' tick(2) press('Close') F.st = 'Gimmick_Close' tick(2) CFG.sflags.not_now = function() end tick(10)")
ok(L.eval("F.st") == "Gimmick_Open_PauseStart" and L.eval("F.puts") == 0, "I used it myself after theirs: mine counts, it does not swing open again")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
