# 13.107: the balancing numbers of the DLCs: ordinary enemies by chapter, Lucas, the swamp man and Nightmare's Jacks by who is near.
# The real code of the script under lupa: py -3.12 tools/lua_13107_dlcs.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('CH, state = 35, { role = "host" } CFG = { story = { my_chapter = function() return CH end }, pool = { BOSS = { em6400 = true, em3001 = true, em8001 = true, em3000 = true } }, ids = { family = function(n) return n:lower():match("^em%d%d%d%d") end } }')
ex(cut("CFG.bal = { MSG = 59", "function CFG.bal.near(")); ex(cut("function CFG.bal.boss_near()", "-- (13.60) a boss that walks to and fro")); ex(cut("function CFG.bal.pick(", "-- (13.60, the owner: \"yes pause balancing\")"))
ex('''C = {} for _, k in ipairs(CFG.bal.KEYS) do C[k[1]] = k[4] end C.hits, C.takes, C.b_hits, C.b_takes = 80, 120, 90, 110
R = {} CFG.tgt = { positions = function() return { x = 0, z = 0 }, nil end, roots = function() return R end, dist2d = function(q, x, z) return math.sqrt((q.x - x) ^ 2 + (q.z - z) ^ 2) end }
function enemy(n, d) R = { { name = n, go = { call = function() return true end }, xf = { call = function() return { x = d, z = 0 } end } } } end
function now() local k, w = CFG.bal.boss_near() local v = CFG.bal.pick(C, k, 2, w) return v.hits .. "/" .. v.takes .. "/" .. tostring(v.who) end''')
ok(ev("now()") == "80/120/nil", "Not a Hero, all at 100: the numbers for enemies, as before")
ex("C.tough_nah, C.hard_nah = 200, 150"); ok(ev("now()") == "40/180/nah", "its enemies twice as tough, hitting half as hard again")
ex("enemy('Em4500_6e2392c0d220', 5)"); ok(ev("now()") == "90/110/nil", "Lucas near: the numbers for boss fights (he had those of ordinary enemies)")
ex("C.tough_lucas = 150"); ok(ev("now()") == "60/110/lucas", "and his own on top"); ex("enemy('Em4500_6e2392c0d220', 50)"); ok(ev("now()") == "40/180/nah", "Lucas far away: the enemies' again")
ex("CH, R = 37, {} C.tough_zoe = 125"); ok(ev("now()") == "64/120/zoe", "End of Zoe: its own"); ex("enemy('Em6400CH92Battle', 3) C.hard_swamp = 200"); ok(ev("now()") == "90/220/swamp", "the swamp man")
ex("CH, R = 31, {} C.hard_night = 125"); ok(ev("now()") == "80/150/night", "Nightmare's Molded"); ex("enemy('Em8001_0396c7336aa2', 3) C.tough_njacks = 150"); ok(ev("now()") == "60/110/njacks", "Nightmare's Jack")
ex("CH, R = 5, {}"); ok(ev("now()") == "80/120/nil", "the main game: untouched"); ex("enemy('Em3000', 3)"); ok(ev("now()") == "90/110/nil", "and its bosses too")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
