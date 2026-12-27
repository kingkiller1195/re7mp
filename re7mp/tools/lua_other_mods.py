# 13.999994: the warning about other mods, with the real code against real files. python tools/lua_other_mods.py (needs lupa)
import json, os, tempfile, lupa.lua54 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
code = src[src.index("CFG.othermods = {"):src.index("local DIFFICULTY = {")]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def run(files, listed=None, path=True):
    root = tempfile.mkdtemp()
    for f in files:
        os.makedirs(os.path.dirname(os.path.join(root, f)), exist_ok=True); open(os.path.join(root, f), "w").close()
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.globals().LIST = L.table_from({k: L.table_from(v) if isinstance(v, list) else v for k, v in listed.items()}) if listed else None
    L.globals().ROOT = root
    if path: L.execute('package.path = package.path .. ";" .. ROOT .. "/reframework/autorun/?.lua;" .. ROOT .. "/reframework/autorun/?/init.lua"')
    L.execute('''CFG = {} T = 0 SAID = {} os.clock = function() return T end json = { load_file = function() return LIST end } re = { on_frame = function(f) FRAME = f end }
    draw = { filled_rect = function() end, text = function(s) SAID[#SAID + 1] = s end } imgui = { get_display_size = function() return { x = 1920 } end }
    sdk = { get_managed_singleton = function() return { get_field = function() return PLAYER end } end }
    function said(t) T = t SAID = {} if FRAME then FRAME() end return table.concat(SAID, "|") end''')
    L.execute(code)
    return L
C = "reframework/autorun/coop_dummy.lua"
L = run([C]); ok("coop_dummy.lua" in L.eval("said(1)"), "croissant's mod, RE7 started without the launcher: said at the start")
ok(L.eval("said(100)") == "", "gone after 90 s"); L.execute("PLAYER = 1"); ok("BREAK" in L.eval("said(300)") and L.eval("said(331)") == "" , "again for 30 s once there is a player")
L = run(["reframework/autorun/re7mp.lua"]); ok(L.eval("FRAME") is None and L.eval("CFG.othermods.err") is None, "only our mod: nothing, and no work per frame")
L = run([], {"breaks": [C], "maybe": ["reframework/plugins/Trainer.dll"], "time": 5}); ok(L.eval("FRAME") is None, "an old list, the files are gone: nothing")
L = run(["reframework/plugins/Trainer.dll"], {"breaks": [], "maybe": ["reframework/plugins/Trainer.dll"], "time": 5}); ok("may cause trouble" in L.eval("said(1)") and L.eval("said(25)") == "", "an unknown plugin: the orange line, 20 s")
L = run([], {"breaks": [C], "maybe": [], "time": 5}, path=False); ok("coop_dummy" in L.eval("said(1)"), "the files cannot be checked: the launcher's list is believed")
L = run([C, "reframework/plugins/source/CoopNet.cs"], {"breaks": [C], "maybe": [], "time": 5}); ok(L.eval("#CFG.othermods.breaks") == 2, "in the list and found here: named once")
raise SystemExit(bad and 1 or 0)
