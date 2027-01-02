# 13.212, 21 together against Hoffman: two games at pretended tables (the real code of CFG.team21, the machines are made up after the level's files). Run: py -3.12 tools/lua_13212_21.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
GAME = r"""
NOW, SENT, SHOWN, DREW, GAVE, USED = 100, {}, "", {}, {}, {} os.clock = function() return NOW end
function peer_present() return true end function net_send(k, p) SENT[#SENT + 1] = p end function net_on() end
function list_elements(t) return t end
HOOK = {} sdk = { PreHookResult = { SKIP_ORIGINAL = "skip" }, to_ptr = function(x) return x end, to_int64 = function(x) return x end, to_managed_object = function(x) return x end, typeof = function(t) return t end,
  hook = function(m, pre, post) HOOK[m] = HOOK[m] or {} table.insert(HOOK[m], { pre, post }) end, get_managed_singleton = function() return G end,
  find_type_definition = function(t) return { get_method = function(_, m) return t .. "." .. m end, get_fields = function() local o = {} for i, n in pairs({ [7] = "BetUp_1", [9] = "Remove" }) do o[#o + 1] = { is_static = function() return true end, get_data = function() return i end, get_name = function() return n end } end return o end } end }
function run(m, orig, ...) local a, skip = { 0, ... }, false for _, h in ipairs(HOOK[m] or {}) do if h[1](a) == "skip" then skip = true end end if not skip and orig then orig() end for _, h in ipairs(HOOK[m] or {}) do h[2](1) end return skip end
function machine(name, s, has) return { s = s, add_ref = function() end, call = function(self, n, v) if n == "get_GameObject" then return { call = function() return name end } elseif n == "setCurrentState(System.String)" then self.s = v self.new = true
  elseif n == "hasState(System.String)" then return has and has[v] or false elseif n == "getCurrentState(System.UInt32)" then return self.s elseif n == "get_Valid" then return true end end } end
local cards = { BetUp_1 = true, Remove = true }
PL, CI, BK, BI = machine("PLDrawPhase_Test", "startstay"), machine("CardItems_Action", "stay", cards), machine("BKDrawPhase_Test", "End"), machine("BK_CardItems_Action", "stay", cards)
function scene_object() return { call = function() return { PL, CI, BK, BI } end } end
function card(n) return { n = n, get_field = function(self) return self.n end, set_field = function(self, _, v) self.n = v end } end
M = { f = { CardList = {}, StockCardList = {} }, get_field = function(self, k) return self.f[k] end }
HAND = {} G = { get_field = function(_, k) if k == "NowMaster" then return M elseif k == "PlayerHandItemList" then return HAND end end, call = function(self, n, v) if n == "addPlayerHandItem" then run("app.CardGameManager.addPlayerHandItem", function() GAVE[#GAVE + 1] = v end, self, v) elseif n == "getItemDataID" then return "card" .. v end end }
function player_object() return { call = function() return nil end } end
state = { role = ROLE, remote_name = "Ann" }
CFG = { BUILD = "1", DEFAULT_NAME = "?", story = { my_chapter = function() return 30 end }, marg = { jobs = {} }, busy = {}, mp = { sign = function() return "" end }, tapejoin = { mid_text = function(t) SHOWN = t end } }
CFG.vs21 = { on = false, man = function() return G end, master = function() return M end, state_of = function(f) return f.s end, send_to = function(f, s) f:call("setCurrentState(System.String)", s) end }
"""
TABLE = r"""
-- the made-up table: HOFF = what this game's own Hoffman would do
function deal(nums, fixed) local c = {} for i, n in ipairs(nums) do c[i] = card(n) end M.f.CardList = c run("app.CardGameMaster.shuffle", nil, M, table.unpack(fixed or { 0, 0, 0, 0 })) DREW = {} PL.s = "Select" end
function cards() local t = {} for i, c in ipairs(M.f.CardList) do t[i] = c.n end return table.concat(t, " ") end
function press(x) if x == "d" then PL.s = "DrawCardMessage" elseif x == "s" then PL.s, PL.new = "NoDraw", true else USE(x) end end
function USE(ty) local act = { get_field = function(_, k) return k == "Type" and 2 or ty end, get_address = function() return ty end } CI.s = "x" if not run("app.FsmCardGame.CardGameUseItem.start", function() USED[#USED + 1] = ty end, act) then CI.s = "BetEnd" end end
TYPES = { BetUp_1 = 7, Remove = 9 }
function engine()
  if PL.s == "BanTakeCardCheck" then PL.s = "Hit" elseif PL.s == "Hit" or PL.s == "DrawCardMessage" then PL.s = "DrawCard" PL.new = true end
  if PL.s == "DrawCard" and PL.new then PL.new = false if not run("app.FsmCardGame.CardGameTakeCard.start", function() DREW[#DREW + 1] = "me" end, {}) then PL.s = "End" BK.s = "BK_CheckTakeCard" BK.new = true end
  elseif PL.s == "NoDraw" and PL.new then PL.new = false if not run("app.FsmCardGame.CardGameSetPlayerNoTakeCard.start", function() DREW[#DREW + 1] = "stay" end, {}) then PL.s = "End" BK.s = "BK_CheckTakeCard" BK.new = true end end
  if CI.new and TYPES[CI.s] then CI.new = false USE(TYPES[CI.s]) end
  if BI.new and TYPES[BI.s] then BI.new = false HISCARD = TYPES[BI.s] BI.s = "BetEnd" end
  if BK.s == "BK_CheckTakeCard" and BK.new then BK.new = false
    if HOFFCARD and ROLE == "host" then run("app.CardGameManager.setUseItemPre", nil, G, 1, HOFFCARD) HISCARD, HOFFCARD = HOFFCARD, nil end
    run("app.FsmCardGame.CardGameBankerCheckTakeCard.start", function() BK.s, BK.new = HOFF == "d" and "new state 9AF94C00" or "BK_STAY", true end, {})
  elseif BK.s == "new state 9AF94C00" and BK.new then BK.s = "BK_TakeCard" run("app.FsmCardGame.CardGameTakeCard.start", function() DREW[#DREW + 1] = "he" end, {}) BK.s, PL.s = "End", "Select"
  elseif BK.s == "BK_STAY" and BK.new then run("app.FsmCardGame.CardGameSetBankerNoTakeCard.start", function() DREW[#DREW + 1] = "hestays" end, {}) BK.s, PL.s = "End", "Select" end
end
function tick(dt) NOW = NOW + dt CFG.team21.tick(NOW) while #CFG.marg.jobs > 0 do table.remove(CFG.marg.jobs, 1)() end engine() end
"""
code = cut("CFG.team21 = { on = true", "net_on(CFG.team21.MSG")
def game(role):
    L = LuaRuntime(); L.execute(f"ROLE = '{role}'"); L.execute(GAME); L.execute("math.randomseed(1) " + code); L.execute(TABLE); return L
