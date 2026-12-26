# (13.9998) What this game shows, for the launcher's recorder, and the Delete key that marks a bug (CFG.see), in a made-up game: the block's own text runs. Run: py -3.12 tools/lua_see.py
import json, pathlib, sys, lupa.lua54 as lua
T = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
a = T.index("CFG.see = {"); BLOCK = T[a:T.index("end -- do (CFG.see)", a)] + "end"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(role="host"):
    L = lua.LuaRuntime(unpack_returned_tuples=True); L.globals().py_out = lambda t: OUT.append(t)
    L.execute("""
    NOW, KEY, MENU, SENT, DRAWN = 100, false, false, {}, {}
    os = { clock = function() return NOW end }
    state = { role = "%s", remote = {}, local_pos = { x = 1, y = 2, z = 3 }, render_pos = { x = 4, y = 5, z = 6 } }
    pstat, chat = { hp = 85 }, {}
    reframework = { is_key_down = function(_, k) assert(k == 0x2E) return KEY end, is_drawing_ui = function() return MENU end }
    draw = { text = function(t) DRAWN[#DRAWN + 1] = t end }
    FILES = { bwrite = function(n, t) assert(n == "re7mp_see_out.json") py_out(t) end }
    function net_send(k, p) SENT[#SENT + 1] = k .. ":" .. p end function net_on() end
    function read_health(e) if e.broken then error("gone") end return e.hp end
    function read_motion(e) return e.bank or 3, e.clip or 41, 0 end
    function enemy_is_dead(e) return e.dead == true end
    function foe(name, x, t) t = t or {} t.name, t.hp = name, t.hp or 1200
      t.xf = { call = function() return { x = x, y = 0, z = 3 } end } t.go = { call = function() return not t.unseen end } return t end
    CFG = { busy = { busy = false }, guard = { why = function() return WHY end }, story = { my_chapter = function() return 5 end }, disk = { slow = function() return false end }, body = {},
      mp = { peers = { [3] = { render = { x = 7, y = 8, z = 9 } } } } }
    enemy = { roots = { foe("Em3000", 1.204) }, last_scan = 100, local_roots = { foe("Em2000", 2) }, local_scan = 100 }
    """ % role)
    L.execute(BLOCK); return L
OUT = []
def run(L, sec, fps=60):
    OUT.clear()
    for _ in range(round(sec * fps)):
        L.execute("NOW = NOW + 1/%d enemy.last_scan, enemy.local_scan = NOW, NOW CFG.see.update(NOW) CFG.see.draw(NOW)" % fps)
    return [json.loads(t.s) for t in OUT]
def strict(x): raise ValueError(x)

L = game(); r = run(L, 1)
ok(len(r) == 4 and [t.seq for t in OUT] == [1, 2, 3, 4], "one second of frames: 4 writes")
ok(r[0] == {"ch": 5, "hp": 85, "me": [1, 2, 3], "p": {"2": [4, 5, 6, 0], "3": [7, 8, 9, 0]}, "e": [["Em3000", 1.2, 0, 3, 1200, 1, 1, 3, 41]]}, "what is in it: %s" % OUT[0].s)
ok(run(game("join"), .5)[0]["p"].keys() == {"1", "3"} and run(game("join"), .5)[0]["e"][0][0] == "Em2000", "a joiner: the host is 1, and its own copies")
L.execute("CFG.body = { go = { call = function() return true end }, xf = { call = function() return { x = 40, y = 5, z = 6 } end } }")
ok(run(L, .5)[0]["p"]["2"] == [40, 5, 6, 1], "a body that was left behind: where it really stands")
L.execute("CFG.body.go.call = function() return false end"); ok(run(L, .5)[0]["p"]["2"][3] == 0, "a hidden body: 0")
L.execute("CFG.crew = { b = { [3] = { slot = 3, go = { call = function() return true end }, xf = { call = function() return { x = 30, y = 8, z = 9 } end } } } }")
ok(run(L, .5)[0]["p"]["3"] == [30, 8, 9, 1], "player 3's body (CFG.crew.b): where it really stands")
L.execute("CFG.crew.b[3].hidden = true"); ok(run(L, .5)[0]["p"]["3"] == [7, 8, 9, 0], "put away: where it would be, and 0")
L.execute("enemy.roots = {} for i = 1, 20 do enemy.roots[i] = foe('Em4000_' .. i, 21 - i) end enemy.roots[21] = foe('far', 300)")
ok([e[0] for e in run(L, .5)[0]["e"]] == ["Em4000_%d" % i for i in range(20, 12, -1)], "20 around: the 8 nearest; not one 300 m away")
L.execute("enemy.roots = { foe('a', 1, { broken = true }), foe('b', 2, { dead = true, unseen = true }), foe('c', 3), { name = 'd', xf = { call = function() error('gone') end } } }")
r = run(L, .5)[0]["e"]; ok([e[0] for e in r] == ["b", "c"] and r[0][5:7] == [0, 0], "one that cannot be read is left out, the others are there; dead and hidden are said")
L.execute("enemy.roots = { foe('n', 0/0), foe('i', 2, { hp = 1/0 }), foe('m', 3, { clip = 0/0 }) } state.local_pos = { x = 0/0, y = 1/0, z = 1 } pstat.hp = 0/0 state.render_pos = { x = 0/0, y = 1, z = 1 }")
run(L, .5); t = json.loads(OUT[0].s, parse_constant=strict)
ok("nan" not in OUT[0].s and "inf" not in OUT[0].s and "me" not in t and "hp" not in t and [e[0] for e in t["e"]] == ["i", "m"] and t["e"][0][4] == -1, "a number that is none is never written: " + OUT[0].s)
L = game(); L.execute("WHY = 'loading' CFG.busy.busy = true enemy.roots[1].xf.call = function() error('read during a load') end"); r = run(L, .5)
ok(r[0]["why"] == "loading" and r[0]["e"] == [] and L.eval("CFG.see.err") is None, "a load: why, no enemies, nothing read")
L = game(); L.execute("WHY = 'a cutscene is playing'"); ok(run(L, .5)[0]["why"] == "a cutscene is playing" and len(run(L, .5)[0]["e"]) == 1, "a cutscene: why, and the enemies")
L = game(); L.execute("state.remote = nil"); ok(run(L, 1) == [], "nobody has been here: nothing is written")
L = game(); L.execute("KEY, MENU = true, true"); run(L, .5); L.execute("MENU = false"); run(L, .5)
ok(len(L.globals().SENT) == 0, "Delete in the REFramework menu, still held as it closes: no mark")
L.execute("KEY = false"); run(L, .1); L.execute("KEY = true"); run(L, 1)
ok(list(L.globals().SENT.values()) == ["91:"] and "Marked" in L.globals().DRAWN[1], "Delete held for a second: one mark, and it says so")
L.execute("KEY = false"); run(L, 3); L.execute("DRAWN = {}"); run(L, .5); ok(len(L.globals().DRAWN) == 0, "the line goes after 3 seconds")
L.execute("KEY = true"); run(L, .1); ok(len(L.globals().SENT) == 2, "pressed again: a second mark")
L = game(); L.execute("local big = string.rep('E', 60) enemy.roots = {} for i = 1, 8 do enemy.roots[i] = foe(big .. i, -30.123 - i) end"); run(L, .5)
ok(len(OUT[0].s) < 4000, "never longer than the recorder takes (%d)" % len(OUT[0].s))
sys.exit(1 if bad else 0)
