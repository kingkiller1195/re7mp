# 13.99992: Daughters' playroom door. py -3.12 tools/lua_1399992_rope.py (needs lupa). The rows and functions are cut out of the real script; the two doors are the level's own steps, read from its files.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''T = 100 os.clock = function() return T end tracer = { crumb = function() end } state = { role = "join" } out = {}
items = { take_out = function(id) out[#out + 1] = id end } CFG = { guard = { why = function() return "a cutscene" end } }
GS = { m = {}, n = {}, FOLLOW_S = 6, SCENE_WAIT_S = 60, note = function(t) last = t end, state = function(f) return f.st end, put = function(f, s) f.st = s return true end }
function mk(name, st) local r = { name = name, fsm = { st = st }, st = st } GS.m[name] = r return r end
function say_to(r, to, from) local u = GS.run_on(r.name) if not GS.told_step(u, from, to) then return "not told" end q = { { to = to, from = from, at = T } } return GS.serve_run(r.name, r, q, T, u) end''')
rows = cut('    { pat = "^Fsm_InteractRope$"', "    -- (13.97, 25 Dec, the owner: \"Wall doesn't break")
L.execute("GS.RUN_ON = {\n" + rows + "}")
L.execute(cut("function GS.ran_out(u, st)", "\n-- the player's parts under the TV chair")); L.execute(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine whose work"))
L.execute("D = mk('Fsm_InteractRope', 'InteractTest_AfterEvent') r = say_to(D, 'DoorLocked', 'Item_GetOff')")
ok(L.eval("r == true and D.fsm.st") == "CheckDoorAngle", "tied over there: my door goes its own way, from the closing on")
L.execute("D.fsm.st = 'DoorLocked' T = T + 7 CFG.rope.tick(T)"); ok(L.eval("D.fsm.st") == "DoorLocked" and L.eval("#out") == 0, "it got there: nothing by hand")
L.execute("C = mk('Fsm_ChangeInteract', 'EndState_Rope') r = say_to(C, 'AfterEvent2_NonRope', 'ItemCheck')")
ok(L.eval("C.fsm.st") == "EndState_Rope", "the door was tied: a rope left over there changes nothing")
L.execute("GS.m = {} D = mk('Fsm_InteractRope', 'InteractTest_AfterEvent') say_to(D, 'DoorLocked', 'Item_GetOff') D.fsm.st = 'InteractTest_AfterEvent' T = T + 7 CFG.rope.tick(T)")
ok(L.eval("D.fsm.st") == "DoorLocked" and L.eval("out[1]") == "ItemRope", "an enemy in the room turned it back: tied by hand, my rope used up")
L.execute("GS.m = {} D = mk('Fsm_InteractRope', 'ItemSelect') r = say_to(D, 'DoorLocked', 'Item_GetOff')"); ok(L.eval("D.fsm.st") == "ItemSelect" and L.eval("#q") == 1, "I am choosing my rope in this moment: waits")
L.execute("GS.m = {} D = mk('Fsm_InteractRope', 'AfterEscapeEnd_Rope') C = mk('Fsm_ChangeInteract', 'EndState_Rope') say_to(C, 'AfterEvent2_NonRope', 'ItemCheck')")
ok(L.eval("C.fsm.st") == "AfterEvent2_NonRope", "nobody tied it and they still have a rope: not tied here either")
ok(L.eval("say_to(C, 'AfterEvent2_NonRope', 'EndState_Rope')") == "not told", "Jack breaks a tied door: each game by the shared flag")
L.execute("W = mk('sm9510_DoorPlayRope01_SetSwing', 'NoSwing') say_to(W, 'Swing', 'NoSwing') one = W.fsm.st W.fsm.st = 'NoSwing' T = T + 3 say_to(W, 'Swing', 'NoSwing')")
ok(L.eval("one") == "Swing" and L.eval("W.fsm.st") == "Swing", "the rope shakes here too, every time")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
