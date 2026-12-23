# Checks of 13.65's birthday room: the shower that runs in both games, and the clown when its key is put in last. py -3.12 tools/lua_1365_bday.py (needs lupa).
# The code is cut out of the real script; the stand-in of the game is the one of lua_1359_birthday.py.
import os
here = os.path.dirname(os.path.abspath(__file__))
t = open(os.path.join(here, "lua_1359_birthday.py"), encoding="utf-8").read()
G = {"__file__": os.path.join(here, "lua_1359_birthday.py"), "__name__": "base"}; exec(compile(t[:t.index("# 1. the winding key")], "lua_1359_birthday.py", "exec"), G)
cut, game = G["cut"], G["game"]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new():
    L = game(); L.execute("GS.seq = 0 GS.MSG = 40 GS.state = function(f) local s = f.at:gsub('[^%w_]', '') return s end"); return L

# 1. the shower
RAIN = '''KEY = CFG.bday.rain.KEY S = M("ShowerOff", { ShowerOff = false, ShowerOn = false, Stop = false }) GS.m[KEY] = { fsm = S, name = "sm1807_Shower01A_OutWater", st = "ShowerOff" }
  IN = false PLAYER.comps["app.PlayerStatus"] = { call = function(_, m) assert(m == "get_isInShowerArea") return IN end } SENT = {}
  function step(v) IN = v S.at = v and "ShowerOn" or "ShowerOff" end -- what the game's own zone does with my player
  function last() return SENT[#SENT] and SENT[#SENT]:match("|water|([%w_]+)|0$") end'''
L = new(); L.execute(RAIN); L.execute("tick(3)"); ok(L.eval("#SENT") == 0, "nobody under it: nothing is told")
L.execute("step(true) tick(0.1)"); ok(L.eval("last()") == "water_on" and L.eval("#SENT") == 1, "I step under it: told")
L.execute("tick(3)"); ok(3 <= L.eval("#SENT") <= 5, "told again about once a second"); L.execute("step(false) tick(0.1)"); ok(L.eval("last()") == "water_off", "I am out of it: told")
ok(L.eval('SENT[1]:match("^(%d+)|([^|]+)|(%d+)|([%w_]+)|([%w_]+)|?(%d*)$")') is not None, "the message has the form the gimmick sync reads")
L = new(); L.execute(RAIN + ' CFG.bday.rain_heard("water_on") tick(0.1)'); ok(L.eval("S.at") == "ShowerOn" and L.eval("#SENT") == 0, "the other player stands under it: the water runs here, and is not told back")
L.execute('CFG.bday.rain_heard("water_off") tick(0.1)'); ok(L.eval("S.at") == "ShowerOff", "they go: it stops")
L.execute('CFG.bday.rain_heard("water_on") tick(5)'); ok(L.eval("S.at") == "ShowerOff", "not heard any more: it stops")
L.execute('CFG.bday.rain_heard("water_on") tick(0.1) step(true) tick(0.1) step(false) tick(0.5)'); ok(L.eval("S.at") == "ShowerOn", "I leave while they stand there: it goes on")
L.execute('step(true) CFG.bday.rain_heard("water_off") tick(0.5)'); ok(L.eval("S.at") == "ShowerOn", "they leave while I stand there: it goes on")
VALVE = ' OFF = M("State02", { State02 = false, State01 = "StateEnd", StateEnd = false }) O("300_ShowerOff", { ["via.fsm.Fsm"] = OFF })'
L = new(); L.execute(RAIN + VALVE + ' S.at = "Stop" tick(0.1)'); ok(L.eval("last()") == "water_stop", "my valve is turned: told")
L.execute('SENT = {} CFG.bday.rain_heard("water_on") tick(1)'); ok(L.eval("S.at") == "Stop", "off for good here: never switched on again")
L = new(); L.execute(RAIN + VALVE + ' CFG.bday.rain_heard("water_stop") tick(3)'); ok(L.eval("OFF.at") == "State02", "their valve: mine gets its time"); L.execute("tick(5)"); ok(L.eval("OFF.at") == "State01", "then my own script switches the shower off")
L = new(); L.execute(RAIN + ' HERE = false step(true) tick(2)'); ok(L.eval("#SENT") == 0, "alone: nothing is sent")

