# 13.105: Not a Hero: one body per Molded, the freed soldiers' count, a held start nobody waits for, the Versus line only in the main list, Chris's crouch flag.
# The real code of the script under lupa: py -3.12 tools/lua_13105_hero.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''JOBS, SAID, CH, PEER = {}, {}, 35, true function say(t) SAID[#SAID + 1] = t end function peer_present() return PEER end
CFG = { busy = { busy = false }, marg = { jobs = JOBS }, story = { my_chapter = function() return CH end }, body = { on_title = function() return TITLE end } }
function jobs() for i = 1, #JOBS do JOBS[i]() JOBS[i] = nil end end''')
# the count
ex(cut("CFG.rescued = {", "function CFG.lucasgas.tick()\n"))
ex('''local function var(v) return { v = v, call = function(s, k, x) if k == "set_S32" then s.v = x else return s.v end end } end
V = { Rescue1 = var(false), Rescue2 = var(false), Rescue3 = var(false), RescueCount = var(0), LastRescueNo = var(0) } CFG.rescued.find = function() return V end T = 100
function run(s) for i = 1, s * 10 do T = T + 0.1 CFG.rescued.tick(T) jobs() end end run(3)''')
ok(ev("V.RescueCount.v") == 0, "nobody freed: 0")
ex("V.Rescue2.v = true run(1)"); ok(ev("V.RescueCount.v") == 0, "the other frees one: not at once (my own script may be about to count)")
ex("run(3)"); ok(ev("V.RescueCount.v") == 1 and ev("V.LastRescueNo.v") == 2, "then counted, and which one it was")
ex("V.RescueCount.v = 2 run(3)"); ok(ev("V.RescueCount.v") == 1, "my own script counted the same one again: put right")
ex("V.Rescue1.v, V.Rescue3.v = true, true run(3)"); ok(ev("V.RescueCount.v") == 3, "all three: 3")
ex("PEER = false V.RescueCount.v = 0 run(5)"); ok(ev("V.RescueCount.v") == 0, "alone: nothing is touched")
# a held start
ex("lobby, RE7, PL = { hold_kind = 'block' }, { dlc_name = 'tape' }, nil function player_object() return PL end")
ex(cut("CFG.READY_STALE_S = 5", "-- (12.69, 7 Dec, the owner's Nightmare screenshots:"))
ok(ev("CFG.ready_stale(10) or CFG.ready_stale(100)") is False, "waiting in the menu or the black screen: kept")
ex("PL = {}"); ok(ev("CFG.ready_stale(200)") is False and ev("CFG.ready_stale(203)") is False, "a player is there: not at once")
ok(ev("CFG.ready_stale(206)") is True and ev("RE7.dlc_name") is None, "5 s of playing something else: dropped")
ex("TITLE = true lobby.stale_at = nil"); ok(ev("CFG.ready_stale(300) or CFG.ready_stale(310)") is False, "at the title: kept")
# the title's line
ex(cut("function CFG.versus.shown(menu)", "function CFG.versus.slots(menu)").replace("CFG.versus.shown", "shown"))
ex('''STEP, VALID, UPD = 0, true, true M = { call = function() return { call = function(_, k) if k == "get_Valid" then return VALID end return UPD end } end, get_field = function() return { call = function() return STEP end } end }''')
ok(ev("shown(M)") is True, "the main list: written"); ex("STEP = 5"); ok(ev("shown(M)") is False, "Extra Content: not"); ex("STEP, VALID = 0, false"); ok(ev("shown(M)") is False, "taken down: not")
ex("VALID, CFG.busy.busy = true, true"); ok(ev("shown(M)") is False, "loading: not")
# names of the player's parts
ex("P, c = { comp_by_name = {} }, { full = 'app.CH8PlayerMovement', obj = 'chris' } " + cut('            local plain = c.full:gsub', "\n        end"))
ok(ev("P.comp_by_name['app.PlayerMovement']") == "chris", "Chris's movement part is known under the plain name")
# one body, two spawn points
i = src.index("                -- (13.105, 28 Dec, the owner, watching two copies: \"molded are jumping"); blk = src[src.index("                if p.inst ~= nil then", i):src.index("                if p.inst ~= nil then\n                    local bug", i)]
ex('''M, used, name = { n = {}, note = function() end }, { [7] = true }, "Em4000_aa" function pt(a) return { inst = { get_address = function() return a end }, s = { set_field = function(s, k, v) s.cleared = k end } } end''')
ex("p = pt(7) " + blk); ok(ev("p.inst") is None and ev("p.s.cleared") == "EnemyInstance", "a Molded whose body stands in for another: asks for its own")
ex("p = pt(8) " + blk); ok(ev("p.inst ~= nil"), "a body of its own: taken")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
