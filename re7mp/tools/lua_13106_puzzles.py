# 13.106: Not a Hero's puzzles: one time on both bomb clocks, the filter and the night vision for both.
# The real code of the script under lupa: py -3.12 tools/lua_13106_puzzles.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''NOW, SENT, SAID, CALLS, CH, PEER = 100, {}, {}, {}, 35, true os = { clock = function() return NOW end } state = { role = "host" } function say(t) SAID[#SAID + 1] = t end function player_object() return {} end
function net_send(_, t) SENT[#SENT + 1] = t end function peer_present() return PEER end function scene_object() return { call = function() return { CLOCK } end } end
CLOCK = { calcLimit = 600000, watch = 0, isExecute = true, get_field = function(s, k) return s[k] end, set_field = function(s, k, v) s[k] = v end,
  call = function(s, k) if k == "getTotalMillSceconds" then return s.calcLimit - s.watch end return { call = function() return true end } end }
HUD = { call = function(_, k) CALLS[#CALLS + 1] = k end } sdk = { typeof = function() end, hook = function() end, find_type_definition = function() return { get_method = function() end, get_field = function() return { get_data = function() return HUD end } end } end }
function flag() return { v = { on = false, call = function(s) return s.on end } } end F, N = flag(), flag()
CFG = { busy = { busy = false }, marg = { jobs = {} }, mold = { items = function(x) return x end }, story = { my_chapter = function() return CH end }, lucasgas = { MSG = 83 }, sflags = { vars = { c08_Gimmick_Get_GasMaskFilter = F, c08_Gimmick_Get_NightVision = N } } }
function jobs() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end''')
ex(cut("CFG.armbomb = {", "-- (13.106, 28 Dec, SEEN in two copies) THE GAS MASK'S FILTER"))
ex("CLOCK.watch = 100000 CFG.armbomb.tick(100)"); ok(ev("SENT[1]") == "t|500000", "the host's clock runs: its time is told")
ex("CFG.armbomb.tick(101)"); ok(ev("#SENT") == 1, "not more often than every 3 s"); ex("CLOCK.isExecute = false CFG.armbomb.tick(110)"); ok(ev("#SENT") == 1, "no bomb: nothing told")
ex("state.role = 'join' CLOCK.isExecute = true CLOCK.watch = 90000 CFG.armbomb.heard(500000)"); ok(ev("CLOCK:call('getTotalMillSceconds')") == 500000, "the joiner's is put on the host's time")
ex("CFG.armbomb.heard(500400)"); ok(ev("CFG.armbomb.n.set") == 1, "under 0.7 s apart: left alone"); ex("CLOCK.isExecute = false CFG.armbomb.heard(1000)"); ok(ev("CFG.armbomb.n.set") == 1, "no clock running here: left alone")
ex(cut("CFG.hudgear = {", "pcall(CFG.hudgear.install)"))
ex("function run(s) for i = 1, s * 5 do NOW = NOW + 0.2 CFG.hudgear.tick(NOW) jobs() end end run(6) F.v.on = true run(1)")
ok(ev("table.concat(CALLS, ',')") == "attachFilter", "the other one took the filter: the game's own call here, once")
ex("CFG.hudgear.mine[2] = NOW N.v.on = true run(2)"); ok(ev("#CALLS") == 1, "I took the night vision myself: the game did it already")
ex("CFG.busy.busy = true run(1) CFG.busy.busy = false F.v.on = false run(1) F.v.on = true run(1)"); ok(ev("#CALLS") == 1, "a load brings the flags back: no call")
ex("CH = 5 run(1) F.v.on = false run(1) F.v.on = true run(6)"); ok(ev("#CALLS") == 1, "another chapter: nothing")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
