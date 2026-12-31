# 13.172: 21 against each other: the stock is shuffled before every hit, the same way in both games. Run: py -3.12 tools/lua_13172.py
import pathlib
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
t = (root / "tools/lua_13167.py").read_text(encoding="utf-8").replace("\r\n", "\n")
g = {"__file__": str(root / "tools/lua_13167.py")}; exec(compile(t[:t.index("h, j = pair()\n# the decider")], "tables", "exec"), g)
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
h, j = g["pair"]()
for L in (h, j): L.execute('''V.deal, V.seed, STOCK = 1, 777, {} V.master = function() return { get_field = function() return STOCK end } end
 function stock(l) STOCK = {} for i, n in ipairs(l) do STOCK[i] = card(n) end end function show() local o = {} for i, c in ipairs(STOCK) do o[i] = c.n end return table.concat(o, " ") end
 function hit() V.shuffle_for_hit() local c = table.remove(STOCK) return c.n end''')
def moves(L, mine, his): L.execute("V.moves, V.eaten = {}, {} for _ = 1, %d do V.moves[#V.moves + 1] = 'd' end for _ = 1, %d do V.eaten[#V.eaten + 1] = 'd' end" % (mine, his))
same = whole = True; drawn, order = [], set()
for n in range(1, 60):
    moves(h, n, 3); moves(j, 3, n)  # the host hits; his hit is the joiner's "his move"
    h.execute("stock({ 7, 4, 10, 8, 9, 1, 3 })"); j.execute("stock({ 3, 1, 9, 8, 10, 4, 7 })")  # a card went back at another place in each game
    a, b = h.eval("hit()"), j.eval("hit()"); same &= a == b and h.eval("show()") == j.eval("show()"); whole &= sorted([a] + list(map(int, h.eval("show()").split()))) == [1, 3, 4, 7, 8, 9, 10]
    drawn.append(a); order.add(h.eval("show()"))
ok(same, "59 hits: the same card and the same stock left in both games, however it lay before")
ok(whole, "no card is lost or doubled")
ok(len(set(drawn)) == 7 and max(drawn.count(x) for x in set(drawn)) < 20 and len(order) > 40, "every card that is left can come, and the order changes with every hit")
h.execute("stock({ 5 }) A = hit() stock({}) V.shuffle_for_hit()"); ok(h.eval("A == 5 and V.n.errors == 0"), "one card left, or none: no trouble")
h.execute("V.master = function() error('gone') end V.shuffle_for_hit()"); ok(h.eval("V.n.errors == 1"), "a table that is gone: noted, the hit goes on")
ok(src.count("V.shuffle_for_hit() end -- (13.172)") == 2, "before my hit and before theirs, not for trump cards")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
