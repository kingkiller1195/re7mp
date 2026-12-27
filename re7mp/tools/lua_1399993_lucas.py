# 13.99993 / 13.99999: Lucas's TV asks and waits for nobody, his cards, the held player's clip, the quick-select wheel. py -3.12 tools/lua_1399993_lucas.py (needs lupa). Functions are cut out of the real script.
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
# the TV (13.99999: nobody waits; who joins comes in where the other one's video is)
def tv():
    L = new(); L.execute('''CFG.gsync = { FOLLOW_S = 4, their_from = {}, put = function(f, s) R.st = s return true end, state = function() return R.st end } sdk = { find_type_definition = function() return nil end }
R = { st = "Wait", name = "sm1763_Char12A_Sit", fsm = {} } R.go = { call = function(s, m) if m == "get_Position" then return { x = 0, z = 0 } elseif m == "get_Child" then return nil end return s end }
CFG.gsync.m = { k = R } S = { to = "StartEvent", at = 100 } function st() return CFG.tvask.step("k", R, S, T0) end function film() S = { to = "VideoStart", at = T0 } CFG.gsync.their_from.k = { StartEvent = { to = "VideoStart", at = T0 } } end
M = { st = 7, ms = 0, log = {} } function M:call(m, v) if m == "get_InternalState" then return self.st elseif m == "get_ElapsedTime" then return self.ms elseif m == "get_DurationTime" then return 126000 elseif m == "get_FirstFrameTimeStamp" then return self.first or 0 elseif m == "seek" then self.log[#self.log + 1] = v / 1e6 self.first = math.max(0, math.floor((v / 1e6 - 2.483) / 5) * 5 + 2.483) * 1000 self.st = 4 self.ready = T0 + 0.1 end end
A = { get_field = function(_, n) if n == "MovieCompo" then return M elseif n == "IsPlaying" then return M.st == 7 end end }''')
    L.execute(cut("CFG.tvask = {", "\nCFG.tapejoin = {")); return L
L = tv(); L.execute("a = st()"); ok(L.eval("a") == "wait" and L.eval("CFG.tvask.q ~= nil") is True, "they sit down: I am asked")
L.execute("T0 = T0 + 4 film() a = st()"); ok(L.eval("a") is None and L.eval("CFG.tvask.q ~= nil") is True, "their video starts: mine starts too, unanswered, and the question stays")
L.execute("CFG.tvask.answer(true) R.st = 'VideoStart' T0 = T0 + 1 CFG.tvask.update(T0) run() early = R.st M.ms = 2000 CFG.tvask.film(A) CFG.tvask.update(T0) run()"); ok(L.eval("early") == "VideoStart" and L.eval("R.st") == "StartEvent" and L.eval("CFG.tvask.q == nil") is True, "yes in the middle of it: I sit down")
L = tv(); L.execute("st() CFG.tvask.answer(false) CFG.tvask.update(T0) film() a = st()"); ok(L.eval("a") is None and L.eval("CFG.tvask.q == nil") is True, "no: mine runs with theirs, not asked again")
L = tv(); L.execute("st() T0 = T0 + 16 CFG.tvask.update(T0)"); ok(L.eval("CFG.tvask.n.late") == 1 and L.eval("CFG.tvask.q == nil") is True, "no answer: the same as no")
L = tv(); L.execute("film() T0 = T0 + 10 st() M.st = 5 w = {} for i = 1, 90 do if M.st == 4 and T0 >= M.ready then M.st = 5 end w[i] = CFG.tvask.film(A) if not w[i] then break end T0 = T0 + 0.1 end")
ok(abs(L.eval("M.first / 1000 - (T0 - 100)")) < 0.15, "10 s late, a film with a way in every 5 s: held at the next one until theirs is there (%.2f s off, %d tries)" % (L.eval("M.first / 1000 - (T0 - 100)"), L.eval("#M.log")))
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
