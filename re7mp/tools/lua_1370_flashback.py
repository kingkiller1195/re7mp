# Checks of 13.70, the way out of Eveline's visions on the ship (CFG.story.LEVEL_ONLY, GS.vision_tick): py -3.12 tools/lua_1370_flashback.py (needs lupa).
# The code is cut out of the real script; the machine and the event list are small stand-ins.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("CFG = { story = {} }")
L.execute(cut("CFG.story.LEVEL_ONLY, CFG.story.OWN_MOVE_S = {", "function CFG.story.is_env"))
lo = L.eval("CFG.story.level_only")
ok(all(lo(x) for x in ("c04e76_00", "c04e71_00", "c04e35_00", "c04e38_00", "c03e50_01", "c00e62_00")), "the visions' scenes are left to the level, the older ones still are")
ok(not any(lo(x) for x in ("c04e10_00", "c04e12_00", "c04e80_04", "c04e70_00", "c03e20_00")), "other scenes are still played for the other player")

CODE = cut("GS.VISION = {", "function GS.flag_tick")
def game(name, wait):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOTES, PUT, COUNT, READ = {}, nil, 1, true
      GS = { m = { k = { name = NAME, fsm = {} } }, FOLLOW_S = 4 } function GS.state(f) return f.st end function GS.note(t) NOTES[#NOTES + 1] = t end function GS.put(f, s) PUT = s f.st = s return true end
      CFG = { guard = {} } function CFG.guard.cutscene() CFG.guard.source = READ and "RunningEventControllers.Count = " .. COUNT or "unreadable: x" if not READ then return nil end return false end'''.replace("NAME", f'"{name}"', 1))
    L.execute(CODE); L.execute(f'GS.m.k.fsm.st = "{wait}"')
    return L
def run(L, a, b):
    for t in range(a, b): L.execute(f"GS.vision_tick({t})")
for name, wait, out in (("100_FlashBack01_StartEffect", "newstateCC530D30", "newstateA91670A4"), ("200_FlashBack02_StartEffect", "EndEvent", "StopEffect")):
    L = game(name, wait); run(L, 0, 200); ok(L.eval("PUT") is None, name + ": never let out while an event runs (isPlayingEvent false), even after 200 s")
    L.execute("COUNT = 0"); run(L, 200, 204); ok(L.eval("PUT") is None, "  not in the first seconds without one"); run(L, 204, 207); ok(L.eval("PUT") == out, "  then on the step after the wait")
    L = game(name, wait); L.execute("COUNT = 0"); run(L, 0, 29); ok(L.eval("PUT") is None, "  no event listed from the start: still not before 30 s"); run(L, 29, 32); ok(L.eval("PUT") == out, "  after 30 s it is")
    L = game(name, wait); L.execute("READ = false"); run(L, 0, 100); ok(L.eval("PUT") is None, "  the list cannot be read: left alone")
    L = game(name, wait); L.execute("COUNT = 10"); run(L, 0, 100); ok(L.eval("PUT") is None, "  ten events are not none")
    L = game(name, "Start01"); L.execute("COUNT = 0"); run(L, 0, 100); ok(L.eval("PUT") is None, "  a vision that has not begun is left alone")
L = game("20_FB_StartEffect_2ndBattleA", "newstateCC530D30"); L.execute("COUNT = 0"); run(L, 0, 100); ok(L.eval("PUT") is None, "another script in a step of that name is left alone")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
