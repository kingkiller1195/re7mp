# (13.156) 21 at the real table: what can be checked without RE7. Two copies of the script's own CFG.vs21 block and a stand-in for the game's card lists: the same deck on both sides, who begins, a card put
# back, the message there and back (also doubled, out of date, too long), a new match, the points and the traps. And: a run is followed from a save that has none (CFG.runs).
#   python tools/lua_13156_real21.py      needs: pip install lupa
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua" / "re7mp.lua").read_text(encoding="utf-8")
a = src.index("-- (13.156, 30 Dec, the owner: \"load up the survival of 21")
block = src[a:src.index("end -- do (CFG.vs21)", a) + len("end -- do (CFG.vs21)")]
bad = 0
def check(ok, what):
    global bad
    bad += 0 if ok else 1
    print(("ok    " if ok else "FAIL  ") + what)
def copy(role):
    L = LuaRuntime(unpack_returned_tuples=True)
    L.execute("""CLOCK, OUT = 100, {}
    local real = os
    os = setmetatable({ clock = function() return CLOCK end }, { __index = real })
    state = { role = "%s", remote_name = "Other" }
    CFG = { BUILD = "13.156", mp = { lobby4 = function() return LOBBY4 == true end }, story = { my_chapter = function() return 30 end }, badges = { table21 = function() end } }
    CFG.duel = { LIVES = 10, send = function(t) assert(#t <= 180, #t) OUT[#OUT + 1] = t end, here = function() return true end }
    function peer_present() return PEER ~= false end
    re = {}
    function list_elements(l) return l end
    sdk = { get_managed_singleton = function() return nil end, PreHookResult = { SKIP_ORIGINAL = 1 } }
    draw = { text = function() end }
    function card(n) return { n = n, get_field = function(s) return s.n end, set_field = function(s, _, v) s.n = v end } end
    function master(n) local t = {} for i = 1, n do t[i] = card(i) end return { list = t, get_field = function(s) return s.list end } end
    function numbers(m) local o = {} for i, c in ipairs(m.list) do o[i] = c.n end return table.concat(o, " ") end""" % role)
    L.execute(block)
    L.execute("V = CFG.vs21 V.hooked = true")
    return L
h, j = copy("host"), copy("join")
g = lambda L, e: L.eval(e)
def carry(x, y):  # everything x said reaches y
    n = int(g(x, "#OUT"))
    for i in range(1, n + 1): y.globals()["CFG"]["vs21"]["heard"](g(x, "OUT[%d]" % i), g(y, "CLOCK"))
    x.execute("OUT = {}")
check(g(h, "V.sit(CLOCK)") and g(j, "V.sit(CLOCK)"), "both sit down")
check(g(j, "V.seed") == 0 and not g(j, "V.ready(CLOCK)"), "the joiner has no deck before the host has said it")
h.execute("V.tell(CLOCK)"); carry(h, j); j.execute("V.tell(CLOCK)"); carry(j, h)
check(g(h, "V.seed") == g(j, "V.seed") != 0 and g(h, "V.ready(CLOCK)") and g(j, "V.ready(CLOCK)"), "one seed, both ready")
same = first = whole = True
for game in range(1, 6):
    for deal in range(1, 9):
        for L in (h, j): L.execute("M = master(11) V.dealt(M)")
        x, y = g(h, "numbers(M)").split(), g(j, "numbers(M)").split()
        same &= x[:2] == y[2:4] and x[2:4] == y[:2] and x[4:] == y[4:]
        whole &= sorted(map(int, x)) == list(range(1, 12))
        first &= g(h, "V.first") != g(j, "V.first")
    for L in (h, j): L.execute("V.game, V.deal = V.game + 1, 0")
check(same, "40 deals: his two are my two, the stock is the same")
check(whole, "every deal has 1 to 11 once")
check(first, "exactly one of the two begins, every time")
back = True  # (13.157: once in some decks it was not: a card of the first four was sorted by whose it was)
for deal in range(1, 60):
    for L, order in ((h, "{3,9,1,4,11,6}"), (j, "{9,11,4,3,6,1}")): L.execute("V.game, V.deal = 7, %d V.dealt(master(11)) S = master(6) for i, n in ipairs(%s) do S.list[i].n = n end V.sort_stock(S)" % (deal, order))
    back &= g(h, "numbers(S)") == g(j, "numbers(S)")
