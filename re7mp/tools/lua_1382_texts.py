# 13.82: a text one player reads is not put on the other one's screen; the pause mutes and gives the sound back. py -3.12 tools/lua_1382_texts.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("GS = {} CFG = { pnote = {} } X = {}")
L.execute(cut("GS.TEXT_STEPS = {", "\nfunction GS.may("))
t = L.eval("function(n, s) return GS.text_step(n, s) end")
ok(t("1WayLock", "Message") and t("1WayLock", "CheckDoor_Lock") and t("BugLock", "Message"), "a lock's text and the check before it")
ok(not t("1WayLock", "InteractTest_Lock") and not t("BackLock", "Open"), "a lock's other steps go across")
ok(not t("100_LucasDoor_Mes", "Message") and not t("Fsm_EvlinAppear", "message"), "a level script's voice stays shared")
L.execute(cut("X.NO_MESSAGE = {", "\n-- (12.29) THE SCRIPTED ONE-OFFS"))
hit = L.eval("function(all) for _, w in ipairs(X.NO_MESSAGE) do if all:find(w, 1, true) then return true end end return false end")
ok(hit("interactsendfsm/sm0000_scale_interacttxtevswitch01/c04_ship2fcorridorcpast_dynamic"), "'check the rest of this floor first' is not pressed for the other player")
ok(not hit("interactsendfsm/sm1909_saltmineliftswitch01a_push_1f/x") and not hit("interactsendfsm_chest/fsm_interacttxt_chest/sm1289_stretcher01a_itemgetgimmick"), "the lift's switch and the body's own spots still are")
L.execute("""M = { MuteSE = false, MuteMusic = true, MuteDialog = false } sdk = { get_native_singleton = function() return 1 end, find_type_definition = function() return 1 end,
    call_native_func = function(_, _, n, v) local k = n:sub(5) if n:sub(1, 4) == "get_" then return M[k] end M[k] = v end }""")
L.execute(cut("CFG.pnote.MUTE, CFG.pnote.muted", "\nfunction CFG.pnote.set_frozen("))
L.execute("CFG.pnote.sound(true) CFG.pnote.sound(true)"); ok(L.eval("M.MuteSE and M.MuteMusic and M.MuteDialog"), "frozen: silent")
L.execute("CFG.pnote.sound(false) CFG.pnote.sound(false)"); ok(L.eval("not M.MuteSE and M.MuteMusic and not M.MuteDialog"), "let go: as it was before, also what was muted already")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
