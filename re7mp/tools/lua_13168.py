# 13.168: at the 21 table no story flag crosses over (the table's buttons are flags), and a draw or a stay outside my turn does not happen. Run: py -3.12 tools/lua_13168.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(a, b="\nend\n"): i = src.index(a); return src[i:src.index(b, i) + len(b)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
i = src.index('    DENY_WORDS = { "CMD_"'); words = src[i:src.index("},", i) + 1]
L = LuaRuntime(); L.execute('''CH, FORGOT, WENT = 5, 0, 0 tracer = {} CFG = { story = { my_chapter = function() return CH end }, busy = {} } function peer_present() WENT = WENT + 1 return false end
 FG = { on = true, n = { heard = 0, already = 0, bad_message = 0 }, vars = {}, pending = {}, pend_order = {}, done = true, dyn = {}, event = function() end, forget_after_load = function() FORGOT = FORGOT + 1 end, take_dynamic = function() end, read_some = function() READ = (READ or 0) + 1 end,
''' + words + ''' } function prefix_of(s) return (tostring(s):gsub("Flag$", "")) end ''' + fn("function FG.own_table()", "\n") + fn("function FG.allowed_name(nm)") + fn("function FG.on_message(payload, now)"))
i = src.index("function FG.update(now)"); L.execute(src[i:src.index("local ok, err = pcall(function()", i)] + " WORKED = (WORKED or 0) + 1 end")
L.execute("FG.on_message('g|X_Flag|!c03_1_Main_Go,!CMD_TakeCard,!CMD_NoTakeCard,!PL_IsFirst', 1)"); ok(L.eval("#FG.pend_order == 1 and FG.pend_order[1] == 'c03_1_Main_Go'"), "elsewhere: a story flag is taken as before, the table's buttons never")
L.execute("CH = 30 FG.on_message('g|X_Flag|!IsElectricBetGame', 1)"); ok(L.eval("#FG.pend_order == 1 and FG.n.not_at_the_table == 1"), "at the table nothing is taken")
L.execute("FG.update(1) FG.update(2)"); ok(L.eval("WORKED == nil and FORGOT == 1"), "nor told or switched; what was waiting is dropped once")
L.execute("CH = 5 FG.update(3)"); ok(L.eval("WORKED == 1 and FG.at_table == nil"), "away from it: as before")
L.execute("CFG.vs21 = { on = true } FG.update(4)"); ok(L.eval("WORKED == 1"), "against each other: from the moment one sits down")
i = src.index("    local function mine(m)"); L = LuaRuntime(); L.execute('''H, SAID, MOVES = {}, {}, {} SKIP, F = "skip", "" W = "me" V = { shuffle_for_hit = function() end, n = {}, begun = 1, f = { pl = {} }, whose = function() return W end, say = function(t) SAID[#SAID + 1] = t end, move = function(m) MOVES[#MOVES + 1] = m end, state_of = function() return ST end }
 function hook(t, m, f) H[t] = f end ''' + src[i:src.index('    hook(F .. "CardGameUseItem", "start"', i)])
L.execute("ST = 'DrawCard' A = H.CardGameTakeCard() B = H.CardGameSetPlayerNoTakeCard()"); ok(L.eval("A == nil and B == nil and MOVES[1] == 'd' and MOVES[2] == 's' and V.rest_pl == nil"), "my draw and my stay in my turn: done and told")
L.execute("W = 'they' A = H.CardGameTakeCard() B = H.CardGameSetPlayerNoTakeCard()"); ok(L.eval("A == 'skip' and B == 'skip' and #MOVES == 2 and V.n.not_my_turn == 2 and V.rest_pl == true"), "in his turn: neither done nor told")
L.execute("ST = 'End' A = H.CardGameTakeCard()"); ok(L.eval("A == nil and #MOVES == 2"), "a card that a trump card draws: untouched")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
