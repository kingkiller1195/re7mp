# (13.137) 21 against each other: two copies of the script's own CFG.duel block play whole games over a connection that loses and doubles messages. And: items taken by the other one during a load.
#   python tools/lua_13137_duel.py      needs: pip install lupa
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua" / "re7mp.lua").read_text(encoding="utf-8")
a = src.index("-- (13.137, 29 Dec, the owner on \"21\"")
duel = src[a:src.index("end -- do (CFG.duel)", a) + len("end -- do (CFG.duel)")]
bad = 0
def check(ok, what):
    global bad
    bad += 0 if ok else 1
    print(("ok    " if ok else "FAIL  ") + what)
def copy(role, seed):
    L = LuaRuntime(unpack_returned_tuples=True)
    L.execute("""CLOCK, OUT, KEYS, TITLE, SHOWN = 100, {}, {}, true, {}
    local real = os
    os = setmetatable({ clock = function() return CLOCK end }, { __index = real })
    reframework = { is_key_down = function(_, k) return KEYS[k] == true end, is_drawing_ui = function() return UI == true end }
    imgui = { get_display_size = function() return { x = 1920, y = 1080 } end }
    draw = { text = function(t, x, y, c) assert(type(t) == "string" and x and y and c) SHOWN[#SHOWN + 1] = t end, filled_rect = function(x, y, w, h, c) assert(c) end }
    CFG = { BUILD = "13.137", busy = { busy = false }, body = { on_title = function() return TITLE end }, mp = { lobby4 = function() return false end } }
    state = { role = "%s" }
    function net_send(k, p) assert(k == 85 and #p <= 180, #p) OUT[#OUT + 1] = p end
    function net_on() end
    math.randomseed(%d)""" % (role, seed))
    b = src.index("CFG.badges = { FILE")  # (13.149) the real counting for the badges with it
    L.execute(src[b:src.index("end -- do (CFG.badges)", b)] + "end CFG.badges.loaded = true CFG.badges.save = function() SAVES = (SAVES or 0) + 1 end")
    L.execute(duel)
    L.execute("""D = CFG.duel
    function frame(dt) CLOCK = CLOCK + dt SHOWN = {} D.tick(CLOCK) end
    function tap(k) KEYS = { [k] = true } frame(0.05) KEYS = {} frame(0.05) end
    function take() local o = OUT OUT = {} return table.concat(o, "\\n") end""")
    return L
import random
random.seed(7)
h, j = copy("host", 1), copy("client", 2)
longest = 0
def carry(loss=0.0):
    global longest
    for x, y in ((h, j), (j, h)):
        for p in filter(None, x.eval("take()").split("\n")):
            longest = max(longest, len(p))
            for _ in range(0 if random.random() < loss else 2 if random.random() < loss else 1):
                y.globals().D.receive(p, y.eval("CLOCK"))
def both(dt=0.05, loss=0.0):
    h.execute(f"frame({dt})"); j.execute(f"frame({dt})"); carry(loss)
j.execute("D.sit(CLOCK)"); both()
check(h.eval("D.V == nil") and "Play 21 Versus" in h.eval("(function() frame(0.05) return table.concat(SHOWN, ' ') end)()"), "the other player is told that somebody waits")
h.execute("D.sit(CLOCK)"); both(); both()
check(h.eval("D.V ~= nil") and j.eval("D.V ~= nil and D.V.round == 1"), "both sat down: the same game on both sides")
check(j.eval("D.V.hand2:sub(1,1) == '?' and not D.V.hand:find('?', 1, true)") and h.eval("D.V.hand2:sub(1,1) == '?'"), "the other one's first card is hidden, my own is not")
# whole games with bad connection
real = [0, 0]; unheard = 0; steps = games = 0; same = hidden = total = True; trumps = set()
while games < 40 and steps < 40000:
    steps += 1
    x = h if h.eval("D.V.mine_turn") else j
    ph = h.eval("D.V.phase")
    if ph != "p": x = random.choice((h, j)); x.execute("tap(D.KEYS.draw)")
    else:
        n = x.eval("#D.V.trumps"); r = random.random()
        if n and r < 0.4: i = random.randint(1, n); trumps.add(x.eval(f"D.V.trumps:sub({i},{i})")); x.execute(f"tap(0x30 + {i})")
        elif r < 0.65: x.execute("tap(D.KEYS.draw)")
        else: x.execute("tap(D.KEYS.stay)")
    if x is h: j.execute("frame(0.1)")
    else: h.execute("frame(0.1)")
    carry(0.15)
    if h.eval("D.V.phase") == "o" and ph != "o":
        games += 1
        real[1 if h.eval("D.G.lost") == "h" else 0] += 1
        unheard += h.eval("D.G.lost") == "h" and j.eval("D.V.phase") != "o"  # (lost, or not there yet: here the next cards may be dealt within the same frame, which nobody at a table does)
    g = h.eval("""(function() local G, n, seen = D.G, 0, {} for _, l in ipairs({ G.deck, G.hand.h, G.hand.j }) do for _, c in ipairs(l) do n = n + 1 if seen[c] then return false end seen[c] = true end end return n == 11 end)()""")
    total = total and g
    if j.eval("D.V.phase == 'p' and D.V.hand2:sub(1,1) ~= '?'"): hidden = False
