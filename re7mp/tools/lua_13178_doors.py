# 13.178: key doors after a load, uses of the old world, texts of the other player's press, the stairs button without its fuse, the remote bomb's beep.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13178_doors.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
HALL, HERB = "501d134b-3460-4bfe-867d413d189b4ec1", "6fecd8fd-bbc3-4559-8caad612c91fda15" # (two doors of the reports)
# --- two games with the same doors (app.DoorPush: get_isLocked, unlockDoor, get_doorState, get_currentAngle, SaveGUID)
def game():
    L = LuaRuntime(); L.execute('''NOW, SENT, SAID, CH = 0, {}, {}, 5 os = { clock = function() return NOW end } function say(t) SAID[#SAID + 1] = t end function peer_present() return true end
 function net_send(k, m) SENT[#SENT + 1] = m end function net_on(k, f) GET = f end function hook_method() return true end function scene_object() return { call = function() return { get_elements = function() return ALL end } end } end
 sdk = { typeof = function(t) return t end, find_type_definition = function() return {} end, get_managed_singleton = function() return { get_field = function() return CH end } end, to_managed_object = function(o) return o end }
 state = { local_pos = { x = 0, y = 1, z = 0 }, remote = { pos = { x = 0, y = 1, z = 0 } } } mgr = {} CFG = { busy = { busy = false }, dw = {}, srun = { shut_out = function() return false end } } ADDR = 0
 function door(id, name, x, locked) ADDR = ADDR + 1 local a, d = ADDR, { locked = locked, st = locked and 1 or 0, opened = 0, id = id }
  local go, up = {}, {} local function xf(g, parent) return { call = function(_, m) if m == "get_Position" then return { x = x, y = 1, z = 0 } elseif m == "get_GameObject" then return g elseif m == "get_Parent" then return parent end end } end
  up.call = function(_, m) if m == "get_Name" then return name end end local pt = xf(up) go.call = function(_, m) if m == "get_Name" then return "Door" elseif m == "get_Transform" then return xf(go, pt) end end
  d.get_address = function() return a end d.set_field = function() end d.get_field = function(_, f) if f == "MaxOpenAngle" then return 90 end end
  d.call = function(_, m) if m == "get_isLocked" then return d.locked elseif m == "get_doorState" then return d.st elseif m == "get_GameObject" then return go elseif m == "get_currentAngle" then return 0
   elseif m == "unlockDoor" then d.locked = false if d.st == 1 then d.st = 0 end elseif m:find("^requestAutoOpen") or m:find("^requestOpened") then d.locked = false d.st = 5 d.opened = d.opened + 1 end end return d end
 function go(t) for _ = 1, math.floor(t / 0.25 + 0.5) do NOW = NOW + 0.25 CFG.door.update(NOW) end end
 function load(on) CFG.busy.busy, CFG.busy.last_why = on, "IsSceneLoading" if not on then CFG.busy.ended_at = NOW end end function has(t) for _, s in ipairs(SAID) do if s:find(t, 1, true) then return true end end return false end''')
    L.execute(cut("CFG.door = {\n    MSG = 13", "\n-- (12.47, 4 Dec: \"the front door of the guest house")); L.execute("CFG.door.id_of = function(d) return d.id end CFG.door.fail = function(w, e) error(w .. ': ' .. tostring(e)) end CFG.door.BEHIND = {}")
    L.execute(f"HALL, OTHER = '{HALL}', '{HERB}' A = door(HALL, 'sm2021_FatherKeyDoor03A_ItemKeyLockBoth', 1, true) B = door(OTHER, 'sm1050_DoorADH240W100L_Dynamic', 50, true) ALL = {{ A, B }} go(5) SENT = {{}}"); return L
def carry(a, b):
    out = [a.eval(f"SENT[{i}]") for i in range(1, a.eval("#SENT") + 1)]; a.execute("SENT = {}")
    for m in out: b.eval("GET")(m)
    return out