# 2. the clown
CLOWN = '''COIL = M("InteractTest", { InteractTest = false, SelectSuccess = "InteractPause2", InteractPause2 = "StateCheck_Pen", StateCheck_Pen = "StateSet_Interact_Written_Word", StateSet_Interact_Written_Word = "EndState", EndState = false, InteractTest_CoilSet = false })
  PEN = M("StateCheck_SetPen", { StateCheck_SetPen = false }) CO = O("Fsm_InventorySelect1_Coil", { ["via.fsm.Fsm"] = COIL }) add(CO) DOLL = M("InteractTest", { InteractTest = false, InteractEventSet = "StateCheck", InteractEventSet_v1 = "StateCheck", StateCheck = false })
  add(O("sm1685_TattooDoll_ItemSetGimmick", { ["via.fsm.Fsm"] = DOLL }, { CO, O("Fsm_InventorySelect2_Pen", { ["via.fsm.Fsm"] = PEN }) })) D = "sm1685_TattooDoll_ItemSetGimmick" CK = "Fsm_InventorySelect1_Coil<sm1685_TattooDoll_ItemSetGimmick@1"
  GUARD = M("new state 5EB269E2", { ["new state 5EB269E2"] = false, StateEnd = false }) O("200_GuardTattoo", { ["via.fsm.Fsm"] = GUARD }) EFF = O("200_PL_LoserEff", { ["via.fsm.Fsm"] = M("new state 958023C1", { ["new state 958023C1"] = false }) })
  for _, n in ipairs({ "200_PL_LoserEff" }) do local f = NAMED[n].comps["via.fsm.Fsm"] local old = f.call f.call = function(s, m, a) if m == "get_GameObject" then return EFF end return old(s, m, a) end end CFG.iuse = { pend = {} }'''
L = new(); L.execute(CLOWN); ok(L.eval("CFG.bday.fit(CK)") == "writes", "finger and quill are in: their key starts the writing"); L.execute('PEN.at = "InteractTest"'); ok(L.eval("CFG.bday.fit(CK)") is None, "no quill yet: a key like any item")
ok(L.eval('CFG.bday.fit("ItemReaction<Item@46.2")') is None, "another gimmick: nothing to do with it")
L.execute('DOLL.at = "InteractEventSet"'); ok(L.eval("CFG.bday.fit(CK)") == "over", "it writes already: nothing is fitted, the writing is not begun twice")
L = new(); L.execute(CLOWN + ' CFG.iuse.pend[1] = { key = CK } hear(D, "GlobalVariable", "InteractEventSet") tick(1)'); ok(L.eval("DOLL.at") == "InteractTest", "the step waits for the key that is still to be fitted")
L.execute('CFG.iuse.pend = {} COIL.at = "SelectSuccess" tick(0.5)'); ok(L.eval("#DOLL.been") == 0, "and while the key's machine runs up to the writing by itself"); L.execute('COIL:run() DOLL.at = "InteractEventSet" tick(1)'); ok(L.eval("#DOLL.been") == 0 and L.eval("POINTED") == 0, "it began by itself: once only")
L = new(); L.execute(CLOWN + ' COIL.at = "InteractTest_CoilSet" CFG.iuse.pend[1] = { key = CK } hear(D, "GlobalVariable", "InteractEventSet") tick(5)'); ok(L.eval("DOLL.been[1]") == "InteractEventSet" and L.eval("POINTED") == 1, "an item use that never gets fitted does not hold it for good")
L = new(); L.execute(CLOWN + ' COIL.at = "InteractTest_CoilSet" hear(D, "GlobalVariable", "InteractEventSet") tick(0.5)')
ok(L.eval("DOLL.been[1]") == "InteractEventSet" and L.eval("POINTED") == 1 and L.eval("COIL.at") == "EndState", "the press on the key: played on the stand-in"); ok(L.eval("EFF.on") is False and L.eval("GUARD.at") == "StateEnd", "LOSER is not drawn on my arm, and I do not have to look at it")
src = G["src"]; a = src[src.index("function I.apply_one(e, now)"):]; a = a[:a.index("\nend\n")]
ok(a.index("CFG.bday.fit") < a.index("I.last_apply[e.key] = now") and a.index('clown == "writes"') < a.index('"setCurrentState(System.String)", state_to'), "the item uses ask before anything is set")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
