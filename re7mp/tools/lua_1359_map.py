# Checks of 13.59, the other player on the map screen, against a small strict stand-in of the game: py -3.12 tools/lua_1359_map.py (needs lupa). The module is cut out of the real script.
# The stand-in places my own marker with the numbers read from the game's code (updatePlayerPosition, setPlayerIcon), refuses a method the type does not have and an integer for a Single.
import os, math, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
GAME = r'''
NOW, SENT, HOOK, SAID = 100, {}, {}, {} os.clock = function() return NOW end
function say(t) SAID[#SAID + 1] = t end function net_on() end function net_send(k, t) assert(k == 73 and #t <= 180) SENT[#SENT + 1] = t end
HERE, DEAD, CH, FLAG_NOPOSE = true, false, 3, 32 function peer_present() return HERE end function has(f, b) return (f // b) % 2 == 1 end
state = { remote_name = "B", remote_flags = 0, tag_extra = function() return "", 0xFF00FFFF end }
CFG = { DEFAULT_NAME = "x", team = { list = {} }, mp = { on = true, peers = {}, STALE_S = 2 }, door = { chapter = function() return CH end }, dw = { remote_dead = function() return DEAD end } }
local function vec(n) return { new = function(...) local a = { ... } assert(#a == n) for _, v in ipairs(a) do assert(math.type(v) == "float", "an integer for a Single") end return { x = a[1], y = a[2], z = a[3], w = a[4] } end } end
Vector3f, Vector4f = vec(3), vec(4)
function quat(yaw, pitch) local a, b = yaw / 2, pitch / 2 return { x = math.cos(a) * math.sin(b), y = math.sin(a) * math.cos(b), z = -math.sin(a) * math.sin(b), w = math.cos(a) * math.cos(b) } end
-- objects: only the methods and fields they have
ADDR = 0
function obj(tn, fields, methods) ADDR = ADDR + 1 local o = { addr = ADDR, f = fields or {}, m = methods or {} }
    function o:call(n, ...) local fn = self.m[n] if not fn then error(tn .. " has no " .. n) end return fn(self, ...) end
    function o:get_field(n) if self.f[n] == nil then error(tn .. " has no field " .. n) end return self.f[n] or nil end
    function o:get_type_definition() return { get_full_name = function() return tn end } end return o end
PANEL = {} for _, n in ipairs({ "Position", "Rotation", "Scale", "ColorScale", "ColorOffset", "Visible" }) do PANEL["get_" .. n] = function(s) return s[n] end PANEL["set_" .. n] = function(s, v) assert(v ~= nil) s[n] = v SETS = (SETS or 0) + 1 end end
function PANEL.get_Name(s) return s.name end function PANEL.get_Parent(s) return s.parent end
function PANEL.get_Child(s) return s.kids[1] end function PANEL.get_Next(s) for i, k in ipairs(s.parent.kids) do if k == s then return s.parent.kids[i + 1] end end end
function PANEL.addChild(s, c) for _, k in ipairs(s.kids) do if k == c or k.name == c.name then return false end end s.kids[#s.kids + 1] = c c.parent = s return true end
function PANEL.duplicate(s, name) if NO_COPY then return nil end local c = panel(name) c.Position, c.Rotation, c.Scale, c.ColorScale, c.Visible = s.Position, s.Rotation, s.Scale, s.ColorScale, s.Visible return c end
function panel(name) local p = obj("via.gui.Panel", {}, PANEL) p.name, p.kids, p.Visible = name, {}, true p.Position, p.Rotation, p.Scale, p.ColorScale = Vector3f.new(0.0, 0.0, 0.0), Vector3f.new(0.0, 0.0, 0.0), Vector3f.new(1.0, 1.0, 1.0), Vector4f.new(1.0, 1.0, 1.0, 1.0) return p end
-- rooms 100.. = the ground floor, 200.. = the cellar (level -1), 300.. = the mine (Chapter4_3); 900 has no map
CATS = { [1] = { 1, 0 }, [2] = { 1, -1 }, [3] = { 9, 0 } }
cam = { x = 10.0, y = 1.6, z = -4.0, yaw = 0.7, pitch = -0.4 }
local xf = obj("via.Transform", {}, { get_Position = function() return cam end, get_Rotation = function() return quat(cam.yaw, cam.pitch) end })
mgr = obj("app.MapManager", { _CurrentFloorId = 101, IsApplyPlayerPosLock = false }, { getPlayerCamera = function() return obj("via.GameObject", {}, { get_Transform = function() return xf end }) end,
    getMapCategory = function(_, r) assert(r > 0, "room 0 is my own room") local c = CATS[r // 100] return c and c[1] or 0 end, getMapLevel = function(_, r) return CATS[r // 100][2] end })
tracer = { crumb = function() end } sdk = { find_type_definition = function(t) assert(t == "app.MapSheet") return { get_method = function(_, n) return n end } end, hook = function(m, a, b) HOOK[m] = { a, b } end, PreHookResult = { CALL_ORIGINAL = 1 },
    to_managed_object = function(o) return o end, to_int64 = function(o) return o.addr end, get_managed_singleton = function(t) assert(t == "app.MapManager") return mgr end }
function sheet(cat, order, px, py, mx, my, tn) local cont = panel("move") local me = panel("c_player") cont:call("addChild", me)
    local s = obj(tn or "app.MapSheet", { _Player = me, _MapData = obj("app.MapSheetData", { Category = cat, Order = order, PlayerIconOffset = { x = px, y = py } }) }, { get_MapOffset = function() return { x = mx, y = my } end })
    s.me, s.cont, s.cat, s.order, s.o = me, cont, cat, order, { px, py, mx, my } return s end
K = -20 -- (a test sets another number: a game that counts differently)
function game_place(s, x, z, yaw) local a, b = K * x + s.o[1], K * z + s.o[2] if s.cat == "Chapter4_3" then a, b, yaw = -b, a, yaw - math.pi / 2 end return a + s.o[3], b + s.o[4], yaw * -180 / math.pi end
main, cellar, mine = sheet("Chapter3_Main", 0, 5.0, 7.0, 100.0, -50.0), sheet("Chapter3_Main", -1, 1.0, 2.0, 300.0, 40.0), sheet("Chapter4_3", 0, 11.0, -3.0, 20.0, 30.0)
function open(...) for _, s in ipairs({ ... }) do -- as the game: onOpen, setPlayerIcon inside it
    HOOK.setPlayerIcon[1]({ 0, s }) local r = CATS[mgr.f._CurrentFloorId // 100] local names = { [1] = "Chapter3_Main", [9] = "Chapter4_3" }
    s.me.Visible = names[r[1]] == s.cat and r[2] == s.order
    if s.me.Visible then local x, y, d = game_place(s, cam.x, cam.z, cam.yaw) if mgr.f.IsApplyPlayerPosLock then x = 0.0 end s.me.Position, s.me.Rotation = { x = x, y = y, z = 0.0 }, { x = 0.0, y = 0.0, z = d } end
    assert(HOOK.setPlayerIcon[2]("ret") == "ret") end OPEN = { ... } end
function frames(n) for _ = 1, n do NOW = NOW + 0.02 CFG.mapmark.update(NOW) for _, s in ipairs(OPEN or {}) do HOOK.onOpenUpdate[1]({ 0, s }) end end end
function close() OPEN = nil frames(200) end
function other(x, z, yaw, room) state.remote = { pos = { x = x, y = 1.6, z = z }, quat = quat(yaw, 0.3) } state.render_pos = state.remote.pos if room then CFG.mapmark.receive("m|" .. room .. "|" .. CH .. "|0|") end end
function marks(s) local t = {} for _, k in ipairs(s.cont.kids) do if k.name:find("^re7mp") and k.Visible then t[#t + 1] = k end end return #t, t[1] end
function copies(s) return #s.cont.kids - 1 end
'''
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(GAME)
    L.execute(cut("-- Rotates vector v = {x, y, z}", "\nlocal function forward_of").replace("local function rotate", "function rotate"))
    L.execute(cut("CFG.mapmark = { on = true", "\n----------------------------------------------------------------------------------------------\n-- (12.4) HEALTH BARS")); L.execute("frames(30)")
    return L