a = game(); ok(a.eval("has('key door sm2021_FatherKeyDoor03A_ItemKeyLockBoth (501d134b): locked') and not has('sm1050')"), "a key door that comes in is written down, an ordinary one is not")
a.execute("A.locked = false A.st = 0 go(1)"); ok(a.eval("#SENT == 1 and SENT[1] == 'unlock|' .. HALL .. '|5'"), "I open the scorpion door with the key: told")
a = game(); a.execute("state.local_pos.x = 30 A.locked = false A.st = 0 go(1)"); ok(a.eval("#SENT == 0 and has('Not told to the other player') and CFG.door.n.by_itself == 1"), "a script opens it while I am 29 m away: not told, written down")
a = game(); a.execute("state.local_pos.x = 0 B.locked = false B.st = 0 go(1)"); ok(a.eval("SENT[1] == 'unlock|' .. OTHER .. '|5'"), "an ordinary door is told from any distance, as before")
# the load: heard while mine runs, from the other one's old world
def heard_in_load(their_locked, loaded_there=True, answers=True):
    a, b = game(), game(); b.execute(f"A.locked = {str(their_locked).lower()} A.st = {1 if their_locked else 0} " + ("" if loaded_there else "ALL = { B } ") + "go(1) SENT = {}")
    a.execute("load(true) go(1) GET('unlock|' .. HALL .. '|5') go(2) load(false) go(1)"); n = a.eval("A.locked")
    for _ in range(3 if answers else 40):
        if answers: carry(a, b); b.execute("go(0.5)"); carry(b, a)
        a.execute("go(1)")
    return n, a
first, a = heard_in_load(True); ok(first and a.eval("A.locked and CFG.door.n.old_world == 1 and next(CFG.door.pending_unlock) == nil"), "heard while my load ran, locked in their game by now: it stays locked")
first, a = heard_in_load(False); ok(first and a.eval("not A.locked"), "still open in their game: opened after the load")
first, a = heard_in_load(True, loaded_there=False); ok(a.eval("not A.locked"), "their door is not loaded: done as before")
first, a = heard_in_load(True, answers=False); ok(a.eval("not A.locked and CFG.door.n.no_answer == 1"), "an older build does not answer: done as before after half a minute")
a = game(); a.execute("ALL = { B } go(1) GET('unlock|' .. HALL .. '|5') ALL = { A, B } go(1)"); ok(a.eval("not A.locked"), "a room that was not loaded, no load in between: opened at once, as before")
a = game(); a.execute("ALL = { B } go(1) GET('unlock|' .. HALL .. '|5') load(true) go(2) load(false) ALL = { A, B } go(1)"); ok(a.eval("A.locked and SENT[#SENT] == 'ask|' .. HALL .. '|5'"), "the same with a load in between: asked first")
a = game(); a.execute("GET('open|' .. HALL .. '|5') load(true) go(2) A = door(HALL, 'sm2021_FatherKeyDoor03A_ItemKeyLockBoth', 1, true) ALL = { A, B } load(false) go(3)"); ok(a.eval("A.locked and A.opened == 0"), "pushed open just before a load: not snapped open after it")
# --- a use from before a load
L = LuaRuntime(); L.execute('''CH = 5 CFG = { busy = {}, door = { chapter = function() return CH end } } I = { pend = {}, sent = {}, resend = {}, n = {}, event = function() end }
 function set() I.pend = { { key = "old", t = 10 }, { key = "new", t = 30 } } I.sent = { "a", "b" } I.sent_at = { a = 10, b = 30 } I.load_seen = nil end''')
