# 13.119: the co-op save folder when RE7 has already read its saves. The real code of CFG.savedir under lupa: py -3.12 tools/lua_13119_folder.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(listed, player=False, want=True, local=False):
    L = LuaRuntime(); L.execute('''T, PATH, LISTED, SHOWN, REQ, ST, PLAYER, SETTINGS, MENU, BUSY, ANSWERS, FILE = 10, "./win64_save", %d, "./win64_save", false, 1, %s, true, false, false, true, nil
os.clock = function() return T end draw = { filled_rect = function() end, text = function(t) DRAWN = t end } imgui = {} re = { on_frame = function(f) FRAME = f end }
json = { load_file = function() return { coop = %s, time = os.time() } end, dump_file = function(_, t) FILE = t end }
local S = { get_SaveMountPath = function() return PATH end, set_SaveMountPath = function(p) PATH = p end, getSaveFileDetailTblCount = function() return LISTED end, get_SaveState = function() return ST end,
    get_SaveFileDetailUpdateRequest = function() return REQ end, updateSaveFileDetailTbl = function() REQ = true DUE = T + 2 end }
local M = { get_HasLoadedSystemData = function() return SETTINGS end }
sdk = { get_native_singleton = function() return 1 end, create_managed_string = function(s) return s end, call_native_func = function(_, _, m, ...) return S[m](...) end,
    find_type_definition = function() return { get_field = function() return { get_data = function() return 1 end } end } end,
    get_managed_singleton = function(n) return { call = function(_, m) if M[m] then return M[m]() end return BUSY end, get_field = function(_, f)
        if f == "PlayerObj" then return PLAYER or nil end return { call = function() return { call = function() return MENU end } end } end } end }
CFG = { localcoop = { on = %s, save = "./own", tell = function() end } }
function go(s) for _ = 1, s * 10 do T = T + 0.1 if REQ and ANSWERS and T >= DUE then REQ, SHOWN, LISTED = false, PATH, 3 end FRAME() end end''' % (listed, str(player).lower(), str(want).lower(), str(local).lower()))
    L.execute(cut("CFG.savedir = {", "\n-- (13.999994, 27 Dec) ANOTHER MOD")); L.execute("V = CFG.savedir"); return L
def at(L): return L.eval("V.state"), L.eval("PATH"), L.eval("SHOWN")
COOP, SOLO = "./win64_save_coop", "./win64_save"
g = game(0); ok(g.eval("V.state") == "coop" and g.eval("PATH") == COOP and g.eval("V.is_late") is None, "nothing read yet: changed at once, as before")
g = game(16, want=False); g.eval("go")(5); ok(at(g) == ("single", SOLO, SOLO), "not asked for: nothing is touched")
g = game(16); ok(g.eval("FILE.waiting") is True and g.eval("FILE.coop") is False, "already read: the launcher is told to wait"); g.eval("go")(5)
ok(at(g) == ("coop", COOP, COOP) and g.eval("FILE.coop") is True, "... changed late, and the list is the co-op one")
for what, no, yes in (("RE7 is saving", "ST = 5", "ST = 1"), ("the settings are not read", "SETTINGS = false", "SETTINGS = true"), ("a list of saves is open", "MENU = true", "MENU = false"), ("RE7 is loading", "BUSY = true", "BUSY = false")):
    g = game(16); g.execute(no); g.eval("go")(300); w = at(g) == ("waiting", SOLO, SOLO); g.execute(yes); g.eval("go")(5); ok(w and at(g) == ("coop", COOP, COOP), f"{what}: it waits (five minutes too), then changes")
g = game(16); g.execute("SETTINGS = false"); g.eval("go")(5); g.execute("PLAYER = {}"); g.eval("go")(5); ok(at(g) == ("failed", SOLO, SOLO) and "SINGLE-PLAYER" in g.eval("DRAWN"), "a game began first: the old folder stays, with the warning")
g = game(16); g.execute("ANSWERS = false"); g.eval("go")(8); g.execute("PLAYER = {}"); g.eval("go")(1); ok(g.eval("V.state") == "failed" and g.eval("PATH") == SOLO, "a game began while the list was read: the old folder is put back")
g = game(16); g.execute("ANSWERS = false"); g.eval("go")(30); ok(g.eval("V.state") == "failed" and g.eval("PATH") == SOLO and g.eval("FILE.coop") is False, "the list never comes: the old folder is put back")
g = game(16, local=True); ok(g.eval("V.state") == "failed", "splitscreen: strict as before")
print(f"{bad} FAILED" if bad else "all good"); raise SystemExit(bad > 0)
