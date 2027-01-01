# 13.198: a sound object the game took away is made again, the player is found without a walk of the scene, small moves are logged once. Run: py -3.12 tools/lua_13198_gone.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute("""
function obj(t) t.call = function(s, m, ...) local v = s.m[m] if v == nil then error("gone " .. m) end if type(v) == "function" then return v(s, ...) end return v end return t end
function go(valid) return obj({ m = { get_Valid = valid } }) end
S = { parts = {}, paths = {}, STANDIN = {}, MAX_PARTS = 9, missing = {}, n = { build_failed = 0 }, event = function() end } built = 0 F = "room"
function folder_of_player() return F end
function S.build(k) built = built + 1 return { go = go(true), folder = F, no = built } end
""")
L.execute(cut("S.REMAKE_S = 3", "-- one thing to play now"))
r = L.eval("function(t) local p = S.part_for('wp1', t) return p and p.no end")
ok(r(1) == 1 and r(2) == 1, "a living sound object is kept")
L.execute("S.parts.standin.go.m.get_Valid = false"); ok(r(10) == 2, "one that is gone is made again")
L.execute("S.parts.standin.go.m.get_Valid = nil"); ok(r(11) is None and r(14) == 3, "gone again at once: not before 3 s, and one that raises an error counts as gone")
ok(L.eval("S.alive(nil)") is False and L.eval("S.alive({})") is False, "no object at all is not alive")
L.execute("""
mgr = { player_checked = -100 } state = {} walks = 0 inv, all, clock = {}, {}, 100 os = { clock = function() return clock end } CFG = { latejoin = {} } sdk = { typeof = function() end } function say() end
function thing(name, x) local g g = obj({ m = { get_Name = name, get_Transform = function() return obj({ m = { get_Position = { x = x, y = 0, z = 0 } } }) end } }) return g end
function comp(g) return obj({ m = { get_GameObject = g } }) end
function is_player_name(n) return n:match("^Pl%d%d%d%d$") ~= nil end
function scene_object() return obj({ m = { ["findComponents(System.Type)"] = { get_elements = function() return inv end } } }) end
function each_gameobject(f) walks = walks + 1 for _, g in ipairs(all) do f(g) end end
""")
L.execute(cut("mgr.player_walks = {", "CFG.latejoin.player = player_object"). replace("local function player_object", "function player_object"))
p = L.eval("function(t) clock = t local g = player_object() return g and g.m.get_Name end"); walks = lambda: L.eval("walks")
ok(all(p(100 + i) is None for i in range(5)) and walks() == 0, "while a level loads (no player) the scene is not walked")
L.execute("ethan = thing('Pl0000', 5) inv, all = { comp(ethan) }, { ethan }"); ok(p(105) == "Pl0000" and walks() == 0, "the player is there: found without a walk")
L.execute("mgr.player = nil state.local_pos = { x = 90, y = 0, z = 0 } mia = thing('Pl2000', 90) all = { ethan, mia }"); ok(p(110) == "Pl2000" and walks() == 1, "the one in the list is not where the camera is: the walk decides, as before")
L.execute("mgr.player = nil inv = {} "); ok(p(120) is None and p(126) == "Pl2000" and walks() == 2, "a mode without an inventory: the walk after 5 s")
L.execute("mgr.player = nil"); ok(p(130) == "Pl2000" and walks() == 3, "and at once from then on")
L.execute("said = 0 function say() said = said + 1 end CFG.mbank = {}"); L.execute(cut("function CFG.mbank.note_act(text)", "-- The overlay clip of the other player"))
L.execute("for i = 1, 50 do CFG.mbank.note_act('I play a') CFG.mbank.note_act('I play b') end"); ok(L.eval("said") == 2 and L.eval("CFG.mbank.act_lines_n") == 100, "100 small moves, two kinds: two lines in the log")
print("FAILED" if bad else "all good", bad); raise SystemExit(bad > 0)