check(games == 40, f"40 games played to the end with 15 % lost and doubled messages ({steps} key presses, {h.eval('D.n.rounds')} rounds)")
won, clean, exact = ([L.eval(f"CFG.badges.duel.{k}") for L in (h, j)] for k in ("won", "clean", "exact"))
check(won[0] == real[0] and real[1] - unheard <= won[1] <= real[1] and won[1] > 0 and sum(real) == 40 and all(c <= w for c, w in zip(clean, won)) and min(exact) > 0, f"for the badges: the winner of each game knows it (won {won}, by the referee {real}, {unheard} times the next cards were dealt in the same moment; without losing a life {clean}, rounds with exactly 21 {exact})")
check(total, "always 11 different cards on the table and in the deck")
check(hidden, "the joiner's game never knew the host's hidden card before the end of a round")
check(len(trumps) == 18, f"every kind of trump card was played ({len(trumps)} of 18)")
check(longest <= 180, f"the longest message has {longest} characters (180 fit)")
for _ in range(60): both()
check(h.eval("D.pack(D.view(D.G, 'j'))") == j.eval("D.pack(D.V)"), "after all that both show the same table")
# rules, by hand
def rule(hh, hj, lies="{}", what="show"):
    h.execute(f"D.G.phase, D.G.turn, D.G.round, D.G.hand, D.G.lies, D.G.lives, D.G.count = 'p', 'h', 1, {{ h = {{{hh}}}, j = {{{hj}}} }}, {{ h = {lies}, j = {{}} }}, {{ h = 10, j = 10 }}, 5 D.show(D.G)")
    return h.eval("D.G.lost"), h.eval("D.G.lives.h"), h.eval("D.G.lives.j")
check(rule("10,11", "9,8") == ("j", 10, 9), "21 beats 17")
check(rule("10,11,3", "9,8") == ("h", 9, 10), "over the target loses against 17")
check(rule("10,11,3", "9,8,6") == ("h", 9, 10), "both over: the higher one loses")
check(rule("10,7", "9,8") == ("-", 10, 10), "the same: nobody loses")
check(rule("10,7", "9,11", "{ { k = 'n', at = 1 }, { k = 'k', at = 2 } }") == ("j", 10, 7), "Go for 17 and Two-Up count")
# leaving, and a game that is gone
h.execute("D.sit(CLOCK)"); j.execute("UI = true tap(D.KEYS.leave)")
check(j.eval("D.want"), "keys do nothing while REFramework's window is open")
j.execute("UI = false tap(D.KEYS.leave)"); carry()
check(not j.eval("D.want") and h.eval("D.V == nil and D.want"), "the joiner left: the host waits again")
j.execute("D.sit(CLOCK)"); both(); both(); both()
check(j.eval("D.V ~= nil and D.V.round == 1"), "sat down again: a new game")
for _ in range(12): h.execute("frame(1)"); h.eval("take()")
check(h.eval("D.V == nil"), "nothing heard for 9 s: the table is cleared")
h.execute("TITLE = false frame(0.1)")
check(not h.eval("D.want"), "away from the title screen: the duel ends by itself")
# items taken by the other one while I load
L = LuaRuntime(unpack_returned_tuples=True)
b = src.index("function items.wait_for_load(payload)")
L.execute("CLOCK, DONE = 10, {} os = { clock = function() return CLOCK end } items = {} ITEM_MSG = 3 CFG = { busy = { busy = true }, together = {}, retry = {} } netmsg = { handlers = { [3] = function(p) if items.wait_for_load(p) then return end DONE[#DONE + 1] = p end } }")
L.execute(src[b:src.index("function items.retry_tick(now)", b)])
L.execute("netmsg.handlers[3]('a') CLOCK = 12 items.after_load(12) CFG.busy.busy, CFG.busy.ended_at = false, 12 items.after_load(13)")
check(L.eval("#DONE == 0"), "an item taken during my load waits until 2 s after it")
L.execute("items.after_load(14.1)")
check(L.eval("#DONE == 1"), "then it is taken out of my game")
L.execute("DONE = {} CFG.busy.busy = true CLOCK = 20 netmsg.handlers[3]('b') CFG.together.their_load_at = 21 CFG.busy.busy, CFG.busy.ended_at = false, 30 items.after_load(33)")
check(L.eval("#DONE == 0 and items.in_load_old == 1"), "their game loaded after they took it: mine stays")
print("all ok" if bad == 0 else f"{bad} FAILED")
raise SystemExit(bad)
