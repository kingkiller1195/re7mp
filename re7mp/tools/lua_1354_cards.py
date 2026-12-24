# Lucas's two cards, the toy house in his attic and the one in the old house's bedroom (13.54), against a small stand-in of the game: py -3.12 tools/lua_1354_cards.py (needs lupa). The code is cut out of the real script.
import os, re, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''SENT, SAID, NOW, FLAG, HERE = {}, {}, 100, {}, true os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = k .. ":" .. t end function net_on() end function say(t) SAID[#SAID + 1] = t end
    function peer_present() return HERE end function as_text(v) return tostring(v) end tracer = { crumb = function() end } state = { local_pos = { x = 0, y = 0, z = 0 } } LIST, NAMED, HOOKS = {}, {}, {}
    sdk = { typeof = function(n) return n end, to_managed_object = function(a) return a end, to_int64 = function(a) return a end, PreHookResult = { CALL_ORIGINAL = "call", SKIP_ORIGINAL = "skip" }, hook = function(m, f) HOOKS[m] = f end,
        find_type_definition = function(n) if n == "app.fsm.InventoryItemSelect" then return { get_method = function(_, m) return m end } end end }
    function scene_object() return { call = function(_, m, n) if m:find("^findComp") then return LIST[n] or {} end return NAMED[n] end } end
    CFG = { mold = { items = function(a) return a end }, busy = { busy = false }, sflags = { not_now = function() end }, flow = {}, miawalk = { flag = function(n) return FLAG[n] end }, jackdo = { flag = function(n) return FLAG[n] end } }
    local id = 0
    function comp(ty, o) id = id + 1 local a = id o.get_type_definition = function() return { get_full_name = function() return ty end } end o.get_address = function() return a end o.add_ref = function() end o.release = function() end return o end
    function obj(name, x, y, z, parent, comps) id = id + 1 local o = { id = id, on = true, comps = comps or {} }
        o.get_address = function() return o.id end
        o.xf = { call = function(_, m) if m == "get_Position" then return { x = x, y = y, z = z } elseif m == "get_Parent" then return parent and parent.xf or nil elseif m == "get_GameObject" then return o end end }
        o.call = function(_, m) if m == "get_Transform" then return o.xf elseif m == "get_Components" then return o.comps elseif m == "get_Name" then return name elseif m == "get_UpdateSelf" then return o.on elseif m == "get_address" then return o.id end end
        for _, c in ipairs(o.comps) do c.go = o end NAMED[name] = NAMED[name] or o return o end
    function machine(st, has) return comp("via.fsm.Fsm", { st = st, puts = 0, call = function(s, m, v) if m == "get_GameObject" then return s.go elseif m:find("^getCurrent") then return s.st elseif m:find("^hasState") then return has:find(" " .. v .. " ", 1, true) ~= nil
        elseif m:find("^setCurrent") then s.puts = s.puts + 1 s.st = v end end }) end'''
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE); return L

# 1. the attic's toy house: the stage 20 m lower comes FIRST in the game's list
STANDS = ''' HAS = " Open Open_PauseEnd Open_PauseStart SelectSuccess SelectSuccess_End "
    function load_attic() UP, DOWN = machine("Open_PauseStart", HAS), machine("Open_PauseStart", HAS) local l = {}
        for _, d in ipairs({ { "sm9193_ShadowPuzzle03A_GimmickDown", -12, DOWN }, { "sm9193_ShadowPuzzle03A_Up", 8, UP } }) do
            local stand = obj(d[1], 11, d[2], 10.9, nil, { d[3] }) local piece = obj("sm2029_ShadowPiece03_Puzzle", 11, d[2], 10.9, stand) local go = obj("InteractShadowPuzzle", 10.95, d[2], 10.85, piece)
            l[#l + 1] = comp("app.InteractShadowPuzzle", { call = function() return go end }) end LIST["app.InteractShadowPuzzle"] = l end
    function tick(s) for _ = 1, s * 2 do NOW = NOW + 0.5 CFG.puzzle.update(NOW) end end'''
def attic():
    L = game(); L.execute(cut("CFG.puzzle = {", "\n-- (12.44, 3 Dec: \"solving a puzzle")); L.execute(STANDS); return L
L = attic(); L.execute("load_attic() tick(5)"); ok(L.eval("#SENT") == 0 and L.eval("#CFG.puzzle.order") == 1, "one stand, not two in one; at rest nothing is told")
L.execute("UP.st = 'Open_PauseEnd' tick(3)"); ok(L.eval("#SENT") == 1 and L.eval("SENT[1]") == "23:s|InteractShadowPuzzle|11|11|Open_PauseEnd", "I solve it: told once")
MSG = L.eval("SENT[1]")[3:]
L = attic(); L.execute(f"CFG.puzzle.on_message('{MSG}', NOW) tick(3000)"); L.execute("load_attic() UP.st, DOWN.st = nil, nil tick(60)"); ok(L.eval("UP.puts") == 0, "they solved it 50 minutes ago; the attic is loaded but far (no state): it waits, no try is lost")
L.execute("UP.st, DOWN.st = 'Open_PauseStart', 'Open_PauseStart' tick(20)"); ok(L.eval("UP.st") == "Open_PauseEnd" and L.eval("UP.puts") == 1 and L.eval("DOWN.puts") == 0, "I come near: the house itself opens, once, not the stage")
L.execute(f"CFG.puzzle.on_message('{MSG}', NOW) tick(40)"); ok(L.eval("UP.puts") == 1 and L.eval("#SENT") == 0, "their message again changes nothing, and nothing is told back")
L.execute("CFG.busy.busy = true tick(1) CFG.busy.busy = false load_attic() tick(20)"); ok(L.eval("UP.puts") == 0, "a Retry from before it: shut in both games, not opened by the old message")
L.execute("UP.st = 'Open_PauseEnd' tick(3)"); ok(L.eval("#SENT") == 1, "this time I solve it: told (it was not before)")
L = attic(); L.execute("load_attic() tick(3) UP.st = 'StateCheck_Open_PauseEnd' tick(3)"); ok(L.eval("SENT[1]") == "23:s|InteractShadowPuzzle|11|11|Open_PauseEnd", "a stand that is past the step already: the step itself is told, not the state behind it")

# 2. the card readers, with the real item use
def reader(items="{ removed = 0, have_count = function() return HAVE, true end, remove_world = function(id, n, x, y, z) REMOVED[#REMOVED + 1] = y for _, i in ipairs(LIST['app.Item']) do if i.y == y then i.go.on = false end end items.removed = items.removed + 1 end }"):
    L = game(); L.execute("give = {}"); L.execute(cut("CFG.iuse = {", "\n-- (13.54, 23 Dec) THE NET UNDER THE TWO SHARED KEYS")); L.execute(cut("CFG.sharedkey = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (12.11) BUTTON PRESSES"))
    L.execute("HAVE, REMOVED = 0, {} items = " + items + ''' CFG.puzzle = { theirs = function() end, theirs_solved = function() return SOLVED == true end } CFG.marg = { jobs = {} }
        CFG.door = { on = true, NEVER = {}, get = function() end, item_coming = function() end } CFG.bday = { theirs = function() end }
        local H = " OFF_State ON_State InventorySelect SelectSuccess SelectSuccess_02 "
        DOOR = obj("sm9063_LucasHouseDoor01A_Open", 0, 0, 0, nil, { comp("app.DoorPush", {}) }) LEAF = obj("Door", 0, 0, 0, DOOR)
        GIMMICK = machine("Default", " Default GimmickOpen ") obj("Gimmick", 0, 0, 0, DOOR, { GIMMICK })
        for _, d in ipairs({ { "A", "LucasCardKey" }, { "B", "LucasCardKey2" } }) do
            local f = machine("OFF_State", H) _G["READER_" .. d[1]] = f
            local list = { call = function(_, m, k) if m == "get_Count" then return 1 end return { get_field = function(_, n) return ({ ItemID = d[2], StateName = "SelectSuccess", Result = 0 })[n] end } end }
            local c = comp("app.ItemSelectReaction", { get_field = function(_, n) return n == "ReactionSettings" and list or nil end, call = function(s, m) if m == "get_GameObject" then return s.go end end })
            obj("sm0284_CardReader01A_OpenLock" .. d[1], 0, 0, 0, LEAF, { f, c }) LIST["app.ItemSelectReaction"] = LIST["app.ItemSelectReaction"] or {} table.insert(LIST["app.ItemSelectReaction"], c) end
        SHOWN = 0 CFG.iuse.key_show = function() SHOWN = SHOWN + 1 end
        function tick(s) for _ = 1, s * 10 do NOW = NOW + 0.1 CFG.iuse.update(NOW) CFG.sharedkey.update(NOW) for _, f in ipairs({ READER_A, READER_B }) do if f.st == "SelectSuccess" then f.st = "ON_State" end end end end
        -- a press: the machine enters InventorySelect, whose action asks to open the item menu
        function press(f) f.st = "InventorySelect" return (HOOKS.start or function() return "call" end)({ 0, 77, { call = function() return f.go end } }) end''')
    return L
L = reader(); L.execute("HAVE = 1 FLAG.c03_4A_Main_LucasCardKeyGet_InLoft = true tick(3)"); ok(L.eval("press(READER_A)") == "call", "with the card in my bag the game's own item menu opens")
L = reader(); L.execute("tick(3)"); ok(L.eval("press(READER_A)") == "call", "nobody has found the card yet: the menu opens as in the game"); L.execute("tick(100)"); ok(L.eval("READER_A.st") == "InventorySelect" and L.eval("#SENT") == 0, "and the reader stays shut")
# 13.72: the one who has the card puts it in; without it a press opens the game's menu while the other player is here
L = reader(); L.execute("FLAG.c03_4A_Main_LucasCardKeyGet_InLoft = true tick(3)"); ok(L.eval("press(READER_A)") == "call", "13.72: the other player has the blue card: the game's own menu, their card is not used"); L.execute("READER_A.st = 'OFF_State' tick(100)")
ok(L.eval("READER_A.st") == "OFF_State" and L.eval("#SENT") == 0, "13.72: standing there 100 s changes nothing"); L.execute("tick(120)"); ok(L.eval("READER_A.st") == "ON_State", "13.72: three minutes at it: opened, nobody is stuck")
# the press that uses the other's (the winding key still does; a card when its holder is away)
L = reader(); L.execute("for _, k in ipairs(CFG.sharedkey.LOCKS) do k.holder = nil end FLAG.c03_4A_Main_LucasCardKeyGet_InLoft = true tick(3)"); ok(L.eval("press(READER_A)") == "skip", "the other player has the blue card: no empty menu"); L.execute("tick(2)")
ok(L.eval("READER_A.st") == "ON_State" and L.eval("READER_A.puts") == 1 and L.eval("READER_B.st") == "OFF_State", "the reader takes it, the red one stays shut")
ok(L.eval("#SENT") == 1 and L.eval("SENT[1]").startswith("25:i|SelectSuccess||LucasCardKey|sm0284_CardReader01A_OpenLockA<Door@"), "told to the other player once, as an item use"); USE = L.eval("SENT[1]")[3:]
L.execute("tick(100)"); ok(L.eval("READER_A.puts") == 1 and L.eval("#SENT") == 1, "never twice")
L = reader(); L.execute(f"CFG.iuse.on_message('{USE}', NOW) tick(5)"); ok(L.eval("READER_A.st") == "ON_State" and L.eval("READER_B.st") == "OFF_State", "in the other game the same reader turns green"); ok(L.eval("SHOWN") == 0, "one card does not start the door's own machine (it lights both readers)")
L.execute(f"CFG.iuse.on_message('{USE}', NOW) tick(5)"); ok(L.eval("READER_A.puts") == 1, "told again: a green reader is left alone")
L.execute("DOORKEY = CFG.iuse.settings_of(LIST['app.ItemSelectReaction'][2]) CFG.iuse.on_message((('" + USE + "'):gsub('LucasCardKey', 'CrowKey'):gsub('OpenLockA', 'OpenLockB')), NOW) tick(5)"); ok(L.eval("SHOWN") == 1, "a real key is still shown going into its lock (13.39)")
L = reader(); L.execute("CFG.sharedkey.taken('LucasCardKey2', 'x', 0, 0, 0, true) tick(3) HERE = false tick(30)"); ok(L.eval("READER_B.st") == "ON_State", "the holder of the red card left the game: it opens for whoever stands there")
L = reader(); L.execute('''local function card(y, on) local i = comp("app.Item", { y = y }) local g = obj("sm2080_CardKey01A_DetailSearchItem", 10, y, 13, nil, { i }) i.go, g.on = g, on i.call = function() return g end return i end
    BLUE, STAGE = card(9.4, false), card(-10.6, true) LIST["app.Item"] = { STAGE, BLUE } state.local_pos = { x = 9, y = 8, z = 9 } CFG.sharedkey.taken("LucasCardKey", "sm2080_CardKey01A_DetailSearchItem", 10, 9.4, 13, true) tick(10)''')
ok(L.eval("#REMOVED") == 0, "they took the blue card, my house is still shut: nothing to take, the stage's card is left alone"); L.execute("BLUE.go.on = true tick(5)"); ok(L.eval("#REMOVED") == 1 and L.eval("BLUE.go.on") is False, "my house opens and switches the card on: it goes")
L = reader(); L.execute('''LOOKS = 0 local so = scene_object scene_object = function() local s = so() return { call = function(_, m, a) if m == "findComponents(System.Type)" and a == "app.Item" then LOOKS = LOOKS + 1 end return s:call(m, a) end } end
    state.local_pos = { x = 9, y = 8, z = 9 } CFG.sharedkey.taken("FloorDoorKey", "k", 10, 8, 13, true) tick(100)'''); gone = L.eval("LOOKS"); L.execute('CFG.sharedkey.taken("FloorDoorKey", "k", 10, 8, 13, false) tick(400)')
ok(gone == 0 and 60 < L.eval("LOOKS") < 200, f"13.56: a key that went at once is not looked for, another one every second for a minute and then seldom ({L.eval('LOOKS')} looks in 400 s)")
# the piece in the attic is only placed, not solved (the hall's flag has been on for hours)
WATCH = "local f = machine('SelectSuccess_End', ' Open Open_PauseEnd SelectSuccess_End ') local c = comp('app.ItemSelectReaction', { get_field = function() end }) c.call = function() return c.go end obj('%s', 11, 8, 10.9, nil, { f, c }) F = f FLAG.c03_2_Main_SolvePazzle = true CFG.iuse.watch_add(c, '%s<x@11.0,8.0,10.9', 'SelectSuccess', NOW, false)"
L = reader(); L.execute(WATCH % (("sm9193_ShadowPuzzle03A_Up",) * 2)); L.execute("tick(100)"); ok(L.eval("F.puts") == 0, "the piece is placed in the attic: the other house does not open before it is solved"); L.execute("SOLVED = true tick(5)"); ok(L.eval("F.st") == "Open_PauseEnd", "solved: it opens")
L = reader(); L.execute(WATCH % (("sm9091_ShadowPuzzle02A_Gimmick",) * 2)); L.execute("tick(12)"); ok(L.eval("F.st") == "Open_PauseEnd", "the hall's puzzle opens by its flag as before")

# 3. the toy house in the bedroom, and the corridor's Molded
L = game(); L.execute('''CFG.gsync = { MSG = 40, n = { later_expired = 0, sent = 0, echo_kept = 0 }, LATER_S = 120, END_KEEP_S = 600, SCENE_WAIT_S = 60, FOLLOW_S = 4, FOLLOW_MAX_S = 8, LOOP_WIN_S = 10, LOOP_N = 3, FLAG_S = 8, flag_at = -100, seq = 0, m = {}, to_spend = {} } GS = CFG.gsync function GS.note() end
    function GS.state(f) return f.st and (f.st:gsub("%s", "")) or nil end function GS.put(f, s) f.st = s f.puts = f.puts + 1 return true end function GS.mend_tick() end PROMPT = true
    function GS.child(_, n) return n == "InteractSendFsm" and { call = function() return { call = function() return { call = function(_, m, v) if m == "set_Enabled" then PROMPT = v end end } end } end } or nil end
    for _, n in ipairs({ "end_only", "jack_follow", "scene_door", "up_to_ok", "branch_follow" }) do GS[n] = function() end end''')
rows = cut('    { pat = "^sm2093_Dollhouse01A_InteractSearch$"', "\n}\n"); L.execute("GS.RUN_ON = {" + rows + "}")
for a, b in (("function GS.flag_tick(now)", "\nfunction GS.ran_out"), ("function GS.ran_out(u, st)", "\n-- the player's parts under the TV chair"), ("function GS.run_on(name)", "\n-- (13.54) a trigger of mine whose work"), ("function GS.read(now)", "\n-- one machine's line: at most one step set")): L.execute(cut(a, b))
L.execute(cut("function GS.serve(key, list, now)", "\n    if GS.end_only(nm) then -- (12.101)") + "end")
L.execute('''K = "c03_OldHouse2FBedRoom_dynamic/sm2093_Dollhouse01A_InteractSearch" HOUSE = " new state 4094D35D new state 7C45D51B new state 2403315B "
    function room(st) F = machine(st, HOUSE) GS.m[K] = { fsm = F, go = {}, name = "sm2093_Dollhouse01A_InteractSearch", steps = 0, st = GS.state(F), since = NOW } end Q = {}
    function hear(t) local _, k, _, from, to = t:match("^40:(%d+)|([^|]+)|(%d+)|([%w_]+)|([%w_]+)|") Q = { { from = from, to = to, at = NOW } } end
    function tick(s) for _ = 1, s do NOW = NOW + 1 GS.read(NOW) if #Q > 0 then GS.serve(K, Q, NOW) end GS.flag_tick(NOW) end end''')
L.execute("room('new state 4094D35D') tick(3)"); ok(L.eval("#SENT") == 0, "the toy house is shut: nothing told"); L.execute("F.st = 'new state 7C45D51B' tick(1) F.st = 'new state 2403315B' tick(20)"); ok(L.eval("#SENT") == 1, "I open it: told once"); T = L.eval("SENT[1]")
L.execute(f"SENT = {{}} GS.m = {{}} hear('{T}') tick(1800)"); ok(L.eval("#Q") == 1, "the other player is elsewhere for half an hour: kept"); L.execute("room(nil) tick(30)"); ok(L.eval("#Q") == 1 and L.eval("F.puts") == 0, "the room is loaded but far: still kept")
L.execute("F.st = 'new state 4094D35D' tick(2)"); ok(L.eval("F.st") == "new state 7C45D51B" and L.eval("F.puts") == 1 and L.eval("PROMPT") is False and L.eval("#SENT") == 0, "there: the lid opens by the game's own step, the press that is left over is off, nothing told back")
L.execute(f"F.st = 'new state 2403315B' hear('{T}') tick(5)"); ok(L.eval("F.puts") == 1 and L.eval("#Q") == 0, "never twice")
L.execute("GS.m = {} SENT = {} room('new state 2403315B') tick(5)"); ok(L.eval("#SENT") == 1 and L.eval("SENT[1]").split("|")[3:5] == ["newstate4094D35D", "newstate7C45D51B"], "after a load it stands open here: told again (13.94: every 20 s), for a game where it is shut")
L.execute("E = machine('new state E8787EC8', '') GS.m['-/50_Keycard2_ActivateRoukaEnemy'] = { fsm = E, go = {}, name = '50_Keycard2_ActivateRoukaEnemy', steps = 0, st = 'newstateE8787EC8', since = NOW } tick(30)"); ok(L.eval("E.puts") == 0, "no red card yet: the corridor sleeps")
L.execute("FLAG.c03_4B_Main_LucasCardKeyGet_InWorkRoom = true tick(10)"); ok(L.eval("E.st") == "new state 519587A" and L.eval("E.puts") == 1, "the other player has the red card: the corridor's Molded wake for me too")
code = re.sub(r"--[^\n]*", "", cut("items.SHARE_WORDS = {", "\nitems.SHARE_EXCEPT")); ok('"lucascardkey"' in code, "both cards are on the shared list")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