check(back, "a card put back at another place in each game: the same order again")
for L in (h, j): L.execute("V.game, V.deal = 7, 1 V.dealt(master(11))")
h.execute("OUT = {} V.moves, V.done = {}, 0 V.move('d') V.move('t12') V.move('s') V.tell(CLOCK)"); j.execute("V.done = 0")
carry(h, j)
check(g(j, "table.concat(V.their_moves() or {}, ',')") == "d,t12,s", "the moves arrive in order")
h.execute("V.dealt(master(11)) V.tell(CLOCK)"); carry(h, j)
check(g(j, "table.concat(V.their_moves() or {}, ',')") == "d,t12,s", "I am still in the deal before: its moves are still told")
j.execute("V.dealt(master(11))")
check(g(j, "#(V.their_moves() or {1})") == 0, "the next deal begins without moves")
j.execute("V.heard('v|13.156|x|1', CLOCK) V.heard('v|', CLOCK) V.heard('v|a|b|c|d|e|f|g|h|i', CLOCK)")
check(g(j, "V.on") is True, "nonsense is not taken")
j.execute("V.heard('v|13.156|999|1|1000||0|', CLOCK)")
check(g(j, "V.apart") is True and g(j, "V.seed") == g(h, "V.seed"), "another match in the middle of a game: said, not mixed in")
h.execute("V.on = true for _ = 1, 40 do V.moves[#V.moves + 1] = 't12' end")
try: h.execute("V.tell(CLOCK)"); ok = True
except Exception as e: ok = False; print("   ", str(e)[:120])
check(ok, "a very long turn still fits into one message")
j.execute("V.heard('v|q', CLOCK)")
check(g(j, "V.left") is True, "leaving the table is heard")
h.execute("PEER = false V.on = false"); check(not g(h, "V.sit(CLOCK)"), "alone nobody sits down")
h.execute("PEER = true LOBBY4 = true"); check(not g(h, "V.sit(CLOCK)"), "not with three or four players")
check([g(h, "(function() V.game = %d return V.trap() end)()" % i) for i in (1, 2, 3, 4)] == [0, 1, 2, 0], "fingers, electricity, the saw, fingers")
# (13.187) a hit is told at the press; my own card comes a second later and must not be stopped by the guard (SEEN: "the card was on the right but not on the left"); a draw nobody announced outside my turn still is
t = copy("host")
t.execute("""PRE = {} sdk.hook = function(m, pre) PRE[m] = pre end sdk.to_managed_object = function(x) return x end
sdk.find_type_definition = function(n) return { get_method = function(_, m) return n .. "." .. m end } end
pcall(V.install) V.on, V.seed, V.f, V.s = true, 5, { pl = {} }, {} V.state_of = function() return "DrawCard" end
V.game, V.deal = 1, 1 V.dealt(master(11)) V.first, V.begun, V.eaten, V.moves, MIXED = true, true, {}, {}, 0 V.shuffle_for_hit = function() MIXED = MIXED + 1 end""")
t.execute("V.told_early('Hit')")
check(t.eval("table.concat(V.moves) == 'd' and V.whose() == 'they' and V.tell_now == true"), "a hit is told at the press")
t.execute("TAKE = PRE['app.FsmCardGame.CardGameTakeCard.start'] R1 = TAKE({}) ")
check(t.eval("TAKE ~= nil and R1 ~= 1 and #V.moves == 1 and MIXED == 1"), "my own card comes, the stock shuffled once, the move told once")
t.execute("R2 = TAKE({})")
check(t.eval("R2 == 1 and #V.moves == 1"), "another draw outside my turn is stopped")
# (13.187) the joiner sits first: the table waits with its first deal, and still does when the host's deck comes
f = copy("join"); f.execute("V.sit(CLOCK) V.wait_deal = true V.heard('v|13.156|4711|1|1000||0|', CLOCK)")
check(f.eval("V.seed == 4711 and V.wait_deal == true"), "the joiner sat first: the first deal still waits for its go")
print("all fine" if bad == 0 else "%d wrong" % bad)
raise SystemExit(1 if bad else 0)
