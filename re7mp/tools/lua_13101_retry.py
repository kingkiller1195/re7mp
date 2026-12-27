# 13.101: a Retry forgets the scenes that were played; a story load does not. python tools/lua_13101_retry.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua54 as lupa
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
code = src[src.index("CFG.story.OLD_LEVEL_S, CFG.story.OLD_BEFORE_S"):src.index("function CFG.story.update(now)")]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('CFG = { story = { note = function() end }, retry = {}, busy = {}, body = { on_title = function() return TITLE end } } S, R, B = CFG.story, CFG.retry, CFG.busy '
              'function fill() for _, k in ipairs({ "recent", "forced", "followed", "ran_here", "by_script_at" }) do S[k] = { x = 1 } end S.running_here = {} end fill() '
              'function left() local n = 0 for _, k in ipairs({ "recent", "forced", "followed", "ran_here", "by_script_at" }) do if next(S[k]) then n = n + 1 end end return n end')
    L.execute(code); return L
L = new(); L.execute("B.busy, B.shut_started = true, 10 S.forget_tick(12) B.busy, B.ended_at = false, 15 S.forget_tick(15)")
ok(L.eval("left()") == 5 and not L.eval("S.old_level(10.5)"), "a story load: everything is kept, its scenes are told")
L = new(); L.execute("R.shared_at = 10"); ok(L.eval("S.old_level(10.2)") and L.eval("S.old_level(13.1)") is False, "right after the Retry: the old level's starts are let go by, for 3 s at most")
L.execute("B.busy, B.shut_started = true, 13 S.forget_tick(13.2)"); ok(L.eval("S.old_level(13.2)") and L.eval("left()") == 5, "the first second of the load: still the old level")
L.execute("S.running_here = { a = true } S.forget_tick(14.1)"); ok(L.eval("left()") == 5, "an old scene still runs: not yet")
L.execute("S.running_here = {} S.forget_tick(14.2)"); ok(L.eval("left()") == 0 and not L.eval("S.old_level(14.2)"), "the old level is gone: forgotten, and new scenes count")
L.execute("fill() S.forget_tick(15) B.busy, B.ended_at = false, 16 S.forget_tick(16)"); ok(L.eval("left()") == 5, "once for each Retry")
L = new(); L.execute("R.shared_at, R.pending_at, B.busy, B.shut_started = 10, 10, true, 8 S.forget_tick(11) B.busy, B.ended_at = false, 12 S.forget_tick(12)"); ok(L.eval("left()") == 5, "a Retry that waits for a load: not at that load's end")
L.execute("R.pending_at, B.busy, B.shut_started = nil, true, 13 S.forget_tick(14.1)"); ok(L.eval("left()") == 0, "but in its own load")
L = new(); L.execute("R.shared_at, B.busy, B.shut_started = 10, true, 10.1 S.forget_tick(10.3) B.busy, B.ended_at = false, 10.6 S.forget_tick(10.6)"); ok(L.eval("left()") == 0, "a load shorter than a second")
L = new(); L.execute("TITLE = true S.forget_tick(1)"); ok(L.eval("left()") == 0, "the title screen"); L.execute("fill() S.forget_tick(2)"); ok(L.eval("left()") == 5, "once for each visit")
L = new(); L.execute("CLEARED = nil S.force_clear = function(w) CLEARED = w S.standing = nil end S.standing = 'c03e01_00' TITLE = true S.forget_tick(1)"); ok(L.eval("CLEARED") == "the title screen", "(13.102) the title takes the crash mark of a scene away")
print("all fine" if not bad else f"{bad} failed"); raise SystemExit(bad and 1 or 0)