def right(L, s, x, z, yaw):
    n, m = L.eval(f"marks({s})") if L.eval(f"(marks({s}))") else (0, None)
    if n != 1: return False
    gx, gy, d = L.eval(f"game_place({s}, {x}, {z}, {yaw})")
    return abs(m.Position.x - gx) < 0.3 and abs(m.Position.y - gy) < 0.3 and abs((m.Rotation.z - d + 180) % 360 - 180) < 1.1
none = lambda L, s: L.eval(f"(marks({s}))") == 0
N = lambda L, k: L.eval("CFG.mapmark.n." + k)

L = game(); ok(L.eval("SENT[1]") == "m|101|3|0|" and N(L, "hooks") == 2, "my room is told"); L.execute("frames(200)"); ok(L.eval("#SENT") == 1, "and not again while it stays the same"); L.execute("frames(400)"); ok(L.eval("#SENT") == 2, "only a beat every 10 s")
L.execute("other(3.0, 8.0, -2.5, 105) open(main, cellar) frames(3)")
ok(right(L, "main", 3.0, 8.0, -2.5) and none(L, "cellar"), "same floor: one marker at the game's own place and turn, none on the other floor")
ok(L.eval("CFG.mapmark.checked.off_m") < 0.01 and L.eval("CFG.mapmark.checked.off_deg") < 0.1, "the self check agrees with the game")
m = L.eval("select(2, marks(main))"); ok(m.ColorScale.x > 0.9 and m.ColorScale.y > 0.9 and m.ColorScale.z < 0.4, "in the colour of their name tag (yellow here)")
L.execute("other(-6.0, 2.0, 1.0) frames(2)"); ok(right(L, "main", -6.0, 2.0, 1.0), "it moves while the map is open"); L.execute("SETS = 0 frames(50)"); ok(L.eval("SETS") == 0, "nothing is written while they stand still")
L.execute("other(-6.0, 2.0, 1.0, 204) frames(2)"); ok(none(L, "main") and right(L, "cellar", -6.0, 2.0, 1.0), "down to the cellar (a level below 0): the marker changes floor")
for why, do, undo in (("dead", "DEAD = true", "DEAD = false"), ("no signal", "HERE = false", "HERE = true"), ("no camera", "state.remote_flags = 32", "state.remote_flags = 0"), ("another chapter", "CFG.mapmark.receive('m|204|4|0|')", "CFG.mapmark.receive('m|204|3|0|')"),
        ("a room without a map", "CFG.mapmark.receive('m|900|3|0|')", "CFG.mapmark.receive('m|204|3|0|')"), ("room not known", "CFG.mapmark.receive('m|0|3|0|')", "CFG.mapmark.receive('m|204|3|0|')"),
        ("held by the level", "CFG.mapmark.receive('m|204|3|1|')", "CFG.mapmark.receive('m|204|3|0|')"), ("the box is off", "CFG.mapmark.on = false", "CFG.mapmark.on = true")):
    L.execute(do + " frames(2)"); gone = none(L, "main") and none(L, "cellar"); L.execute(undo + " frames(2)"); ok(gone and not none(L, "cellar"), why + ": no marker, and back after it")
