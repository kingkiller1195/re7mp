# 13.200: one picture for a cutscene in splitscreen: what this copy says, whose sound is heard.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13200.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def copy(player):
    L = LuaRuntime(); L.execute('''NOW, T0 = 100, 5000 os = { clock = function() return NOW end, time = function() return T0 + math.floor(NOW - 100) end } SAID, SHOW, READS, MUTE = {}, nil, 0, {}
 json = { dump_file = function(f, d) assert(f == "re7mp_local_scene.json") SAID[#SAID + 1] = d end, load_file = function(f) assert(f == "re7mp_local_show.json") READS = READS + 1 return SHOW end }
 sdk = { get_native_singleton = function() return 1 end, find_type_definition = function() return 1 end, call_native_func = function(_, _, m, v) if m:sub(1, 4) == "get_" then return MUTE[m:sub(5)] == true end MUTE[m:sub(5)] = v end }
 pstat = {} CFG = { pnote = {}, busy = {}, menu = {}, dw = {}, tvask = {}, tapejoin = {}, carride = {}, leave = {}, vsync = {}, cutskip = { allowed = function(id) return id ~= "c01e04_00" end } } CFG.localcoop = { }''')
    L.execute("L = CFG.localcoop"); L.execute(cut("L.ONE = { on = true, NEAR_M = 15", "function L.hush(off)")); L.execute(cut("function L.hush(off)", "function L.frame()"))
    L.execute(cut("if CFG.localcoop then CFG.localcoop.scene_key = function(now)", "if CFG.localcoop then CFG.localcoop.where = function()"))
    L.execute(f"L.player = {player} DIST, SCENE = 50, false L.where = function() return DIST, SCENE end function go(t) for _ = 1, math.floor(t * 10 + 0.5) do NOW = NOW + 0.1 L.say_scene(NOW) L.hush() end end function muted() local n = 0 for _, v in pairs(MUTE) do if v then n = n + 1 end end return n end")
    return L
