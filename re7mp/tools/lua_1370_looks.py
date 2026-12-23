# (13.70) The vision's filter stays while its own script is on; the watch's display is asked, not remembered: py -3.12 tools/lua_1370_looks.py (needs lupa). The stand-ins of the game are those of
# lua_1354_flash.py and lua_1359_looks.py; the code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
def read(*p): return open(os.path.join(here, *p), "rb").read().decode("utf-8").replace("\r\n", "\n")
src, flash, looks = read("..", "lua", "re7mp.lua"), read("lua_1354_flash.py"), read("lua_1359_looks.py")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
def game(t, a): i = t.index("L.execute('''" + a) + len("L.execute('''"); return t[i:t.index("''')", i)]
LINE = "\n----------------------------------------------------------------------------------------------\n-- "
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# 1. the filter
KEY = "100_FlashBack01_StartEffect"
def vision(at, on):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute(game(flash, "NOW, SENT, DID"))
    L.execute(cut("CFG.flash = { on = true", LINE + '(13.50, 23 Dec, the owner: "Ethan should'))
    L.execute(f'''ON, was = {on}, scene_object function scene_object() return {{ call = function(_, m, nm) if nm == "{KEY}" then return {{ call = function(_, q) assert(q == "get_UpdateSelf") return ON end }} end
        return was():call(m, nm) end }} end flow.num = 50 tick(1) level("{KEY}", "4-1_00", "4-1_01") tick({at}) flow.num = 100 did()''')
    return L
L = vision(1, "true"); L.execute("tick(200)")
ok(L.eval("did")() == "" and L.eval("CFG.flash.own ~= nil") and L.eval("CFG.flash.n.kept_on") == 1, "the report: the step rises as the vision begins, its script is on: the filter stays")
L.execute(f'level("{KEY}", "4-1_02") tick(2)'); ok(L.eval("CFG.flash.own") is None and L.eval("CFG.flash.n.own_left_on") == 0, "its script puts it back: over")
L = vision(1, "true"); L.execute("tick(15) flow.num = 200 ON = false tick(12)"); ok("normal" in L.eval("did")(), "a later step switches the script off: put back")
L = vision(1, "false"); L.execute("tick(12)"); ok("normal" in L.eval("did")(), "the script is off from the start (the engine room): put back as before")
L = vision(20, "true"); L.execute("tick(60)"); a = L.eval("did")(); L.execute("tick(40)"); ok(a == "" and "normal" in L.eval("did")(), "a later step, script on: it waits, but not for good")
ok(L.eval("CFG.flash.n.errors") == 0, "no errors")
# 2. the watch
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(game(looks, "NOW, SENT")); L.execute(cut("CFG.watch = {", LINE + '(13.4, the owner: "the spiders')); L.execute(game(looks, "W = CFG.watch"))
L.execute('READY = true W.theirs = nil W.receive("w|1|STAGE|STAGE") W.receive("wh|250") CFG.body.kids[2] = KID go(2) P = DISP.P["c_all/c_hp/c_stage"] I = DISP.P["c_all/c_hp_icon"]')
ok(L.eval("P.frame") == 250.0 and L.eval("W.n.drift") is None, "their health is on it, nothing drifts")
L.execute('P.frame = 900.0 W.receive("w|1|STAGE|STAGE") go(1)'); ok(L.eval("P.frame") == 250.0 and L.eval("W.n.drift") == 1, "the frame changed by itself: put on again, counted once")
L.execute('I.st = "DEFAULT" W.receive("w|1|STAGE|STAGE") go(1)'); ok(L.eval("I.st") == "STAGE" and L.eval("I.frame") == 250.0 and L.eval("W.n.drift") == 2, "the state changed by itself: put on again, with the health")
L.execute('W.receive("wh|700") W.receive("w|1|STAGE|STAGE") go(6)'); ok(L.eval("P.frame") == 700.0 and L.eval("W.n.drift") == 2, "their health changes: no drift")
L.execute('N0 = W.n.states_set W.receive("wh|400") W.show() P.frame = 1000.0 go(1)'); ok(L.eval("P.frame") == 400.0 and L.eval("W.n.drift") == 3 and L.eval("W.n.states_set == N0"), "the frame slipped before the first look: put on again, the state left alone"); L.execute('W.receive("wh|700") go(6)')
ok(L.eval("W.last_look.told") == 700 and L.eval("W.n.errors") == 0, "the last look is kept for the report, no errors")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
