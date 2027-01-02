# 13.167: 21 Versus: whose turn it is (the round's decider, the watcher), and trump cards that the item sync played a second time.
# Two copies of the script's own CFG.vs21 with stand-ins for the table's machines. Run: py -3.12 tools/lua_13167.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
old = (root / "tools/lua_13156_real21.py").read_text(encoding="utf-8").replace("\r\n", "\n")
a = src.index("-- (13.156, 30 Dec, the owner: \"load up the survival of 21"); block = src[a:src.index("end -- do (CFG.vs21)", a) + len("end -- do (CFG.vs21)")]
BASE = old[old.index('L.execute("""') + 13:old.index('""" % role')]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def table(role, build="13.167"):
    L = LuaRuntime(unpack_returned_tuples=True); L.execute((BASE % role).replace('BUILD = "13.156"', 'BUILD = "%s"' % build)); L.execute(block)
    L.execute('''V = CFG.vs21 V.hooked = true SENT = {}
      V.state_of = function(f) return f.st end V.send_to = function(f, s) f.st = s SENT[#SENT + 1] = f.n .. ":" .. s end
      function machines() V.f, V.s, V.types = {}, {}, { [12] = "BetUp_2p" } for _, n in ipairs({ "pl", "bk", "ts", "bi", "ci" }) do V.f[n] = { n = n, st = "End", call = function() return true end } end end
      function deal() V.dealt(master(11)) V.f.ts.st, V.f.pl.st, V.f.bk.st = "Start", "startstay", "End" end
      -- one picture: what the table's machines do by themselves, then what the script does (the parts of V.step that lead the turns)
      function frame() CLOCK = CLOCK + 0.1 local f = V.f
        for k, m in pairs(f) do if V.s[k] ~= m.st then V.s[k] = m.st V.entered(k, m.st) end end
        if f.ts.st == "PL_Draw" and TS ~= "PL_Draw" then f.pl.st = "Select" elseif f.ts.st == "BK_Draw" and TS ~= "BK_Draw" then f.bk.st = "BK_CheckTakeCard" V.hold = CLOCK end TS = f.ts.st
        if f.pl.st == "PLDrawStart_PlaySecond" then f.pl.st = "Select" end
        if f.bk.st == "BK_CheckTakeCard" and not V.hold then V.hold = CLOCK end
        if f.bk.st == "new state 9AF94C00" or f.bk.st == "BK_STAY" then f.bk.st = "End" if not select(2, V.whose()) then f.pl.st = "Select" else BATTLE = true end end
        if f.bk.st == "GoTo_Battle" then BATTLE = true f.bk.st = "End" end
        if f.bi.st == "BetUp_2p" then f.bi.st = "BetEnd" end
        V.gate(CLOCK) if V.hold then V.play_his(CLOCK) end V.watch(CLOCK) if V.tell_now or CLOCK - (V.told or 0) > 1 then V.tell(CLOCK) end end
      function me(m) V.move(m) if m ~= "t12" then V.f.pl.st = "End" if not select(2, V.whose()) then V.f.bk.st = "BK_CheckTakeCard" V.hold = nil else BATTLE = true end end end
      function said(w) for _, l in ipairs(V.lines) do if l:find(w, 1, true) then return true end end return false end''')
    return L
def carry(x, y):
    for i in range(1, int(x.eval("#OUT")) + 1): y.globals()["CFG"]["vs21"]["heard"](x.eval("OUT[%d]" % i), y.eval("CLOCK"))
    x.execute("OUT = {}")
def run(h, j, n=10, link=True):
    for _ in range(n):
        h.execute("frame()"); j.execute("frame()")
        if link: carry(h, j); carry(j, h)
def pair(b2="13.167"):
    h, j = table("host"), table("join", b2)
    for L in (h, j): L.execute("V.sit(CLOCK) machines()")
    h.execute("V.tell(CLOCK)"); carry(h, j); j.execute("V.tell(CLOCK)"); carry(j, h); return h, j