L = copy(2)
L.execute("go(3)"); ok(L.eval("#SAID == 0 and READS == 0"), "no scene: nothing is written and nothing is read")
L.execute("CFG.cutskip.id = 'c03e00_00' go(0.1)"); ok(L.eval("#SAID == 1 and SAID[1].scene == 'c03e00_00' and SAID[1].player == 2 and SAID[1].for_s == 0"), "a scene begins: said at once")
L.execute("go(2)"); ok(L.eval("#SAID >= 4 and #SAID <= 6 and SAID[#SAID].for_s >= 1.5"), "and about twice a second while it runs, with how long")
L.execute("SHOW = { show = 1, time = os.time() } SCENE, DIST = true, 0 go(0.5)"); ok(L.eval("muted() == 3 and L.PIC.who == 1"), "player 1's picture is shown: player 2's game is quiet")
L.execute("SHOW = { show = 2, time = os.time() } go(0.5)"); ok(L.eval("muted()") == 0, "player 2's picture: this is the game that is heard")
L.execute("CFG.menu.open = true go(0.3)"); ok(L.eval("SAID[#SAID].scene == 'none' and L.PIC.who == nil"), "a menu is open: says so at once, a screen of one's own")
L.execute("CFG.menu.open = false go(0.3) N = #SAID CFG.tvask.q = {} go(0.2)"); ok(L.eval("SAID[#SAID].scene") == "none", "a question on the screen: the same")
L.execute("CFG.tvask.q = nil SHOW = { show = 2, time = os.time() } go(6)"); ok(L.eval("L.PIC.who == nil and muted() == 3"), "the launcher is gone: its word gets old, one voice as before")
L.execute("CFG.cutskip.id = 'c01e04_00' go(1)"); ok(L.eval("SAID[#SAID].scene") == "none", "a scene that waits for a press: each their own screen")
L.execute("CFG.cutskip.id = nil CFG.vsync.mine = true go(0.2)"); ok(L.eval("SAID[#SAID].scene") == "film", "a film")
L.execute("CFG.vsync.mine = false SCENE, DIST = false, 50 N = #SAID go(5)"); ok(L.eval("muted() == 0 and SAID[#SAID].scene == 'none' and #SAID == N + 1"), "over: said once, everything is heard again")
P = copy(1); P.execute("CFG.cutskip.id = 'c03e00_00' SHOW = { show = 2, time = os.time() + 1 } SCENE, DIST = true, 0 go(1)"); ok(P.eval("muted()") == 3, "player 1 is quiet too when player 2's picture is shown")
P.execute("SHOW = { show = 0, time = os.time() + 1 } go(0.5)"); ok(P.eval("muted()") == 0, "each their own picture: player 1 is heard, as before")
P.execute("SHOW = { show = 'x', time = 'y' } go(0.5) SHOW = { show = 9, time = os.time() } go(0.5)"); ok(P.eval("L.PIC.who == nil and muted() == 0"), "nonsense in the file: as before")
# --- the shown game draws 16:9 for the scene, and its question lies inside the part that is enlarged
L = copy(1); L.execute("TYPE = 2 VIEW = { call = function(_, m, v) if m == 'get_DisplayType' then return TYPE end TYPE = v end } sdk.call_native_func = function() return VIEW end"); L.execute(cut("function L.fill()", "-- (13.200, 1 Jan, the owner's list: \"VHS filter"))
L.execute("L.fill()"); ok(L.eval("TYPE") == 0, "in play: the picture fills the window")
L.execute("L.PIC.who = 2 L.fill()"); ok(L.eval("TYPE == 0 and L.pic_top(960, 1080) == 0"), "the other player's picture is shown: nothing changes here")
L.execute("L.PIC.who = 1 L.fill()"); ok(L.eval("TYPE == 2 and L.pic_top(960, 1080) == 270 and L.pic_top(1920, 540) == 0 and L.pic_top(960, 540) == 0"), "mine is shown: 16:9, and a question lies inside it")
L.execute("L.PIC.who = nil L.fill()"); ok(L.eval("TYPE") == 0, "the scene is over: it fills the window again")
# --- the tape's effect in a tall window
L = LuaRuntime(); L.execute('''W, H, JOBS, L = 1280, 1440, {}, { PIC = {}, player = 1 } imgui = { get_display_size = function() return { x = W, y = H } end } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
 function kid(name, mark, z) local k = { pos = { x = 0, y = -1, z = z }, sets = 0 } k.go = { get_address = function() return name end, call = function(_, m) if m == "get_Name" then return name end return mark end }
   k.call = function(s, m, v) if m == "get_GameObject" then return s.go elseif m == "get_LocalPosition" then return s.pos elseif m == "get_Next" then return s.next elseif m == "set_LocalPosition" then s.pos = v s.sets = s.sets + 1 end end return k end
 FX, LAMP = kid("effect_envm_chapter1_27", {}, -0.3), kid("HandLight", nil, -0.3) FX.next = LAMP
 CAMT = { call = function() return FX end } CAMG = { call = function() return CAMT end } sdk = { typeof = function(t) return t end, get_primary_camera = function() return { call = function() return CAMG end } end }
 CFG = { busy = {}, marg = { jobs = JOBS } } T = 0 function go() T = T + 1 L.tape_tick(T) while #JOBS > 0 do table.remove(JOBS, 1)() end end''')
L.execute(cut("L.near, L.near_n, L.near_names = {}, 0, {}", "-- A player's saved options ask for full screen"))
L.execute("go() go() go()"); ok(L.eval("math.abs(FX.pos.z + 0.15) < 1e-6 and FX.pos.y == -1 and FX.sets == 1 and LAMP.sets == 0"), "a window twice as tall: half the distance, once; the lamp is left alone")
L.execute("L.PIC.who = 1 go()"); ok(L.eval("math.abs(FX.pos.z + 0.3) < 1e-6"), "my picture is shared (16:9): back at its own place")
L.execute("L.PIC.who = nil go() FX.pos = { x = 0, y = -1, z = -0.4 } go()"); ok(L.eval("math.abs(FX.pos.z + 0.2) < 1e-6"), "the game puts it somewhere else: from there")
L.execute("W, H = 2560, 720 FX.pos = { x = 0, y = -1, z = -0.3 } L.near = {} N = FX.sets go()"); ok(L.eval("FX.sets == N"), "a wide window: it covers that already")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
