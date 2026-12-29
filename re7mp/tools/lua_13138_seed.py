# 13.138: the BioRand seed kept with a co-op save. The real code of the script under lupa: python3 tools/lua_13138_seed.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''T, CHAT, FILES, DRAWN = 0, {}, {}, 0 os.clock = function() return T end
json = { load_file = function(f) return FILES[f] end } net_on = function() end net_send = function() end say = function() end
chat_add = function(_, t) CHAT[#CHAT + 1] = t end peer_present = function() return false end state = { role = "host" } RE7 = {}
items = { SHARE_NAMES = {}, SHARE_WORDS = {} } imgui = {} draw = { filled_rect = function() end, text = function() DRAWN = DRAWN + 1 end }
CFG = { DEFAULT_NAME = "x" }''')
ex(cut("CFG.biorand = { on = true, MSG = 66", "\n--------------------"))
ex('''B = CFG.biorand FP, FQ = "00ff00ff00ff00ff", "11ff00ff00ff00ff"
function install(seed, fp) FILES = {} if seed then FILES["re7mp_biorand.json"] = { state = "in", seed = seed, fp = fp, files = {} } end B.look() end
function kind(w) return (B.save_clash(w)) end''')
ex("install(nil)"); ok(ev("B.save_word()") == "none", "no seed installed: the save says 'none'")
ok(ev("kind('none')") is None and ev("kind(nil)") is None, "a normal save, or an older one without a word, in the normal game: nothing is said")
ok(ev("kind('77;' .. FP)") == "only_them", "a seed's save with no seed installed: warned")
ex("install('77', FP)"); ok(ev("B.save_word()") == "77;00ff00ff00ff00ff", "a seed installed: number and check code")
ok(ev("kind(B.save_word())") is None, "the same seed: nothing is said")
ok(ev("kind('none')") == "only_me" and ev("kind('78;' .. FQ)") == "other_seed" and ev("kind('77;' .. FQ)") == "other_files", "a normal save, another seed, other files of the same seed: warned")
ok(ev("kind('77;')") is None and ev("kind('<b>;1')") is None and ev("kind(5)") is None, "no check code, or nonsense: nothing is said")
ex("B.save_loaded('78;' .. FQ)"); ok(ev("#CHAT") == 1 and "seed 78, but RE7 has seed 77" in ev("CHAT[1]"), "loaded: said once, with both numbers")
ex("B.draw(T)"); ok(ev("DRAWN") == 2, "... and on the screen"); ex("T = 26 B.draw(T) DRAWN = 0 B.draw(T)"); ok(ev("DRAWN") == 0 and ev("B.save_warn") is None, "... for 25 s")
ex("B.save_loaded('77;' .. FP)"); ok(ev("#CHAT") == 1 and ev("B.save_warn") is None, "the right save afterwards: nothing")
ex("B.list_seen(2) B.draw(T)"); ok(ev("DRAWN") == 2 and ev("B.list_warn[1]").startswith("2 saves here were"), "the Load screen: how many"); ex("B.list_seen(0)"); ok(ev("B.list_warn") is None, "none: no line")
ex("B.me.state = 'unread'"); ok(ev("B.save_word()") is None and ev("kind('none')") is None, "a seed that could not be checked: nothing noted, nothing said")
print("all ok" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