SEL, WHO = 'V.f.pl.st == "Select"', "(V.whose())"
h, j = pair()
# the decider
h.execute("deal() V.f.ts.st = 'BK_Draw'"); run(h, j, 20)
ok(h.eval("V.waiting ~= nil and V.begun == nil and V.hold == nil") and not h.eval(SEL), "one table is at the round, the other not yet: it waits, nobody is asked")
j.execute("deal() V.f.ts.st = 'PL_Draw'"); run(h, j, 5)
ok(h.eval("V.begun ~= nil") and j.eval("V.begun ~= nil") and {h.eval(WHO), j.eval(WHO)} == {"me", "they"}, "both are there: it begins, one is asked, the other waits")
ok((h.eval(SEL), j.eval(SEL)) == (h.eval(WHO) == "me", j.eval(WHO) == "me"), "and it is the right one who is asked")
j.execute("V.new_round() V.deal = 7 V.round = { key = V.key(), who = 'j', check = V.check() } V.first = false V.agree()"); ok(j.eval("V.first") is True, "the host's word says who begins")
# a whole round, with trump cards
h, j = pair(); [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5)
def turn(m):
    x = h if h.eval(WHO) == "me" else j
    assert x.eval(SEL) and x.eval(WHO) == "me"; x.execute("me('%s')" % m); run(h, j, 40)
good = True
for m in ("d", "t12", "d", "s", "t12", "d", "s", "s"):
    good &= {h.eval(WHO), j.eval(WHO)} == {"me", "they"}; turn(m)
ok(good and h.eval("BATTLE") and j.eval("BATTLE"), "a round with cards, stays and trump cards: always one to move, the same in both, two stays end it")
ok(h.eval("(V.n.put_right or 0) == 0") and j.eval("(V.n.put_right or 0) == 0"), "the watcher had nothing to do")
# the watcher
h, j = pair(); [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5)
me, he = (h, j) if h.eval(WHO) == "me" else (j, h)
he.execute("V.f.pl.st = 'Select'"); run(h, j, 10); ok(not he.eval(SEL) and he.eval("V.hold ~= nil and V.n.put_right == 1") and me.eval(SEL), "asked in the other one's turn: taken back, his move is waited for")
me.execute("V.f.pl.st, V.f.bk.st = 'startstay', 'BK_CheckTakeCard'"); run(h, j, 15); ok(me.eval(SEL) and me.eval("V.hold == nil"), "my turn, but he was asked: I am asked")
me.execute("V.f.pl.st, V.f.bk.st = 'startstay', 'End'"); run(h, j, 60); n1 = me.eval(SEL); run(h, j, 40); ok(not n1 and me.eval(SEL), "nobody is asked for eight seconds: the one whose turn it is")
me.execute("me('s')"); run(h, j, 20); he.execute("me('s')"); n = he.eval("V.n.put_right"); run(h, j, 120); ok(he.eval("V.n.put_right") == n, "two stays: the way to the result is the game's, nothing is done")
# (13.169) the match of 31 Dec 06:25 as it was played: three trump cards between the two stays
h, j = pair(); [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); a, b = (h, j) if h.eval(WHO) == "me" else (j, h); right = True
for x, m in ((a,"d"),(b,"d"),(a,"s"),(b,"d"),(a,"t12"),(a,"t12"),(a,"s"),(b,"t12"),(b,"t12"),(b,"t12"),(b,"s")):
    right &= x.eval(SEL) and x.eval(WHO) == "me"; x.execute("me('%s')" % m); run(h, j, 40)
