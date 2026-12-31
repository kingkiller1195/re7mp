# Checks of 13.68, the D-series arm and head that one player carries for both (CFG.zoe), in two small stand-ins of the game that talk to each other: py -3.12 tools/lua_1368_zoe.py (needs lupa).
# The code is cut out of the real script; the bag, the level's item tests and Zoe's handover are modelled on what was read in the game's files.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = r'''NOW, HERE, FLAG, BAG, OUT, REMOVED, JOBS, ROLE, BUSY = 100, true, {}, {}, {}, {}, {}, "host", false os.clock = function() return NOW end A, B = "SerumMaterialA", "SerumMaterialB"
  function net_send(k, t) assert(k == 63) OUT[#OUT + 1] = t end function say() end function peer_present() return HERE end function as_text(v) return v end state = { role = ROLE }
  sdk = { to_managed_object = function(a) return a end, find_type_definition = function(t) assert(t == "app.fsm.ItemTest") return { get_method = function(_, m) assert(m == "itemTestSub") return m end } end, hook = function(_, f) if NOHOOK then error("no") end HOOK = f end }
  items = { have_count = function(id) return BAG[id] or 0, true end, remove_world = function(id) if not CFG.zoe.wait_removal(id, "n", 0, 0, 0) then REMOVED[id] = true end end,
    take_out = function(id, n, done) JOBS[#JOBS + 1] = function() if (BAG[id] or 0) < 1 then return end BAG[id] = BAG[id] - n done(true) end end }
  CFG = { door = { chapter = function() return CH or 5 end }, miawalk = { flag = function(n) return FLAG[n] end }, sflags = {}, busy = { busy = false }, intr = { mine_pressed = {} }, marg = { jobs = {} } }
  FA, FB, GIVEN = "c03_3_Main_GetEvlineArm", "c03_objective_EvlineFace_Get", "c03_5_Main_Give2SerumMaterialsFinished"
  DOLL, BOX = "InteractSendFsm_GetMaterial<sm1688_EvelinDoll_GetMaterial@1,1,1", "InteractSendFsm<sm1843_RecipeBox_MaterialGet@1,1,1"
  function test(id) local o = { ItemID = id, Num = 1, NumCompareType = 2 } o.get_field = function(s, k) return s[k] end o.set_field = function(s, k, v) s[k] = v end return o end
  T = { [A] = test(A), [B] = test(B) } ZA, ZB, OTHER = test(A), test(B), test("MasterKey")
  function ask(t) if HOOK then HOOK({ 0, t }) end return (BAG[t.ItemID] or 0) >= t.Num end -- itemTestSub, "Inventory", compare 2
  function level() if ask(T[A]) then FLAG[FA] = true end if ask(T[B]) then FLAG[FB] = true end ask(OTHER) end -- the two scripts that set the story flags
  function zoe() local a, b = ask(ZA), ask(ZB) if not (a and b) then return false end for _, id in ipairs({ A, B }) do if (BAG[id] or 0) > 0 then BAG[id] = BAG[id] - 1 end end FLAG[GIVEN] = true return true end
  function count() return (BAG[A] or 0) + (BAG[B] or 0) end
  function step() NOW = NOW + 1 level() CFG.zoe.update(NOW) local q = JOBS JOBS = {} for _, f in ipairs(q) do f() end end
'''
MOD = cut("CFG.zoe = { on = true", "----------------------------------------------------------------------------------------------\n-- (12.11) BUTTON PRESSES")
class Pair:
    def __init__(s, setup=""):
        s.g = []
        for role in ("host", "joiner"):
            L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE + setup); L.execute(MOD); L.execute(f'state.role = "{role}"'); s.g.append(L)
        s.flags = True; s.link = True; s.run(2)
    def run(s, n=1):
        for _ in range(n):
            for L in s.g: L.execute("step()")
            if not s.link: continue
            for L, o in (s.g, s.g[::-1]):
                for t in list(L.eval("OUT").values()): o.globals().CFG.zoe.receive(t)
                L.execute("OUT = {}")
                if s.flags:
                    for k, v in list(L.eval("FLAG").items()): o.eval("FLAG")[k] = v
    def press(s, who, key, item, gives=True, delay=6):
        me, o = s.g[who], s.g[1 - who]
        me.execute(f"CFG.intr.mine_pressed[{key}] = NOW"); o.execute(f"CFG.zoe.heard_press({key}, NOW) CFG.zoe.played({key}, NOW)"); s.run(delay)
        me.execute(f"BAG[{item}] = 1 TOLD = not CFG.zoe.is_copy({item})")
        if me.eval("TOLD"): o.execute(f"items.remove_world({item})")
        s.run(3)
        if gives: o.execute(f"EARLY = REMOVED[{item}] BAG[{item}] = 1 TOLD = not CFG.zoe.is_copy({item})")
        s.run(1)
    def bags(s): return tuple(L.eval("count()") for L in s.g)
    def ev(s, i, t): return s.g[i].eval(t)
    def alone(s, i): s.link = False; s.g[i].execute("HERE = false"); s.g = [s.g[i], s.g[i]]

p = Pair(); ok(not p.ev(0, "zoe()") and not p.ev(1, "zoe()"), "nobody found anything: Zoe accepts nothing in either game")
p.press(0, "DOLL", "A"); ok(p.ev(1, "EARLY") is None and not p.ev(1, "TOLD"), "the arm waits in the other game for its own press, and that copy is not told as a pickup")
p.run(8); ok(p.bags() == (1, 0), "the arm: only the one who pressed carries it"); ok(p.ev(1, "FLAG[FA]") and p.ev(1, "ask(ZA)") and not p.ev(1, "ask(ZB)"), "it counts for the other one, the head does not yet")
ok(p.ev(1, "OTHER.Num") == 1, "a test for another item is never touched")
p.press(0, "BOX", "B"); p.run(8); ok(p.bags() == (2, 0), "the same player takes the head: both are with them"); ok(p.ev(1, "zoe()"), "the one with the empty bag talks to Zoe: accepted")
p.run(12); ok(p.bags() == (0, 0) and p.ev(0, "FLAG[GIVEN]"), "after it neither bag has one, the story is on in both"); ok(p.ev(0, "zoe()"), "and the other game's own script can still go through")
for who in (0, 1):
    p = Pair(); p.press(0, "DOLL", "A"); p.run(8); p.press(1, "BOX", "B"); p.run(8); ok(p.bags() == (1, 1), "each holds one"); ok(p.ev(who, "zoe()"), f"player {who + 1} talks to Zoe: accepted"); p.run(12); ok(p.bags() == (0, 0), "nothing left over")
p = Pair(); p.press(0, "DOLL", "A"); p.press(0, "BOX", "B"); p.run(8); p.alone(1); p.run(60); ok(p.ev(0, "zoe()"), "the holder left for good: Zoe still accepts")
p.g[0].execute("CFG.busy.busy = true step() CFG.busy.busy = false step() step()"); ok(p.ev(0, "zoe()"), "and after a load too (the story flags are in the save)")
p = Pair(); p.press(0, "DOLL", "A"); p.run(8)
for L in p.g: L.execute("CFG.busy.busy = true CFG.zoe.update(NOW) FLAG = {} BAG = {} step() CFG.busy.busy = false OUT = {} CFG.zoe.receive('z|1|0')")
p.run(8); ok(not p.ev(0, "ask(ZA)") and not p.ev(1, "ask(ZA)") and p.ev(1, "ZA.Num") == 1, "both back to before the pickup: it does not count any more"); p.press(1, "DOLL", "A"); p.run(8); ok(p.bags() == (0, 1), "and can be picked up again, by the other one this time")
p = Pair(); p.flags = False; p.press(0, "DOLL", "A"); p.run(8); p.g[0].execute("CFG.busy.busy = true step() CFG.busy.busy = false"); p.run(7); ok(p.ev(1, "ask(ZA)") and p.bags() == (1, 0), "the holder reloads: it still counts")
p = Pair("BAG = { [A] = 1, [B] = 1 }"); p.run(30); ok(p.bags() == (2, 2), "an older save with a copy in both bags: nothing is taken"); ok(p.ev(0, "zoe()"), "Zoe accepts"); p.run(12); ok(p.bags() == (0, 0), "and both copies are gone afterwards")
p = Pair("NOHOOK = true"); p.press(0, "DOLL", "A"); p.run(30); ok(p.bags() == (1, 1), "the test cannot be answered in this game: both keep a copy, as before")
p = Pair("local g = test test = function(id) local o = g(id) o.NumCompareType = 0 return o end T = { [A] = test(A), [B] = test(B) }"); p.press(0, "DOLL", "A"); p.run(30); ok(p.bags() == (1, 1), "the test looks different from what was read: both keep a copy")
p = Pair(); p.g[0].execute("net_send = function() end"); p.press(0, "DOLL", "A"); p.run(30); ok(p.bags() == (1, 1), "the holder's build is older and says nothing: both keep a copy")
p = Pair()
for L in p.g: L.execute("CFG.intr.mine_pressed[DOLL] = NOW CFG.zoe.heard_press(DOLL, NOW)")
p.run(6)
for L in p.g: L.execute("BAG[A] = 1")
p.run(30); ok(p.bags() == (1, 0), "both press at once: one stays, never none")
p = Pair(); p.press(0, "DOLL", "A", gives=False); ok(p.ev(1, "REMOVED[A]") is None, "their pickup came, my press has not given mine yet: it stays"); p.run(50); ok(p.ev(1, "REMOVED[A]") and p.ev(1, "ask(ZA)"), "it never did: it goes from my world, and counts")
a = src.index("function X.on_message(payload, now)\n    local ch, n, key"); ok("CFG.zoe.heard_press" in src[a:a + 1200] and "CFG.zoe.played" in src and "pcall(CFG.zoe.receive, p)" in src and "pcall(CFG.zoe.update, now)" in src, "it is wired in")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
