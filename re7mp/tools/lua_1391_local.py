# 13.91: local co-op: this copy's controller and save folder, and nothing at all without the launcher's file. py -3.12 tools/lua_1391_local.py (needs lupa).
import os, lupa.lua55 as lupa
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
i = src.index("CFG.localcoop = {"); part = src[i:src.index("local DIFFICULTY = {", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def run(file, listed=0):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''CFG = { BUILD = "t" } FILE = ''' + file + ''' OUT = {} FRAMES = {} HOOKS = 0 PATH = "./win64_save" LISTED = ''' + str(listed) + ''' NOW = 10 os.clock = function() return NOW end
      json = { load_file = function(n) return n == "re7mp_local.json" and FILE or nil end, dump_file = function(n, t) OUT[n] = t end }
      re = { on_frame = function(f) FRAMES[#FRAMES + 1] = f end }
      local function dev(i) return { idx = i, b = 0, call = function(s, m) return m == "get_Button" and s.b or i end, get_address = function() return i end } end
      VIEW = { t = 2, call = function(s, m, v) if m == "get_DisplayType" then return s.t end s.t = v end } DEVS = { dev(16), dev(17) } NULL = dev(-1)
      local M = { get_name = function() return "update" end, get_num_params = function() return 0 end }
      local function R(n) return { get_name = function() return n end, is_static = function() return false end, r = n } end
      REND = { R("set_FullScreenMode"), R("set_HDRMode"), R("set_WindowMode"), R("get_HDRMode") } RH = {} FPS = 600 function ask(n, v) local a = { 0, 0, v } RH[n](a) return a[3] end
      sdk = { to_int64 = function(v) return v end, to_ptr = function(v) return v end, get_native_singleton = function() return 1 end, find_type_definition = function(n) return { get_methods = function() return n == "via.render.Renderer" and REND or { M } end } end, create_managed_string = function(s) return s end,
        to_managed_object = function(o) return o end, hook = function(m, f) if m.r then RH[m.r] = f return end HOOKS = HOOKS + 1 HOOK = f end,
        call_native_func = function(o, t, m, a) if m == "getConnectingDevicesCount()" then return #DEVS elseif m == "getConnectingDevices(System.UInt32)" then return DEVS[a + 1] elseif m == "get_NullDevice" then return NULL
          elseif m == "get_MaxFps" then return FPS elseif m == "set_MaxFps" then FPS = a elseif m == "get_MainView" then return VIEW elseif m == "get_SaveMountPath" then return PATH elseif m == "set_SaveMountPath" then PATH = a elseif m == "getSaveFileDetailTblCount" then return LISTED end end }
      PAD = { d = DEVS[1], get_field = function(s) return s.d end, set_field = function(s, n, v) s.d = v end }
      function push() HOOK({ 0, PAD }) return PAD.d.idx end function frame(dt) NOW = NOW + dt for _, f in ipairs(FRAMES) do f() end end\n''' + part)
    return L.globals()
F = '{ player = 2, players = 2, keyboard = false, pad_name = "PS4 controller", pad = %s, save = "%s", time = os.time() - %d }'
g = run(F % (17, "win64_save_local2", 3))
ok(g.PATH == "./win64_save_local2" and g.OUT["re7mp_local_ready.json"].save == "ok", "player 2: own save folder, and the launcher is told")
ok(g.HOOKS == 1 and g.push() == 17, "player 2 reads the device the launcher named")
ok(g.OUT["re7mp_local_pads.json"].pads == "16:0;17:0", "the launcher gets the list of devices")
g.DEVS[1].b = 0x20; g.frame(1); g.push(); g.frame(1); g.push(); g.DEVS[2].b = 0x120000; g.frame(1); g.push()
ok(g.OUT["re7mp_local_pads.json"].pads == "16:1;17:0", "one press held for a while is one press; a stick is none")
g.frame(1); ok(g.VIEW.t == 0, "the picture fills the whole window")
ok(g.ask("set_FullScreenMode", 1) == 0 and g.ask("set_HDRMode", 1) == 0 and g.ask("set_WindowMode", 1) == 0 and g.RH["get_HDRMode"] is None, "the saved options ask for full screen and HDR: it stays a plain window")
ok(g.FPS == 120, "600 frames a second: 120")
g.FILE.pad = 16; g.frame(3); ok(g.push() == 16, "the launcher gives them the other one while the game runs")
g.FILE.pad = -1; g.FILE.keyboard = True; g.frame(3); ok(g.push() == -1, "keyboard and mouse: no controller at all")
g.FILE.keyboard = False; g.frame(3); ok(g.push() == -1, "a controller that is not found yet: none")
g.FILE.pad = 17; g.frame(3); g.DEVS[2] = None; g.frame(3); ok(g.push() == -1, "their controller is gone: the empty one, never the other player's")
g = run("nil"); g.frame(1); ok(g.VIEW.t == 2 and g.HOOKS == 0 and g.PATH == "./win64_save" and g.OUT["re7mp_local_ready.json"] is None, "no file: nothing is touched")
g = run(F % (1, "win64_save_local2", 500)); ok(g.HOOKS == 0 and g.PATH == "./win64_save", "an old file: nothing is touched")
g = run(F % (1, "win64_save", 3)); ok(g.HOOKS == 0 and g.PATH == "./win64_save", "a folder that is not a local one is refused")
g = run(F % (0, "win64_save_local2", 3), 5); ok(g.OUT["re7mp_local_ready.json"].save == "unsafe", "the saves were read already: 'unsafe', the launcher closes that copy")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