ok(right and a.eval(SEL) and a.eval(WHO) == "me" and not a.eval("BATTLE") and not b.eval("BATTLE"), "the 06:25 match: after three trump cards and a stay the first one is asked once more, neither table ends the round")
a.execute("me('s')"); run(h, j, 40); ok(a.eval("BATTLE") and b.eval("BATTLE") and h.eval("(V.n.put_right or 0) == 0") and j.eval("(V.n.put_right or 0) == 0"), "his stay ends it in both, the watcher did nothing")
h, j = pair(); [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5)
for L in (h, j): L.execute("V.round_over, V.n.put_right = true, 0 V.f.pl.st = 'Select'")
run(h, j, 60); ok(h.eval("V.n.put_right") == 0, "after the result it keeps off")
# the 31 Dec session: they are a round further and I wait for a move that never comes
h, j = pair(); [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); me, he = (h, j) if h.eval(WHO) == "me" else (j, h)
me.execute("V.old, V.deal, V.moves = { key = V.key(), moves = {} }, V.deal + 1, {} V.tell(CLOCK)"); carry(me, he); me.execute("frame = function() CLOCK = CLOCK + 0.1 end"); run(h, j, 60)
ok(he.eval("table.concat(V.eaten)") == "s" and he.eval(SEL), "counted as a stay, I can finish my round")
# (13.170) the verdict: the end of a round, the same in both
i = src.index("function V.result(m)"); res = lambda L, x: L.execute("V.sum = function() return 21, '' end V.badge = function() end V.result({ get_field = function() return %d end })" % x)
h, j = pair(); [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); res(h, 2); res(j, 1); run(h, j, 5)
ok(h.eval("V.verdict") == j.eval("V.verdict") == "1001:h" and h.eval("V.n.same_verdicts == 1 and V.differ == nil and V.round_over"), "the host lost, the joiner won: one verdict, the round is over")
[L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); res(h, 3); res(j, 3); run(h, j, 5); ok(j.eval("V.verdict") == "1002:d" and j.eval("V.n.same_verdicts == 2"), "a draw ends it too")
[L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); res(h, 1); run(h, j, 5); n = h.eval("V.differ == nil"); res(j, 3); run(h, j, 5); ok(n and h.eval("V.differ") and j.eval("V.differ and V.n.other_verdicts == 1"), "one says lost, the other a draw: noticed in both, once")
# another build
h, j = pair("13.162"); h.execute("deal() V.f.ts.st = 'PL_Draw'"); run(h, j, 3); ok(h.eval("V.begun ~= nil and V.waiting == nil"), "the other one has an older build: it does not wait for a word that never comes")
h, j = pair(); j.execute("V.round = { key = 1001, who = 'h', check = 'x' }"); h.execute("V.on, CLOCK = false, CLOCK + 7.3 V.sit(CLOCK) V.tell(CLOCK)"); carry(h, j); ok(j.eval("V.round == nil"), "a new match: the rounds of the last one count for nothing")
# trump cards that are not mine
i = src.index('    hook(MG, "setUseItemPre"'); L = table("host"); L.execute("machines() function hook(t, m, f) H = f end MG = '' sdk.to_int64 = function(v) return v end " + src[i:src.index("\n    end)\n", i) + 9].replace("\\n", " "))
L.execute("V.deal, V.first, V.begun = 1, true, 1 H({ 0, 0, 2, 12 })"); ok(L.eval("table.concat(V.moves)") == "t12", "a card in my turn is told")
L.execute("V.item = 5 H({ 0, 0, 2, 12 }) V.item, V.first = nil, false H({ 0, 0, 2, 12 })"); ok(L.eval("#V.moves == 1 and V.n.not_mine == 2"), "one that goes off while his card is played, or in his turn, is not told back")
i = src.index("function I.private("); L = LuaRuntime(); L.execute("CFG = {} I = { under_door = function() return true end } " + src[i:src.index("\nend\n", i) + 5])
ok(str(L.eval("I.private({}, 'Draw_5', {}, 'CardItems_ItemSelectReaction<@0.0,0.0,0.0')")).startswith("a trump card") and L.eval("I.private({}, 'FuseCh4', {}, 'ItemReaction<sm9247_FuseBox02A_OnOff')") is None, "the item sync leaves trump cards alone, a fuse is shared as before")
i = src.index("function I.on_message(payload, now)"); L = LuaRuntime(); L.execute("I = { n = { heard = 0, bad_message = 0 }, pend = {}, MAX_PENDING = 9, menu_block = function() end, event = function() end } CFG = {} " + src[i:src.index("\nend\n", i) + 5])
L.execute("I.on_message('i|BetUp_2p|30|BetUp_2p|CardItems_ItemSelectReaction<@0.0,0.0,0.0', 1)"); n = L.eval("#I.pend"); L.execute("I.on_message('i|SelectSuccess|5|Fuse|FuseBox<@1.0,0.0,0.0', 1)"); ok(n == 0 and L.eval("#I.pend") == 1, "and does not play one that an older build still tells")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
