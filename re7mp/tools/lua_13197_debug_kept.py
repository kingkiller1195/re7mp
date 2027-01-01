# 13.197: debug.prev.json and debug.older.json, with real files in a temporary folder. Run: py -3.12 tools/lua_13197_debug_kept.py
import os, pathlib, tempfile
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("function CFG.dbgf.keep()"); KEEP = src[i:src.index("local function flush_debug", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def rd(n): p = pathlib.Path("re7mp") / n; return p.read_text()[:1] if p.exists() else None
with tempfile.TemporaryDirectory() as d:
    home = os.getcwd(); os.chdir(d); os.mkdir("re7mp")
    def start(t, clock=5):
        L = LuaRuntime(); L.execute(f"os = {{ time = function() return {t} end, clock = function() return {clock} end }} CFG = {{ dbgf = {{}} }} FILES = {{ check = function() return true end }}"); L.execute(KEEP); L.execute("CFG.dbgf.keep()")
    def session(c): pathlib.Path("re7mp/debug.json").write_text(c * 500)
    start(1000); ok(rd("debug.prev.json") is None, "the first start ever: nothing to keep"); session("A")
    start(5000); ok(rd("debug.prev.json") == "A", "the next start keeps the last one"); session("B")
    start(5600, 605); ok(rd("debug.prev.json") == "A" and rd("debug.older.json") is None, "the scripts reset in the same game: nothing moves")
    start(9000); ok(rd("debug.prev.json") == "B" and rd("debug.older.json") == "A", "the start after: two sessions back are there"); session("C")
    start(12000); ok(rd("debug.prev.json") == "C" and rd("debug.older.json") == "B", "and so on")
    os.chdir(home)
print("FAILED" if bad else "all good", bad); raise SystemExit(bad > 0)