h, j = game("host"), game("join")
def go(s, dt=0.05):
    for _ in range(int(s / dt)):
        for a, b in ((h, j), (j, h)):
            a.execute(f"tick({dt})")
            for p in list(a.eval("SENT").values()): b.globals().P = p; b.execute("CFG.team21.hear(P, NOW)")
            a.execute("SENT = {}")
        h.execute("NOW = NOW") 
both = lambda e: (h.eval(e), j.eval(e))
go(3)
h.execute("deal({ 5, 3, 9, 1, 2, 4, 6, 7, 8, 10, 11 }, { 5, 0, 0, 0 })"); j.execute("deal({ 5, 11, 2, 7, 1, 3, 4, 6, 8, 9, 10 }, { 5, 0, 0, 0 })")
c = both("cards()"); ok(c[0] == c[1] and c[0].split()[0] == "5", "both tables have the same cards, the story's own card stays: " + c[0]); ok(sorted(map(int, c[0].split())) == list(range(1, 12)), "every card once")
go(1); ok(both("CFG.team21.was_with") == (True, True), "they know it")
h.execute("press('d')"); go(3); ok(both("#DREW") == (0, 0) and h.eval("PL.s") == "Select", "one vote: nothing is drawn yet"); ok("You: Hit" in h.eval("SHOWN") and "Ann: Hit" in j.eval("SHOWN"), "shown to both: " + j.eval("SHOWN"))
h.execute("HOFF = 'd'"); j.execute("HOFF = 's'"); j.execute("press('d')"); go(3)
ok(both("table.concat(DREW, ' ')") == ("me he", "me he"), "both want a card: drawn at both, and Hoffman does at the joiner's what the host's does: " + str(both("table.concat(DREW, ' ')")))
h.execute("press('s')"); j.execute("press('d')"); go(6); ok(both("#DREW") == (2, 2), "they differ: nothing yet"); go(10); d = both("table.concat(DREW, ' ')"); ok(d[0] == d[1] and h.eval("#DREW") >= 3, "then a coin, the same for both: " + d[0])
n = h.eval("#DREW"); j.execute("press('s')"); go(15); ok(h.eval("#DREW") == n, "one alone waits"); go(8); d = both("table.concat(DREW, ' ')"); ok(d[0] == d[1] and h.eval("#DREW") > n, "... and then counts: " + d[0])
h.execute("press(7)"); go(1); ok(h.eval("#USED") == 0 and h.eval("CI.s") == "stay", "a trump card is a vote too, it stays in the hand"); j.execute("press(7)"); go(3); ok(both("USED[1]") == (7, 7), "both: it is played at both tables")
h.execute("HOFFCARD, HOFF = 9, 's'"); h.execute("press('s')"); j.execute("press('s')"); go(4); ok(j.eval("HISCARD") == 9, "Hoffman's trump card comes at the joiner's too"); d = both("table.concat(DREW, ' ')"); ok(d[0] == d[1], "still the same: " + d[1])
h.execute("G:call('addPlayerHandItem', 9)"); j.execute("G:call('addPlayerHandItem', 7)"); go(2); ok(both("table.concat(GAVE, ' ')") == ("9", "9"), "a new trump card: the host's, in both hands")
j.execute("CFG.team21.mates = {} NOW = NOW + 20 CFG.team21.hear = function() end"); [j.execute("tick(0.05)") for _ in range(20)]; n = j.eval("#DREW"); j.execute("press('d')"); [j.execute("tick(0.05)") for _ in range(20)]; ok(j.eval("#DREW") > n, "the other one is gone: my press plays at once, as in the game without the mod")
ok(both("CFG.team21.n.errors") == (0, 0), "no errors " + str(both("CFG.team21.last_error")))
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