L.execute(cut("I.sent_at = {}\nfunction I.load_look", "function I.update(now)")); L.execute("set() I.saved_at = 20 I.load_look(40)"); ok(L.eval("#I.pend == 2 and #I.sent == 2"), "no load: nothing is forgotten")
L.execute("CFG.busy = { busy = true, last_why = 'IsSceneLoading' } I.load_look(41) I.pend[#I.pend + 1] = { key = 'during', t = 42 } I.load_look(42)")
ok(L.eval("#I.pend == 2 and I.pend[1].key == 'old' and I.pend[2].key == 'during' and #I.sent == 1 and I.sent[1] == 'a'"), "a load: what came after my last save goes, what is in the save and what is heard during the load stays")
L.execute("set() CFG.busy = {} CH = 3 I.load_look(50)"); ok(L.eval("#I.pend == 0 and #I.sent == 0"), "the title screen: all of it goes")
# --- the net at a shut lock
L = LuaRuntime(); L.execute("K = { took = {}, STAND_S = 5, LONG_S = 60, TURN_S = 600, ALONE_S = 180 } function K.found() return true end function need(L, away, w) L.stood = 0 " + cut("local need = away and K.took", "if L.stood >= need") + " return need end")
ok(L.eval("need({ key = 'MorgueKey', loose = true }, false, {}) == 600 and need({ key = 'LucasCardKey', long = 180 }, false, {}) == 180"), "the other player is here and took no key since the load: ten minutes, not one"); L.execute("K.took.MorgueKey = {}")
ok(L.eval("need({ key = 'MorgueKey', loose = true }, false, {}) == 60 and need({ key = 'MorgueKey', loose = true }, true, {}) == 5"), "they took it: a minute with them here, 5 s without, as before")
# --- the texts
L = LuaRuntime(); L.execute("os = { clock = function() return 1 end } PUT = 0 CFG = {} GS = { n = {}, BRANCH_S = 120, FOLLOW_S = 1, scene_door = function() return false end, may = function() return true end, put = function() PUT = PUT + 1 return true end, note = function() end }")
L.execute(cut("GS.TEXT_STEPS = {", "function GS.may(")); L.execute(cut("GS.BRANCH_S, GS.their_from = 120, {}", "function GS.serve(key"))
L.execute("GS.their_from = { d = { InteractTest_Lock = { to = 'CheckDoor_Lock', at = 0 } }, j = { State00 = { to = 'newstateF17B18DE', at = 0 } } }")
ok(L.eval("GS.branch_follow('d', { name = 'BugLock' }, 'InteractTest_Lock', 'Message', 1) == false and PUT == 0"), "I try the locked door after them: I read my text once")
ok(L.eval("GS.branch_follow('j', { name = '50_JackEncounter' }, 'State00', 'newstateB894F94C', 1) == true and PUT == 1"), "a script's branch is followed as before")
# --- the stairs button
def button(st, after):
    L = LuaRuntime(); L.execute(f"PRESSED, FLAG = 0, nil CFG = {{}} tracer = {{ crumb = function() end }} P = {{ n = {{}}, event = function() end, rest_state = function() return '{st}' end, is_press = function() return true end }}")
    L.execute(cut("P.NO_POWER, P.NO_POWER_S =", "function P.is_press"))
    L.execute("function run(r, e, now) if false then " + cut('    elseif e.kind == "s" and P.is_press(r.name) then', "\n    else\n        -- (12.94, 11 Dec") + " end return true end")
    done = L.eval("run({ name = 'sm307_StairsSwitchInteract', c = { call = function(_, m) PRESSED = PRESSED + 1 end, set_field = function(_, f, v) if f == 'NowSwitchOn' then FLAG = v end end } }, { kind = 's', want = true, t = 0 }, %s)" % after)
    return done, L.eval("PRESSED"), L.eval("FLAG")
ok(button("2ndInteract", 1)[:2] == (False, 0) and button("2ndInteract", 5) == (True, 0, True), "no fuse in it: not pressed here, no text, the flag as theirs")
ok(button("newstate8125F9B8", 0) == (True, 1, True), "with the fuse: pressed here at once, the stairs come down")
# --- the beep
L = LuaRuntime(); L.execute("S, R, state = { TRIG = {} }, { n = {} }, { local_pos = { x = 0, z = 0 } } Vector3f = { new = function(x) return { x = x } end } T = {} part = { c = { call = function(_, m, id, p) T[#T + 1] = id end } }")
L.execute(cut("S.TRIG.bomb_beep, R.BEEP_S", "S.paths[R.KEY]")); L.execute("a, far = { x = 3, y = 0, z = 0 }, { x = 90, y = 0, z = 0 } for i = 0, 119 do R.beep(a, part, i / 60) R.beep(far, part, i / 60) end")
ok(L.eval("#T == 4 and T[1] == 0x534679B9"), "a bomb near me beeps twice a second, one 90 m away does not")
def mm(name): # (how the game makes the number out of the sound's name)
    k, M, h = name.encode("utf-16le"), 0xFFFFFFFF, 0xFFFFFFFF
    for i in range(0, len(k), 4):
        x = int.from_bytes(k[i:i + 4], "little") * 0xCC9E2D51 & M; x = (x << 15 | x >> 17) & M; h ^= x * 0x1B873593 & M; h = (h << 13 | h >> 19) & M; h = (h * 5 + 0xE6546B64) & M
    h ^= len(k); h ^= h >> 16; h = h * 0x85EBCA6B & M; h ^= h >> 13; h = h * 0xC2B2AE35 & M; return h ^ h >> 16
ok(mm("SND_CLIP_WP1270_SE_TIMER") == 0x534679B9, "the number is the one of the name in the bomb's film")
raise SystemExit(1 if bad else 0)
