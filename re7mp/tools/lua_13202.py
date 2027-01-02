# 13.202, the bug list from chapter 1 on: the new rules of the script, outside the game. Run: py -3.12 tools/lua_13202.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# the fuse cupboard's chain falls instead of being hidden
L = LuaRuntime(); L.execute('''PUT, AT, ST, BODY = nil, nil, "Interact_ChainCut_PauseStart", nil sdk = { typeof = function(t) return t end }
 local layer = { call = function(_, m, v) if m == "set_Frame" then AT = v end end } local motion = { call = function() return layer end }
 FSM, OTHER, LOCK = {}, {}, {}
 GO = { call = function(_, m) return motion end }
 CFG = { jack = { BANK = 30, remote = { path = "x/sm0316/y" } }, gmot = { rec = { m = { call = function() return { call = function() return BODY end } end } } }, prop = { chain_models = function() return { LOCK, GO } end }, molded = { machine_with = function(g) return g == GO and FSM or OTHER end },
  gsync = { has = function(f) return f == FSM end, state = function() return ST end, put = function(_, s) PUT = s return true end }, house = { job = function(_, f) f() end } }
 I = { n = {}, PEND_EVERY = 0.5, event = function() end }''')
L.execute(cut("I.CUT_S, I.CUT_FRAME", "function I.apply_one(e, now)"))
new = lambda: L.execute("PUT, AT = nil, nil E = { key = 'sm0250_ChainLocker01A_DrawerChainLock', item = 'ChainCutter', t = 100 }")
waits = lambda now: L.eval(f"I.cut_wait(E, {now}, {{}})")
new(); a = waits(100.1); b = L.eval("PUT"); waits(100.6); ok(a and b is None and L.eval("PUT") == "Interact_ChainCut" and abs(L.eval("AT") - 36) < 1, "no body shows the cut: the chain starts after half a second, as far on as the cut is")
ok(L.eval("E.fall ~= false") and waits(103.5) and not waits(103.9), "the drawer is still freed at the snap, and the chain counts as falling")
new(); L.execute("BODY = 90 CFG.gmot.cur = { bank = 30, id = 2 }"); waits(100.1); ok(L.eval("PUT") == "Interact_ChainCut" and L.eval("AT") == 90, "the body cuts: the chain goes with it, at its frame")
L.execute("PUT = nil"); waits(100.3); ok(L.eval("PUT") is None, "started once")
new(); L.execute("CFG.gmot.cur = nil"); waits(110); ok(L.eval("PUT") is None and L.eval("E.fall") == False, "old news: hidden as before, no fall")
new(); L.execute("ST = 'Interact_ChainCut_PauseEnd'"); waits(100.6); ok(L.eval("PUT") is None, "a chain that is cut already is left alone")

print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
