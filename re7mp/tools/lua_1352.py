# Checks of build 13.52 against a small stand-in of the game: py -3.12 tools/lua_1352.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. the paintings: two games, each with its own three; what one sends the other hears
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''SENT = {} function net_send(k, t) SENT[#SENT + 1] = t end P = { n = {}, MSG = 23, PENDING_S = 600, event = function() end } CFG = {}
    function painting(x, num, right) -- turns take 3 ticks, 1..4 and round again, as in the game
        local a = { RotNum = num, RotMin = 1, RotMax = 4, IsMove = false } function a:get_field(f) return self[f] end
        local c = { _IsDetailSearch = false, IsReturn = false, ReturnSuccess = false, SuccessNum = right, left = 0 }
        function c:get_field(f) if f == "ArtParamList" then return { call = function(_, m, i) return a end } end return self[f] end
        function c:set_field(f, v) self[f] = v end
        function c:call(m) if m == "initRotRight" then a.IsMove = true self.left = 3 elseif m == "getRotNumber" then return a.RotMax - a.RotNum end end
        function c:step() if self.left > 0 then self.left = self.left - 1 if self.left == 0 then a.IsMove = false a.RotNum = a.RotNum >= a.RotMax and a.RotMin or a.RotNum + 1
            if self._IsDetailSearch then self._IsDetailSearch, self.IsReturn, self.ReturnSuccess = false, true, a.RotMax - a.RotNum == right end end end end
        c.a = a return c end
    function add(x, num, right) local c = painting(x, num, right) P.arts["k" .. x] = { key = "k" .. x, x = x, y = 0, z = 0, c = c } return c end
    function press(c) c._IsDetailSearch = true c:call("initRotRight") end NOW = 0
    function tick(n) for _ = 1, n do NOW = NOW + 0.2 for _, r in pairs(P.arts) do r.c:step() end P.arts_tick(NOW) end end''')
    L.execute(cut("P.arts, P.art_heard, P.ART_EVERY", "\nfunction P.arts_scan"))
    L.execute(cut("function P.art_read(r)", "\n-- The other player's message: a stand of that name"))
    L.execute('A, B, C = add(1, 1, 1), add(2, 2, 0), add(3, 4, 2) tick(3)')
    return L
one, two = game(), game()
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1): b.eval("P.art_message")(a.eval(f"SENT[{i}]"), b.eval("NOW"))
    a.execute("SENT = {}"); return n
ok(one.eval("#SENT") == 0, "nothing is told when the room loads")
one.execute("press(A) tick(1)"); ok(one.eval("#SENT") == 0, "nothing while it turns"); one.execute("tick(5)")
ok(carry(one, two) == 1, "one press, one message"); two.execute("tick(12)")
ok(two.eval("A.a.RotNum") == 2, "the other game's painting turned the same way")
ok(two.eval("#SENT") == 0, "and does not tell it back")
one.execute("for _ = 1, 3 do press(A) tick(5) end"); carry(one, two); two.execute("tick(30)")
ok(two.eval("A.a.RotNum") == one.eval("A.a.RotNum") == 1, "three quick presses, past the end and round again")
one.execute("press(A) tick(5) press(A) tick(5) press(B) tick(5) press(B) tick(5)"); carry(one, two)
two.execute("press(C) tick(1)"); two.execute("tick(30)"); carry(two, one); one.execute("tick(30)")
same = all(one.eval(f"{k}.a.RotNum") == two.eval(f"{k}.a.RotNum") for k in "ABC")
ok(same, "both turn different paintings at once: the same in both games")
two.execute("press(C) tick(5)"); carry(two, one); one.execute("tick(30)")
for g, n in ((one, "the presser's"), (two, "the other")): ok(all(g.eval(f"{k}.IsReturn and {k}.ReturnSuccess") for k in "ABC") == all(g.eval(f"{k}.a.RotMax - {k}.a.RotNum == {k}.SuccessNum") for k in "ABC"), n + " game holds the marks its solved check reads")
ok(one.eval("A.ReturnSuccess") and two.eval("A.ReturnSuccess"), "a right painting is right in both")

# 2. where the other player's body stands
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''CFG = { low = { nr = { received = 0, used_frames = 0, bad = 0 }, ROOT = true, ROOT_TTL = 1, ROOT_DELAY_S = 0.15, ROOT_EASE = 30 }, POSE_SCENE = 32768, POSE_BUSY = 16384 } FLAG_NOPOSE = 32 F = 0
  state = { remote_changed_at = 0 } function remote_flags_now() return F end function has(f, b) return math.floor(f / b) % 2 == 1 end function say() end''')
L.execute(cut("CFG.low.ROOT_DELAY_MIN,", "\nCFG.low.root_sent_at")); L.execute(cut("function CFG.low.on_remote_root", "\nfunction CFG.low.root_finish")); L.execute("function CFG.low.root_finish(c) return c.x, c.y, c.z, c.yaw end")
L.execute('''function walk(t0, clock0, x, n) for i = 0, n do CFG.low.on_remote_root(string.format("%.3f_0_0_0_%.3f", x, clock0 + i * 0.05), t0 + i * 0.05) LAST = t0 + i * 0.05 X = CFG.low.root_place(LAST) end end''')
L.execute("walk(100, 900, 5, 40)"); ok(abs(L.eval("X") - 5) < 0.1, "the body stands at their place")
L.execute("walk(200, 3, 70, 40)"); ok(abs(L.eval("X") - 70) < 0.1, "their game started again (its clock went back): the body goes to the new place")
L.execute("function far(now, x, cx) state.remote_changed_at = now return CFG.low.root_far(now, x, 0, 0, { x = cx, y = 1.6, z = 0 }) end")
ok(not L.eval("far(1, 0, 1)") and not L.eval("far(2, 0, 9)") and L.eval("far(3, 0, 9)"), "9 m from their camera for a second: to the camera")
ok(not L.eval("far(4, 0, 1)") and not L.eval("far(5, 0, 9)"), "back together: starts again")
L.execute("F = 32768"); ok(not L.eval("far(9, 0, 9)"), "not in a cutscene of theirs")

# 3. a dead mark that stayed, and my eyes while I fly
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''FLAG_NOPOSE = 32 function has(f, b) return math.floor(f / b) % 2 == 1 end function peer_present() return true end H = { who_is_there = function() return "x" end } pstat = { remote = { dead = true } }
  state = { remote_changed_at = 0, remote_flags = 32, local_pos = { x = 1 } } CFG = { dw = { note = function() end, cam = {} } }''')
L.execute(cut("function CFG.dw.remote_dead(now)", "\n-- (12.53, 4 Dec")); L.execute(cut("function CFG.dw.eye()", "\n-- Unharmable:"))
L.execute("function at(t, f) state.remote_changed_at, state.remote_flags = t, f return CFG.dw.remote_dead(t) end")
ok(all(L.eval(f"at({t}, 32)") for t in range(1, 20)), "dead and spectating: hidden for as long as it lasts")
ok(L.eval("at(20, 0)") and L.eval("at(22, 0)") and not L.eval("at(24, 0)"), "walking about for 3 s: not dead")
ok(L.eval("CFG.dw.eye().x") == 1, "alive: my own place")
L.execute("CFG.dw.dead = true CFG.dw.cam = { on = true, lx = 7, ly = 0, lz = 0 }"); ok(L.eval("CFG.dw.eye().x") == 7, "flying: the camera")
print("FAILED" if bad else "all fine")
