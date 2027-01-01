# 13.198: a map one found is found for both; Daughters' rope, dog relief and trophy part go into both bags.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13198.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game():
    L = LuaRuntime(); L.execute('''NOW, SENT, CH, FLAGS, SETS = 100, {}, 5, 0, 0 os = { clock = function() return NOW end }
 function net_send(k, m) SENT[#SENT + 1] = m end CFG = { door = { chapter = function() return CH end } }
 M = { MSG = 73, n = {}, notes = {} } function M.note(t) M.notes[#M.notes + 1] = t end
 MM = { get_field = function(_, f) assert(f == "MapFlags") return FLAGS end } function M.mgr() return MM end
 sdk = { find_type_definition = function(t) assert(t == "app.MapManager") return { get_method = function(_, m) assert(m == "setMapFlag(System.Int32)") return { call = function(_, o, v) assert(o == MM) FLAGS = v SETS = SETS + 1 end } end } end }''')
    L.execute(cut("M.FOUND_S, M.SETTLE_S = 10, 8", "\nfunction M.receive(p)"))
    L.execute("function go(t) for _ = 1, math.floor(t / 0.5) do NOW = NOW + 0.5 M.found_tick(NOW) end end")
    return L
def carry(a, b):
    for i in range(1, a.eval("#SENT") + 1): b.eval("M.hear_found")(a.eval(f"SENT[{i}]"))
    a.execute("SENT = {}")
a, b = game(), game()
a.execute("FLAGS = 1 go(4)"); ok(a.eval("#SENT") == 0, "the first seconds of a chapter: nothing is told (the load brings its own)")
a.execute("go(6)"); b.execute("FLAGS = 2 go(10)"); carry(a, b); b.execute("SENT = {} go(1)")
ok(b.eval("FLAGS") == 3 and b.eval("SETS") == 1 and "I have it too" in b.eval("M.notes[1]"), "one finds a map: the other has it, and keeps their own")
carry(b, a); a.execute("go(1)"); ok(a.eval("FLAGS") == 3, "and the other way round")
for _ in range(4): a.execute("go(10)"); carry(a, b); b.execute("go(10)"); carry(b, a)
ok(a.eval("SETS") == 1 and b.eval("SETS") == 1, "told again every 10 s: set once")
a.execute("FLAGS = 4 SENT = {} go(1)"); b.execute("CH = 6 go(10)"); carry(a, b); b.execute("go(2)"); ok(b.eval("FLAGS") == 3, "another chapter: left alone")
b.execute("SENT = {} M.hear_found('f|6|99999999999') M.hear_found('f|6|-1') M.hear_found('m|1|6|0|x') go(1)"); ok(b.eval("FLAGS") == 3, "nonsense is not written")
b.execute("M.hear_found('f|6|8') M.hear_found('f|6|16') go(1)"); ok(b.eval("FLAGS") == 27, "two players at once: both maps")
L = LuaRuntime(); L.execute("items, CFG = { SHARE_NAMES = {}, SHARE_WORDS = {}, SHARE_EXCEPT = {} }, {}")
L.execute(cut("items.COPY_NAMES = { ethancarkey", "-- (12.31i, 30 Nov night")); L.execute(cut("function items.name_shared(id)", "\n-- (12.13) PERSONAL WEAPONS"))
ok(all(L.eval("items.name_shared")(i) and L.eval("items.copied")(i.lower()) for i in ("ItemRope", "3CrestKeyBch74", "TrophySwitch", "EthanCarKey")), "Daughters' three things: one picks up, both have it")
ok(not L.eval("items.name_shared")("3CrestKeyC") and not L.eval("items.copied")("3crestkeyb"), "the main story's dog heads keep their own rule")
L = LuaRuntime(); L.execute("V, CALLS, SAID = {}, {}, {} function V.say(t) SAID[#SAID + 1] = t end function mach(k) return { get_field = function(_, f) return f == 'DamageTimelineKicker' and k or nil end, call = function(_, m) CALLS[#CALLS + 1] = m end } end")
L.execute(cut("function V.unburn(g)", "function V.next_game()"))
L.execute("V.unburn({ call = function(_, n) return n == 'get_playerElectricMachine' and mach({}) or mach(nil) end }) V.unburn({ call = function() error('gone') end })")
ok(L.eval("#CALLS == 1 and CALLS[1] == 'initEffectBurned' and #SAID == 4"), "21: the burns are taken off where there are some; nothing there or gone: no error")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
