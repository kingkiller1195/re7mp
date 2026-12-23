# (13.67) The other player's watch keeps ONE display through loads, on their health: py -3.12 tools/lua_1367_watch.py (needs lupa). The stand-in of the game is the one of lua_1359_looks.py.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
looks = open(os.path.join(here, "lua_1359_looks.py"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
def game(a): i = looks.index("L.execute('''" + a) + len("L.execute('''"); return looks[i:looks.index("''')", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(game("NOW, SENT"))
L.execute(cut("CFG.watch = {", '\n----------------------------------------------------------------------------------------------\n-- (13.4, the owner: "the spiders'))
L.execute(game("W = CFG.watch"))
L.execute('''READY, ALL = true, {}
CFG.body.create = function() DISP = gui(nil) local o o = obj({ createComponent = DISP, get_Valid = function() return not o.gone and not o.taken end }) o.gui = DISP ALL[#ALL + 1] = o return o end
function living() local n = 0 for _, o in ipairs(ALL) do if not o.gone and not o.taken then n = n + 1 end end return n end
function say_hp(h) W.receive("w|1|STAGE|STAGE") W.receive("wh|" .. h) end
function load_once(taken) CFG.busy = { busy = true } go(3) if taken then for _, o in ipairs(ALL) do o.taken = true end end CFG.busy.busy = false end
function frame(p) return DISP.P[p] and DISP.P[p].frame end''')
STAGE, ICON = 'frame("c_all/c_hp/c_stage")', 'frame("c_all/c_hp_icon")'
L.execute('W.theirs = nil say_hp(250) CFG.body.kids[2] = KID go(2)')
ok(L.eval("living()") == 1 and L.eval(STAGE) == 250.0, "their watch has its display, on their health")
for hp in (900, 100, 600):
    L.execute(f'load_once() W.gui = codex say_hp({hp}) go(2)')
ok(L.eval("living()") == 1 and L.eval("#ALL") == 1, f"three loads later there is still one display, not {L.eval('living()')}")
ok(L.eval(STAGE) == 600.0 and L.eval(ICON) == 600.0 and L.eval("SCREEN") is True, "it shows their health of now, the screen is on")
L.execute('TEX = res("UI/ui2000/tex/ui2050_RenderTargetTex.rtex") load_once() W.gui = codex say_hp(600) go(2)')
ok("ui6010" in L.eval('TEX:call("get_ResourcePath")') and L.eval("living()") == 1, "a load that gave the screen my own picture back: put right, the old display taken away")
L.execute('load_once(true) W.gui = codex say_hp(420) go(2)')
ok(L.eval("living()") == 1 and L.eval(STAGE) == 420.0 and L.eval("W.n.gone") == 1, "the game did take it down: a new one is made")
L.execute('load_once(true) W.find_mine = function() return nil end say_hp(330) go(2)')
ok(L.eval("W.gui") is None and L.eval(STAGE) == 330.0 and L.eval(ICON) == 330.0 and L.eval('DISP.P["c_all/c_hp"].st') == "FOCUS", "my own watch is not found (yet): their health all the same")
L.execute('W.receive("w|0") go(1)')
ok(L.eval("living()") == 0 and L.eval("#CFG.body.kids") == 1, "they have no watch: it is taken off with its display")
ok(L.eval("W.n.errors") == 0, "no errors")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
