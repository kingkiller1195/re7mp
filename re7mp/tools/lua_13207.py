# 13.207, voice chat: the small sign in the game. (The voices: RE7MP_ONLY_VOICE=1 re7mp_tests.) Run: py -3.12 tools/lua_13207.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); L.execute("T, FILE = {}, nil CFG = { bridge = { read = function() return FILE end } } imgui = { get_display_size = function() return { x = 1920, y = 1080 } end } draw = { filled_rect = function() end, text = function(t) T[#T + 1] = t end }")
L.execute(cut("CFG.vchat = {", "function CFG.tapejoin.mid_text(text, y)"))
def shown(t, file): L.execute(f"T, FILE = {{}}, {file} CFG.vchat.draw({t})"); return list(L.eval("T").values())
ok(shown(1, "nil") == [], "no voice chat: nothing is drawn")
ok(shown(2, "{ seq = 1, me = false, who = {} }") == [], "nobody talks: nothing")
ok(shown(3, "{ seq = 2, me = true, who = { 'Bea', 'Cem' } }") == ["You are talking", "Bea", "Cem"], "who talks is shown")
ok(shown(3.1, "nil") == ["You are talking", "Bea", "Cem"] and shown(3.3, "nil") == [], "gone with the file, looked at 5 times a second")
ok(shown(4, "{ seq = 3, who = 'x' }") == [], "a broken file: nothing")
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
