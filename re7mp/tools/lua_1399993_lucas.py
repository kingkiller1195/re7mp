# 13.99993: Lucas's TV waits for the answer, his cards, the held player's clip, the quick-select wheel. py -3.12 tools/lua_1399993_lucas.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new(extra=""):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''T0 = 100 os.clock = function() return T0 end function say() end state = { local_pos = { x = 0, y = 0, z = 0 } } tracer = { crumb = function() end } sent = {} function net_send(_, t) sent[#sent + 1] = t end
CFG = { DEFAULT_NAME = "x", marg = { jobs = {} }, tp = { go = function() end }, busy = {}, tapejoin = { quiet = function() return true end, mid_text = function() end } } reframework = { is_drawing_ui = function() return false end, is_key_down = function() return false end }
function run() local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end ''' + extra)
    return L
# the TV
def tv():
    L = new(); L.execute('CFG.gsync = { FOLLOW_S = 4, put = function(f, s) f.st = s R.st = s return true end } R = { st = "Wait", fsm = {}, go = { call = function(s, m) return m == "get_Position" and { x = 0, z = 0 } or s end } } S = { to = "StartEvent", at = 100 } function st() return CFG.tvask.step("k", R, S, T0) end')
    L.execute(cut("CFG.tvask = {", "\nCFG.tapejoin = {")); return L
L = tv(); L.execute("a = st()"); ok(L.eval("a") == "wait" and L.eval("CFG.tvask.holds()") is True, "they sit down: I am asked, their video waits")
L.execute("CFG.tvask.answer(true) T0 = T0 + 1 a = st() run() b = st()"); ok(L.eval("a") == "wait" and L.eval("b") == "sat" and L.eval("CFG.tvask.holds()") is False, "yes: I sit, their video is let go")
L = tv(); L.execute("st() CFG.tvask.answer(false) T0 = T0 + 1 a = st()"); ok(L.eval("a") == "wait" and L.eval("CFG.tvask.holds()") is False, "no: let go at once, mine does not run ahead of theirs")
L.execute("T0 = T0 + 1 b = st() S = { to = 'VideoStart', at = T0 } c = st()"); ok(L.eval("b") == "wait" and L.eval("c") is None, "their video starts: mine runs on the stand-in, not asked again")
L = tv(); L.execute("st() T0 = T0 + 16 a = st() T0 = T0 + 11 b = st()"); ok(L.eval("a") == "wait" and L.eval("b") is None and L.eval("CFG.tvask.holds()") is False, "no answer, and their start is never heard: it goes on after 10 s")
L = tv(); L.execute("st() T0 = T0 + 40 CFG.tvask.update(T0)"); ok(L.eval("CFG.tvask.holds()") is False, "nobody asks for it any more: their game is let go")
L = tv(); L.execute("S.to = 'VideoStart' a = st()"); ok(L.eval("a") == "wait" and L.eval("CFG.tvask.holds()") is False, "an older script on the other side: asked, nothing is held")
# told twice: sitting down, and the video
L = new(); L.execute("GS = {}"); L.execute(cut("function GS.told_step(", "\n-- the player's parts under the TV chair"))
i = src.index('    { pat = "^sm1763_Char12A_Sit$"'); L.execute("U = ({" + src[i:src.index("\n    -- (13.9, 19 Dec, the owner: \"the lucas ladder", i)] + "})[1]")
ok(L.eval("GS.told_step(U, 'Wait', 'StartEvent') and GS.told_step(U, 'StartEvent', 'VideoStart') and U.also.VideoStart and not U.done.StartEvent"), "the sitting down and the video are both told")
# the cards
L = new(); L.execute('''CFG.story, CFG.door = {}, {} K = { LOCKS = {}, n = {}, note = function() end, TRY_GAP = 4, FAR_M = 25, FAR_S = 3, SLOW_S = 5, NEAR_M = 3, FLAG_NEAR_M = 6, STAND_S = 5, LONG_S = 60, dist = function(a, b) return math.abs(a.x - b.x) end,
found = function() return true end, has_none = function() return true end, look = function() return W end } CFG.miawalk = { flag = function() end } CFG.iuse = { menu_hooks = function() end } CFG.sharedkey = K''')
L.execute(cut("K.HOLDER_M = 8", "\n-- the door that is unlocked here, told again"))
L.execute('L1 = { key = "LucasCardKey2", reader = "sm0284_CardReader01A_OpenLockB", holder = true, long = 180 } K.LOCKS = { L1 } OPEN = 0 W = { shut = true, state = "OFF_State", pos = { x = 0 }, addr = 5, open = function() OPEN = OPEN + 1 return "opened" end } state.render_pos = { x = 2 } K.lock_tick(L1, T0, 1, true, false)')
ok(L.eval("L1.ready") is None, "the holder stands at the door: they put it in themselves")
L.execute("state.render_pos.x = 40 K.lock_tick(L1, T0, 1, true, false)"); ok(L.eval("L1.ready ~= nil") and L.eval("OPEN") == 0, "the holder is far away: my press uses their card, nothing opens by itself")
L.execute("K.card_in('sm0284_CardReader01A_OpenLockB<Door@29.0,-0.5,35.6') state.local_pos.x = 90 K.lock_tick(L1, T0, 1, true, false)"); ok(L.eval("OPEN") == 1, "their card is in: my reader takes it, wherever I am")
L.execute("W.state = 'InventorySelect' T0 = T0 + 9 K.lock_tick(L1, T0, 1, true, false)"); ok(L.eval("OPEN") == 1, "not while I am choosing an item at it")
# the held player's clip
L = new("CFG.jack = { n = {} } N = {} LAYER = { call = function() return N.id and { call = function(_, m) return m == 'get_MotionID' and N.id or m == 'get_MotionBankID' and 30 or N.w end } end }")
L.execute(cut("function CFG.jack.leaf_node(layer)", "\n-- Called from CFG.mbank.update"))
L.execute("N = { id = 312, w = 1 } a = CFG.jack.leaf(LAYER, 30, 340) N.w = 0.5 N.id = 313 b = CFG.jack.leaf(LAYER, 30, 340) N = {} c = CFG.jack.leaf(LAYER, 30, 300)")
ok((L.eval("a"), L.eval("b"), L.eval("c")) == (312, 312, 300), "the clip that runs in a tree is told; while two are blended the last; a plain clip stays")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
