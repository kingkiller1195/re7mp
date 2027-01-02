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

# the call after the D-series arm is the one's who answers it
L = LuaRuntime(); L.execute("X, ST = {}, 1300 CFG = { slow = { story = function() return ST end } }"); L.execute(cut("function X.own_call(key, names)", "X.phone_on = true -- (12.91,"))
k, room = "InteractSendFsm<sm0113_Phone01A_AnswerPhone@1,2", "interactsendfsm sm0113_phone01a_answerphone c03_oldhouse2fhallway02_dynamic"; own = L.eval("X.own_call")
a = own(k, room); b = own(k, "interactsendfsm sm0113_phone01a_answerphone c03_gardenarea1_dynamic"); L.execute("ST = 700"); ok(a and not b and not own(k, room), "only that call; the phone's first call and other phones as before")

# the texts of the body: each player's own; Mia at the gate: each player's own
n = cut("X.NO_MESSAGE = {", "}\n"); ok('"fsm_interacttxt_chest"' in n and '"fsm_interacttxt_leg"' in n, "the two texts of the body are not passed on")
m = cut("CFG.story.MIA = { SHARED", "function CFG.story.mia_tick"); ok("SHARED = false" in m and "if not G.SHARED then return end" in m and "if G.SHARED and o.left" in m, "walking away from Mia is neither told nor taken")

# the bar under a question
L = LuaRuntime(); L.execute("CFG, NOW, DOWN, R = { leave = {} }, 0, true, {} os = { clock = function() return NOW end } draw = { filled_rect = function(x, y, w, h, c) R[#R + 1] = { y = y, w = w, c = c } end, text = function() end } imgui = { get_display_size = function() return { x = 1920, y = 1080 } end } CFG.tapejoin = {}")
L.execute("CFG.ask = { HOLD_S = 0.6, q = {}, n = { yes = 0, no = 0 }, buttons = function() return DOWN, false end }" + cut("function CFG.ask.take(id, now, yes_only)", "-- (13.185, the owner's list: \"Controller support") + cut("function CFG.tapejoin.mid_text", "function CFG.tapejoin.report()"))
L.execute("function step(t, d) NOW, DOWN, R = t, d, {} W = CFG.ask.take('x', t) CFG.tapejoin.mid_text('Get in?   hold F = yes', 100) end step(1, false)"); a = L.eval("#R")
L.execute("step(1.1, true) step(1.4, true)"); b = L.eval("#R"); part = L.eval("R[3] and R[3].w / R[2].w") if b == 3 else None; L.execute("step(1.45, false) NOW = 1.6 R = {} CFG.tapejoin.mid_text('Get in?   hold F = yes', 100)")
ok(a == 1 and b == 3 and abs(part - 0.5) < 0.05 and L.eval("#R") == 1, "half held: half a bar; let go: gone")
L.execute("step(2, false) step(2.1, true) step(2.4, true) step(2.75, true)"); ok(L.eval("W") == True, "a full bar is the answer")

print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
