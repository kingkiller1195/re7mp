# 13.128: splitscreen, one voice (CFG.localcoop.hush): who is quiet, for what, and that it is given back. Run: py -3.12 tools/lua_13128_onevoice.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
a = src.index("L.ONE = {"); block = src[a:src.index("\nfunction L.frame()", a)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(player):
    L = LuaRuntime(); L.execute('''W = { MuteSE = false, MuteMusic = false, MuteDialog = false } CFG = { pnote = {} } L = { player = %d, where = function() return D, SCENE end }
sdk = { get_native_singleton = function() return 1 end, find_type_definition = function() return 1 end, call_native_func = function(_, _, m, v) if m:find("^get_") then return W[m:sub(5)] end W[m:sub(5)] = v end }''' % player)
    L.execute(block); return L
mute = lambda L: "".join(k for k, m in (("e", "MuteSE"), ("m", "MuteMusic"), ("d", "MuteDialog")) if L.eval("W." + m))
def at(L, d, scene=False): L.execute(f"D, SCENE = {d if d is not None else 'nil'}, {'true' if scene else 'false'} L.hush()"); return mute(L)
L = game(1); ok(at(L, 2) == "" and at(L, 0, True) == "", "player 1 is always heard")
L = game(2); ok(at(L, None) == "", "nobody there: nothing is touched")
ok(at(L, 10) == "md", "together: no voices and music from player 2, own weapons stay")
ok(at(L, 17) == "md" and at(L, 20) == "" and at(L, 17) == "", "apart: heard again; not to and fro at the edge")
ok(at(L, 0, True) == "emd" and at(L, 5) == "md", "the same scene: all of it, the effects come back after it")
L.execute("L.hush(true)"); ok(mute(L) == "", "the scripts are reset: all given back")
L = game(2); L.execute("W.MuteDialog = true"); at(L, 5); ok(at(L, 50) == "d", "what somebody else had muted stays theirs")
L = game(2); at(L, 5); L.execute("CFG.pnote.muted = {}"); ok(at(L, 50) == "md", "during a pause nothing is changed"); L.execute("CFG.pnote.muted = nil"); ok(at(L, 50) == "", "... afterwards it is")
L = game(2); at(L, 5); L.execute("L.ONE.on = false"); ok(at(L, 5) == "", "switched off in the menu")
raise SystemExit(1 if bad else 0)
