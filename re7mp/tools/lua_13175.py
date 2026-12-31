# 13.175: 21 against each other: a trump card for me that finds no place is kept and given again. Run: py -3.12 tools/lua_13175.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
i = src.index("V.OWED_MOST, V.OWED_GAP_S"); block = src[i:src.index("function V.new_round()", i)]
def table(size, have):
    L = LuaRuntime(); L.execute('''NOW, SIZE, HAND, ADD, MENU, SAID = 0, %d, %d, nil, false, {} sdk = { typeof = function(t) return t end } CFG = { marg = { jobs = {} } }
 V = { n = {}, moves = {}, owed = {}, say = function(t) SAID[#SAID + 1] = t end } function player_object() return { call = function() return { call = function() return SIZE - HAND end } end } end
 G = { get_field = function(_, f) if f == "PlayerHandItemList" then return { call = function() return HAND end } end return ADD end, call = function(_, m, ty) deal(ty) end }
 function deal(ty) ADD = { ty = ty, get_field = function(s) return s.ty end } end -- the game: one place for a card that waits; after an explanation is closed it goes in, or is thrown away
 function game() if ADD and not MENU then if HAND < SIZE then HAND = HAND + 1 LAST = ADD.ty end ADD = nil end end
 function go(s) for _ = 1, s * 10 do NOW = NOW + 0.1 V.follow_cards(G, NOW) game() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end end''' % (size, have)); L.execute(block); return L
L = table(8, 3); L.execute("deal(12) go(2)"); ok(L.eval("HAND == 4 and V.n.cards_in == 1 and #V.owed == 0 and V.n.cards_lost == nil"), "room for it: it arrives, nothing is done")
L = table(4, 4); L.execute("deal(12) go(5)"); ok(L.eval("HAND == 4 and #V.owed == 1 and V.owed[1] == 12"), "no room: noticed and kept")
L.execute("go(20)"); ok(L.eval("#V.owed == 1 and V.n.cards_lost == 1"), "and it waits quietly")
L.execute("HAND = HAND - 1 V.moves[1] = 't54' go(5)"); ok(L.eval("HAND == 4 and LAST == 12 and #V.owed == 0"), "a card is played: it is given again, once")
L = table(8, 2); L.execute("MENU = true deal(12) go(1) deal(54) go(1) MENU = false go(6)"); ok(L.eval("HAND == 4 and #V.owed == 0"), "two at once while an explanation is open: both arrive")
L = table(4, 4); L.execute("deal(12) go(1) deal(30) go(1) deal(45) go(1) HAND = 1 go(12)"); ok(L.eval("HAND == 4 and #V.owed == 0 and V.n.cards_lost == 3"), "three without room, then room: all three")
L = table(4, 4); L.execute("for k = 1, 20 do deal(10 + k) go(1) end"); ok(L.eval("#V.owed") == 8, "eight are kept at the most")
L = table(8, 4); L.execute("MENU = true deal(12) go(1) V.moves[1] = 't15' HAND = HAND - 1 MENU = false go(2)"); ok(L.eval("#V.owed == 0 and HAND == 4"), "one played in the same moment as one arrives: not given twice")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