L.execute("close() open(main, cellar) frames(2)"); ok(L.eval("copies(main)") == 1 and N(L, "made") == 2 and right(L, "cellar", -6.0, 2.0, 1.0), "opened again: the same copy is used")
L.execute("close() CFG.mapmark.on = false open(main, cellar) frames(2)"); ok(none(L, "cellar"), "switched off while closed: the old copy is hidden at the next opening"); ok(N(L, "errors") == 0, "no errors so far")
L.execute("CFG.mapmark.on = true close() state.remote = nil open(main, cellar) frames(2)"); ok(none(L, "cellar"), "the other player has left: the old copy is hidden")
L = game(); L.execute("mgr.f._CurrentFloorId = 301 other(3.0, 8.0, -2.5, 302) open(mine) frames(2)"); ok(right(L, "mine", 3.0, 8.0, -2.5) and L.eval("CFG.mapmark.ok"), "the mine's map, turned a quarter")
L = game(); L.execute("K = -25 other(3.0, 8.0, -2.5, 105) open(main, cellar) frames(3)"); ok(none(L, "main") and none(L, "cellar") and N(L, "checks_bad") == 1, "the game counts differently: the check fails, nobody is drawn")
L = game(); L.execute("mgr.f.IsApplyPlayerPosLock = true other(3.0, 8.0, -2.5, 105) open(main) frames(3)"); ok(none(L, "main"), "my marker held by the level, never checked before: nobody")
L = game(); L.execute("other(3.0, 8.0, -2.5, 105) open(main) frames(2) close() mgr.f.IsApplyPlayerPosLock = true open(main) frames(3)"); ok(right(L, "main", 3.0, 8.0, -2.5), "the same after a check that was right: drawn")
L = game(); L.execute("NO_COPY = true other(3.0, 8.0, -2.5, 105) open(main) frames(3)"); ok(none(L, "main") and N(L, "errors") == 1, "the game makes no copy: one error, nothing more")
L = game(); L.execute("dlc = sheet('Chapter3_Main', 0, 1.0, 1.0, 1.0, 1.0, 'app.CH9MapSheet') other(3.0, 8.0, -2.5, 105) open(dlc) frames(3)"); ok(L.eval("copies(dlc)") == 0 and N(L, "errors") == 0, "End of Zoe's own kind of map: left alone")
L = game(); L.execute("PANEL.set_ColorOffset = nil other(3.0, 8.0, -2.5, 105) open(main) frames(3)"); ok(right(L, "main", 3.0, 8.0, -2.5) and N(L, "errors") == 1, "the colour cannot be set: said once, the marker stays")
L = game(); L.execute("""CFG.team.me = "A" CFG.mp.peers[3] = { name = "C", at = NOW, target = { x = 1.0, y = 1.6, z = 1.0 }, quat = quat(0.0, 0.0), flags = 0 } CFG.team.me = "A" other(3.0, 8.0, -2.5)
    CFG.mapmark.receive("m|105|3|0|B") CFG.mapmark.receive("m|203|3|0|C") frames(1) CFG.mp.peers[3].at = NOW open(main, cellar) frames(3)""")
ok(right(L, "main", 3.0, 8.0, -2.5) and right(L, "cellar", 1.0, 1.0, 0.0), "three players: each on their own floor"); L.execute("frames(30)"); ok(L.eval("SENT[#SENT]") == "m|101|3|0|A", "with 3 or 4 players my name goes along")
L.execute("CFG.mp.peers[3].name = 'B' CFG.mapmark.receive('m|203|3|0|B') frames(1)"); ok(L.eval("CFG.mapmark.theirs[2].room") == 105, "two of one name: that word is not used")
L = game(); L.execute("other(3.0, 8.0, -2.5, 105) CALLS = 0 local g = sdk.get_managed_singleton sdk.get_managed_singleton = function(t) CALLS = CALLS + 1 return g(t) end frames(500)"); ok(L.eval("CALLS") <= 21, "map closed: the game is asked twice a second, no more")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
