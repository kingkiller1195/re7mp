# 13.84: a crank let go of halfway is told and stopped in the other game; long lists are read whole. py -3.12 tools/lua_1384_crank.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("""sent, st, blocked = {}, "SelectSuccess", 0
CFG = { marg = { jobs = {} }, mold = {}, flow = { mine_ch = 5 } } KEY = "sm2059_CrankShaft01A_PlayTurn@1"
I = { MSG = 25, n = {}, sent = { "x|" .. KEY, "x|other" }, pend = { { key = KEY }, { key = "other" } }, last_apply = { [KEY] = 1 }, event = function() end, find = function() return {} end,
  menu_block = function() blocked = blocked + 1 end, state_now = function() return st end }
function peer_present() return true end function net_send(m, t) sent[#sent + 1] = t end function clean(s) return tostring(s) end
function fsm_of(x) return x end function gfield() return { call = function(_, _, to) st = to end } end function cc() end
w = { mine = true, next = 99 }""")
L.execute(cut("I.CRANK_ENDS = {", "\nfunction I.watch_tick(now)"))
L.execute(cut("CFG.mold.ITEMS_MAX", "\n-- 12 hex characters of a GUID"))
run = "for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {}"
L.execute('I.crank_look(KEY, w, "InventorySelect", 1)'); ok(L.eval("#sent") == 0, "a crank that never turned: nothing told")
L.execute('I.crank_look(KEY, w, "SelectSuccess", 1) I.crank_look(KEY, w, "SelectSuccessEnd", 2) I.crank_look(KEY, w, "InventorySelect", 3)'); ok(L.eval("#sent") == 0, "turned to the end: nothing told")
L.execute('I.crank_look(KEY, w, "SelectSuccess", 4) I.crank_look(KEY, w, "DamageCancel", 5) I.crank_look(KEY, w, "SelectEnd", 6)')
ok(L.eval("#sent") == 1 and L.eval("sent[1]").startswith("i|DamageCancel|5|Crank|sm2059"), "let go halfway: told once")
ok(L.eval("#I.sent == 1 and I.sent[1] == 'x|other'"), "not told as used to somebody who comes later")
L.execute("w2 = { next = 99 } I.crank_look(KEY, w2, 'SelectSuccess', 1) I.crank_look(KEY, w2, 'DamageCancel', 2)"); ok(L.eval("#sent") == 1, "the other player's turn is not told back")
L.execute("I.crank_cancel(KEY, 7)" + run); ok(L.eval("st == 'DamageCancel' and blocked == 1 and #I.pend == 1 and I.last_apply[KEY] == nil"), "stopped here too, no item menu, can be taken again")
L.execute("st = 'CrankEnd' I.crank_cancel(KEY, 8)" + run); ok(L.eval("st") == "CrankEnd", "a crank that is done here stays done")
L.execute("arr = { call = function(_, m, i) if m == 'get_Count' then return N end return i end }")
L.execute("N = 640"); ok(L.eval("#CFG.mold.items(arr)") == 640, "a list of 640 is read whole when it has no get_elements")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
