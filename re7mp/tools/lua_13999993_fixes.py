# 13.999993: my own body through a load (the clone), Jack kept away under the floor, his "parked" mark. python tools/lua_13999993_fixes.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua54 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
OBJ = '''
function object(name) -- a game object, its transform and its mesh in one
    local o = { name = name, draw = true, up = true, on = true, valid = true, kids = {} }
    function o:call(m, v)
        if m == "get_Transform" or m == "get_GameObject" or m == "createComponent" then return self end
        if m == "get_Name" then return self.name elseif m == "get_Valid" then return self.valid elseif m == "get_address" then return self.name end
        if m == "get_DrawSelf" or m == "get_Draw" then return self.draw elseif m == "set_DrawSelf" then self.draw = v return end
        if m == "get_UpdateSelf" or m == "get_Update" then return self.up elseif m == "set_UpdateSelf" then self.up = v return end
        if m == "get_Enabled" then return self.on elseif m == "set_Enabled" then self.on = v return end
        if m == "set_Parent" then
            if self.parent then for i, k in ipairs(self.parent.kids) do if k == self then table.remove(self.parent.kids, i) break end end end
            self.parent = v if v then table.insert(v.kids, self) end return
        end
        if m == "get_Child" then return self.kids[1] end
        if m == "get_Next" then for i, k in ipairs(self.parent.kids) do if k == self then return self.parent.kids[i + 1] end end end
        if m:find("getComponent", 1, true) then return self.comp end
    end
    function o:get_address() return self.name end
    function o:get_field(f) return self.f and self.f[f] end
    return o
end
Vector3f = { new = function() return {} end } Quaternion = Vector3f sdk = { typeof = function() end }
'''
# --- the clone
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(OBJ + '''T = 0 LOAD = false PL = object("Pl0000") SKIN = object("skin") PL.comp = { get_field = function(_, f) return f == "UpperBodyMesh" and SKIN or nil end } function player_object() return PL end
CFG = { body = { part_ready = function() return true end, shared_joints = function() return 156 end }, who = {} }
CFG.myself = { vr = {}, layer = function() end, n = { made = 0, shown = 0, back = 0, errors = 0 }, warm = { x = true }, bad = {}, off = {}, more = {}, WAIT_S = 12, WARM_S = 3, BAD_MAX = 2 } S = CFG.myself''')
L.execute("local S = CFG.myself\n" + cut("function S.parts(player)", "function S.piece(b, path, name)") + cut("function S.step(now)", "function S.tick(now)"))
L.execute('''MADE = 0 function S.make(path, now) MADE = MADE + 1 local g = object("re7mp_me") S.b = { path = path, at = now, all = { { go = g, xf = g, mc = g } }, go = g, xf = g, mc = g } S.n.made = S.n.made + 1 end
function S.want() if LOAD then return nil, "a load", true end if NOBODY then return nil, "nobody chosen" end return "x", "shown" end
function go(n) for _ = 1, n or 6 do T = T + 1 S.step(T) end end
function drawn() return S.on_player(PL).drawn end''')
L.execute("go()"); ok(L.eval("drawn()") == 1 and L.eval("SKIN.on") is False, "one own body, Ethan's skin off")
L.execute("LOAD = true go(2) LOAD = false go()"); ok(L.eval("drawn()") == 1 and L.eval("S.on_player(PL).hanging") == 1 and L.eval("MADE") == 2 and L.eval("SKIN.on") is False, "a load I live through: still exactly one")
L.execute("for _ = 1, 2 do LOAD = true go(2) LOAD = false go() end"); ok(L.eval("drawn()") == 1, "two more (two shared Retries): still one")
L.execute("LOAD = true go(1) NOBODY = true LOAD = false go()"); ok(L.eval("drawn()") == 0 and L.eval("SKIN.on") is True, "back to Ethan during a load: none left, his skin is back")
L.execute('NOBODY = false go() LOAD = true go(1) S.old[1].all[1].go.valid = false PL = object("Pl0000_new") SKIN = object("skin2") PL.comp = { get_field = function(_, f) return f == "UpperBodyMesh" and SKIN or nil end } LOAD = false go()')
ok(L.eval("drawn()") == 1 and L.eval("S.n.old_gone") == 1, "a new player object that took the old body along: not touched, one new body")
# --- Jack, switched off and drawn again
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(OBJ + """T, N, REST = 100, 400, true os = { clock = function() return T end } state = { role = "host", local_pos = { y = -1 }, remote = { pos = { y = -1 } } } say = function() end tracer = nil
J = object("Em3000_n2") ROOT = { name = "Em3000_n2", go = J } enemy = {}
CFG = { busy = {}, guard = {}, miawalk = { flag = function(f) if f == "c03_1_JackRestMessageEnd" then return REST end return true end }, carsync = { story_number = function() return N end }, tgt = { roots = function() return { ROOT } end } }
A = { release = function() end }""")
L.execute(cut("A.UNDER_Y, A.UNDER_S", "A.jstuck = {"))
L.execute("function run(s) for _ = 1, s * 20 do T = T + 0.05 A.under_tick(T) end end")
L.execute("run(3)"); ok(L.eval("J.draw") is True and L.eval("J.up") is True, "awake and drawn: left alone")
L.execute("J.up = false run(1)"); ok(L.eval("J.draw") is True, "switched off for a second: not touched yet")
L.execute("run(2)"); ok(L.eval("J.draw") is False, "a statue: hidden")
L.execute("J.draw = true T = T + 0.05 A.under_tick(T)"); ok(L.eval("J.draw") is False and L.eval("A.st.n.again") == 1, "drawn again by the game: hidden again in the next frame")
L.execute("N = 500 J.draw = true run(1)"); ok(L.eval("J.draw") is False, "also at step 500")
L.execute("J.up = true run(1)"); ok(L.eval("J.draw") is True and L.eval("next(A.st.hid)") is None, "the game wakes him: drawn again and let go")
L.execute("J.up = false CFG.busy.ended_at = T run(6)"); ok(L.eval("J.draw") is True, "the first seconds after a Retry: not touched")
# --- his "parked" mark
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(OBJ + "state = { role = 'host' } say = function() end enemy = { vision_here = function() return false end } CFG = { jackdo = { park_hook = true }, tgt = { target_of = function() end } }")
L.execute(cut("local function inactive_flags(e, motion, p)", "local function flags_reason").replace("local function inactive_flags", "function inactive_flags"))
L.execute("function flags(name, motion, started, up, draw) local g = object(name) g.up, g.draw = up, draw return inactive_flags({ name = name, go = g, status = { get_field = function() return started end, call = function() end } }, motion, { x = 5, y = 0, z = 5 }) end")
ok(L.eval("flags('Em3000', 100, false, true, true)") == 0, "Jack up, drawn and moving with isStarted off: not parked")
ok(L.eval("flags('Em3000', 4294967295, false, true, true)") == 2 and L.eval("flags('Em3000', 0, false, false, true)") == 2 and L.eval("flags('Em3000', 120, true, false, false)") == 2, "no clip, asleep, or asleep and hidden: parked")
ok(L.eval("flags('Em3100', 100, false, true, true)") == 2 and L.eval("flags('Em4460', 100, false, true, true)") == 0, "Marguerite and the small exploding ones: as before")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
