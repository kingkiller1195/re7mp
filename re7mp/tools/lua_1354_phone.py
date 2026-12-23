# Checks of build 13.54 (the phones ring in both games) against a small stand-in of the game: py -3.12 tools/lua_1354_phone.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

HOUSE, WASH, HALL, YARD = "c01_Corridor03_dynamic/sm2219_Phone01B_AnswerPhone", "c03_MainHouse1FWash_dynamic/sm0113_Phone01A_AnswerPhoneCodex", "c03_MainHouseHall_dynamic/sm0113_Phone01A_AnswerPhone", "c03_GardenArea1_dynamic/sm0113_Phone01A_AnswerPhone"
def game(phone, objs):  # objs: the machines of the room, name = state (False: not switched on yet)
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW = 100 os.clock = function() return NOW end SENT, FLAGS, SPENT, LOAD, NEAR = {}, {}, {}, nil, false function say() end function peer_present() return true end tracer = { crumb = function() end }
    function net_send(k, t) SENT[#SENT + 1] = t end GS = { MSG = 40, on = true, seq = 0, to_spend = SPENT, n = {}, wanted = function() error("a phone must not get this far") end }
    function GS.state(f) return f.st or nil end function GS.put(f, s) f.st = s f.puts = (f.puts or 0) + 1 return true end
    CFG = { gsync = GS, jackdo = { flag = function(n) return FLAGS[n] end }, guard = { why = function() return LOAD end } } O = {}
    function add(key, st) local par, nm = key:match("^([^/]+)/(.+)$") nm = nm or key
        local f = { st = st, refs = 0 } function f:add_ref() self.refs = self.refs + 1 end function f:release() self.refs = self.refs - 1 end
        O[key] = { f = f, nm = nm, go = { call = function() return { call = function() return { call = function() return { call = function() return par end } end } end } end } } end
    function scan() local S = {} for k, o in pairs(O) do CFG.phring.look(S, o.nm, k, o.f, o.go) end CFG.phring.found(S.phones or {}) end
    RINGS = { ["900_sm0113_TelephoneCalling"] = { State00 = "CallingPhone" }, ["500_sm0113_PhoneRinging_Washroom_FsmAreaOut"] = { CheckState = "CallingPhone" }, ["100_MainHallPhone_Call_ArriveHall_FFS"] = { State02 = "CallingPhone_Base" } }
    function run(s) for _ = 1, math.floor(s * 20 + 0.5) do NOW = NOW + 0.05 for k, o in pairs(O) do local r = RINGS[k] and RINGS[k][o.f.st] if r then P.st = r o.f.st = "StateEnd" end end
        if P.st == "CallingPhone_Base" and not NEAR then P.st = "CallingPhone" elseif P.st == "DefaultPhone" then P.st = "Ck_Interact" end CFG.phring.tick(NOW) end end''')
    L.execute(cut("CFG.phring = { on = true", "\n-- (12.65, 6 Dec, the owner")); L.execute(cut("function GS.receive(payload)", "\nfunction GS.report()")); L.execute("K = CFG.phring")
    L.eval("add")(phone, "Ck_Interact"); L.globals().P = L.globals().O[phone].f
    for k, st in objs.items(): L.eval("add")(k, st)
    L.execute("scan() run(0.2)"); return L
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1): b.eval("GS.receive")(a.eval(f"SENT[{i}]"))
    a.execute("SENT = {}"); return n
def both(a, b, s):  # the two games side by side, their messages going both ways
    for _ in range(round(s * 10)): a.execute("run(0.1)"); b.execute("run(0.1)"); carry(a, b); carry(b, a)
phone = lambda g: g.eval("P.st")
def start(g, k, st): g.globals().O[k].f.st = st

# 1. the guest house: one goes near the phone, the other is far off
S, F = "900_sm0113_TelephoneCalling", "900_sm0113_PhoneFlow_Mes00"
pair = lambda: [game(HOUSE, {S: "AreaTest", F: "Ck_Interact_CallPhone"}) for _ in range(2)]
one, two = pair(); start(one, S, "State00"); both(one, two, 0.4)
ok(phone(one) == phone(two) == "CallingPhone", "the first ring starts the other's within 0.4 s"); ok(two.eval(f"O['{S}'].f.st") == "StateEnd" and two.eval("K.n.by_script") == 1, "its own ring script did it and is done")
both(one, two, 20); ok(two.eval("#K.heard") == 0 and two.eval("P.puts") is None and one.eval("K.n.theirs") == 0, "20 s of ringing: rung once, nothing told back")
for g in (one, two): g.execute(f"P.st = 'CallingPhoneEnd' O['{F}'].f.st = 'AnswerPhone' run(0.3) P.st = 'DefaultPhone' O['{F}'].f.st = 'EndFlow' run(0.3)")
late = one.eval("SENT[1]"); both(one, two, 1); two.eval("GS.receive")("999|" + HOUSE + "|999|" + F + "|CallingPhone|0"); both(one, two, 15)
ok(late.endswith("|CallingPhoneEnd|0") and phone(one) == phone(two) == "Ck_Interact", "answered: both quiet; a ring heard after the call starts nothing"); ok(two.eval("K.n.refused") == 1, "and it is written down why")
two.execute("P.st = 'CallingPhone' run(0.2)"); ok(phone(two) == "Ck_Interact" and two.eval("K.n.silenced") == 1 and two.eval("#SENT") == 0, "my own script ringing again after the call: silenced, not told")
one, two = pair(); two.execute(f"FLAGS['c01_Main_TelephoneCall_Transition'] = true"); start(one, S, "State00"); both(one, two, 3); ok(phone(two) == "Ck_Interact", "a save where the call was heard: no ring")
one, two = pair(); start(one, S, "State00"); start(two, S, "State00"); both(one, two, 2); ok(two.eval("K.n.rang_already") == 1 and two.eval("K.n.rung_here") == 0 and phone(two) == "CallingPhone", "both rang by themselves: left alone")
one.execute("P.st = 'DefaultPhone'"); both(one, two, 6); ok(phone(two) == "CallingPhone" and phone(one) == "Ck_Interact", "theirs stops without an answer: mine, rung by my own game, goes on and theirs is not rung a second time")

# 2. a game that is behind, a phone in use, a load
one, two = game(HOUSE, {S: "AreaTest", F: "Ck_Interact_CallPhone"}), game(HOUSE, {S: False, F: False}); start(one, S, "State00"); both(one, two, 30)
ok(phone(two) == "Ck_Interact" and two.eval("next(K.heard)") is not None, "my call is not open yet: it waits while theirs rings"); start(two, S, "AreaTest"); start(two, F, "Ck_Interact_CallPhone"); both(one, two, 0.3); ok(phone(two) == "CallingPhone", "and rings as soon as it is")
one, two = game(HOUSE, {S: "AreaTest", F: "Ck_Interact_CallPhone"}), game(HOUSE, {S: False, F: False}); start(one, S, "State00"); both(one, two, 5); one.execute("P.st = 'CallingPhoneEnd'"); both(one, two, 1); start(two, S, "AreaTest"); start(two, F, "Ck_Interact_CallPhone"); both(one, two, 5)
ok(phone(two) == "Ck_Interact", "theirs was answered while mine waited: it never starts")
one, two = pair(); two.execute("P.st = 'NoCalling'"); start(one, S, "State00"); both(one, two, 2); ok(phone(two) == "NoCalling", "my player has the receiver in hand: not touched"); two.execute("P.st = 'DefaultPhone'"); both(one, two, 0.4); ok(phone(two) == "CallingPhone", "rings when it is put down")
two.execute("LOAD = 'loading' K.forget()"); ok(two.eval("P.refs") == 0 and two.eval("next(K.m)") is None, "a load gives the references back"); two.execute("P.st = 'Ck_Interact' LOAD = nil scan()"); both(one, two, 0.5); ok(phone(two) == "CallingPhone", "theirs still rings after my load: mine does again")

# 3. the laundry room: its script is not switched on until my own player crosses the trigger
S, F = "500_sm0113_PhoneRinging_Washroom_FsmAreaOut", "500_sm0113_PhoneFlow_01"
one, two = [game(WASH, {S: False, F: "Ck_Interact_CallPhone"}) for _ in range(2)]; start(one, S, "CheckState"); both(one, two, 0.5)
ok(phone(two) == "CallingPhone" and two.eval("SPENT['500_sm0113_PhoneRinging_Washroom']") and two.eval(f"SPENT['{S}']"), "the phone is set, and my trigger is switched off so it cannot ring again after the call")
one.execute("P.st = 'DefaultPhone'"); both(one, two, 15); ok(phone(two) == "CallingPhone", "with its trigger spent it is never silenced from outside: the call stays there to be answered")

# 4. the main hall: the ring that waits until the player is 3 m away
S, F = "100_MainHallPhone_Call_ArriveHall_FFS", "100_MainHallPhone_Flow_ArriveHall"
one, two = [game(HALL, {S: "State01", F: "Ck_Interact_CallPhone"}) for _ in range(2)]; two.execute("NEAR = true"); start(one, S, "State02"); both(one, two, 0.9)
ok(phone(two) == "CallingPhone" and two.eval("P.puts") == 1, "I stand next to it: it rings with theirs after all"); ok(two.eval("K.n.failed") == 0, "nothing failed")

# 5. the trailer: 30 s of ringing before the call can be answered, from a script that can ring again
F = "125_sm0113_PhoneFlow_PhoneMessage_100_TrailerHouse"
one, two = [game(YARD, {F: False}) for _ in range(2)]; one.execute("P.st = 'CallingPhone'"); both(one, two, 0.4); ok(phone(two) == "CallingPhone" and "|none|" in game(YARD, {F: False}).eval("(function() P.st = 'CallingPhone' run(0.2) return SENT[1] end)()"), "a ring with no call open yet goes across too")
one.execute("P.st = 'DefaultPhone'"); both(one, two, 0.4); ok(phone(two) == "Ck_Interact", "and stops with theirs"); one.execute("P.st = 'CallingPhone'"); both(one, two, 0.4); ok(phone(two) == "CallingPhone", "the next ring is a new one")
two.execute("run(13)"); ok(phone(two) == "Ck_Interact", "the other game is gone: a ring that was theirs ends"); start(two, F, "EndFlow"); one.execute("P.st = 'DefaultPhone'"); both(one, two, 0.4); one.execute("P.st = 'CallingPhone'"); both(one, two, 1); ok(phone(two) == "Ck_Interact", "my call there is over: ignored")

# 6. the old rules
ok('"^%d+_sm0113_PhoneRinging_' not in src and '{ "_sm0113_PhoneRinging_", "AdvancedEnd" }' not in src, "the rule of 13.38 that muted Lucas's call is gone")
L = lupa.LuaRuntime(); L.execute("GS = {}"); L.execute(cut("GS.RUN_ON = {", "\n}\n") + "}"); L.execute(cut("function GS.told_step(", "\n")); r = L.eval("function(a, b) return GS.told_step(GS.RUN_ON[1], a, b) end")
ok(r("State00", "State01") and not r("State01", "AdvancedEnd"), "the old house: the note is told as before, the step that silences is not")
L = lupa.LuaRuntime(unpack_returned_tuples=True); is_ph = L.execute("CFG = { phring = {} } local K = CFG.phring " + cut("function K.is_phone(", "\n") + " return K.is_phone")
ok(is_ph("sm0113_Phone01A_AnswerPhoneCodex") and not is_ph("100_sm0113_PhoneFlow_MainHallFromLucas") and not is_ph("sm0272_Interphone01A_PushLighting"), "only phones, not the gate's interphone")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
