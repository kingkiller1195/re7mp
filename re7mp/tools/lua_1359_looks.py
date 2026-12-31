# (13.59) How the other player's body looks: the watch shows THEIR health, the sewn left hand, nobody at the title screen. The real functions of the script, cut out, against a small strict
# stand-in of the game (a method the type does not have throws, a whole number for a Single is refused): py -3.12 tools/lua_1359_looks.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''NOW, SENT, LOG, DEAD, PEER = 100.0, {}, {}, 0, true
os = { clock = function() return NOW end } function say(t) LOG[#LOG + 1] = t end function as_text(v) return v end
function said(p) for _, l in ipairs(LOG) do if l:find(p, 1, true) then return true end end return false end
function net_send(k, p) SENT[#SENT + 1] = p end function net_on() end function peer_present() return PEER end
function sent(p) local n = 0 for _, s in ipairs(SENT) do if s:find(p) then n = n + 1 end end return n end
function obj(m, f) -- strict: only the methods given
    local o = f or {}
    o.call = function(s, n, ...) local h = m[n] or m[n:match("^[%w_]+")] if h == nil then error("no method " .. n) end if type(h) == "function" then return h(s, ...) end if h == NIL then return nil end return h end
    o.get_field = function(s, n) return s[n] end o.get_address = function(s) return s end o.add_ref = function() end
    return o end
NIL = {} function single(v) assert(math.type(v) == "float", "a whole number for a Single") return v end
function res(path) return obj({ get_ResourcePath = path }) end
sdk = { typeof = function(n) return n end, create_resource = function(t, p) return { add_ref = function() end, create_holder = function() local h = res(p) return h end } end,
    find_type_definition = function() return { get_method = function() return { call = function(_, _, go) go.gone = true DEAD = DEAD + 1 end } end } end }
tracer = { crumb = function() end } state = {}
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
CFG = { guard = { why = function() end }, mold = { items = function(a) return a end }, who = { playing = function() return "ethan" end } }
''')

# 1. the watch -------------------------------------------------------------------------------------------------------------------------------------------------------
L.execute(cut("CFG.watch = {", '\n----------------------------------------------------------------------------------------------\n-- (13.4, the owner: "the spiders'))
L.execute('''W = CFG.watch W.SETTLE_S = 0.5
function panel(name) return { PS = "DEFAULT", Play = true, Frame = 0.0 } end
function gui(rt) -- a via.gui.GUI with its panels; the engine plays a panel by itself while Play is on
    local P = {}
    local g g = obj({ get_Asset = {}, get_Segment = 1, get_RenderOutputID = 0, get_Ready = true, set_RenderTarget = function(_, h) g.rt = h end, get_RenderTarget = function() return g.rt end,
        set_Segment = NIL, set_RenderOutputID = NIL, set_Asset = NIL,
        getObject = function(_, path) if not P[path] then local p p = obj({ get_PlayState = function() return p.st end, set_PlayState = function(_, s) p.st, p.frame, p.play = s, 0.0, true end,
            get_Play = function() return p.play end, set_Play = function(_, v) p.play = v end, get_PlayFrame = function() return p.frame end, set_PlayFrame = function(_, f) p.frame = single(f) end }, { st = "DEFAULT", play = true, frame = 0.0 }) P[path] = p end return P[path] end })
    g.rt, g.P = rt, P
    function g.run() for _, p in pairs(P) do if p.play and p.st == "STAGE" then p.frame = math.min(1000.0, p.frame + 100.0) end end end
    return g end
MINE = gui(res("UI/ui2000/tex/ui2050_RenderTargetTex.rtex"))
function cache(path) return { get_field = function() return path end, call = function() return MINE:call("getObject", path) end } end
codex = obj({ get_GameObject = obj({ get_Name = "codex", getComponent = MINE }) }, { _HpFrameNo = 1000.0, _HpPanel = cache("c_all/c_hp/c_stage"), _HpIconPanel = cache("c_all/c_hp_icon"), _HpRootPanel = cache("c_all/c_hp") })
MINE:call("getObject", "c_all/c_hp/c_stage"):call("set_PlayState", "STAGE") MINE:call("getObject", "c_all/c_hp_icon"):call("set_PlayState", "STAGE") MINE:call("getObject", "c_all/c_hp"):call("set_PlayState", "FOCUS")
W.gui = codex
function player_object() return obj({ getComponent = function(_, t) if t == "app.PlayerStatus" then return obj({ get_hasGenomeCodex = true }) end end }) end
READY, KEEPS, TEX, SCREEN = false, false, res("UI/ui2000/tex/ui2050_RenderTargetTex.rtex"), nil
KID = { name = "pl0023", go = {}, mc = obj({ get_MeshReady = true, get_MaterialNum = 2, get_MaterialReady = function() return READY end, getMaterialTextureNum = function(_, m) return m == 1 and 1 or 0 end, getMaterialTextureName = "_Texture2D",
    getMaterialTexture = function() return TEX end, setMaterialTexture = function(_, m, i, h) assert(READY, "Invoke threw an exception") if not KEEPS then TEX = h end end, setMaterialsEnable = function(_, m, on) SCREEN = on end }) }
CFG.body = { go = {}, xf = {}, kids = { { name = "pl0020" }, KID }, create = function() DISP = gui(nil) return obj({ createComponent = DISP }) end }
function go(s) for _ = 1, s * 4 do NOW = NOW + 0.25 W.update(NOW) W.tick(NOW) if DISP then DISP.run() end end end''')
L.execute('go(1)')
ok(L.eval('sent("^w|1|STAGE|STAGE$")') == 1 and L.eval('sent("^wh|1000$")') == 1, "my watch is told as before, and my health with it")
L.execute('codex._HpFrameNo = 412.4 go(1)'); ok(L.eval('sent("^wh|412$")') == 1, "hurt: told at once")
L.execute('codex._HpFrameNo = 413.0 go(2)'); ok(L.eval('sent("^wh|413$")') == 0, "a tiny change waits for the next regular message")
L.execute('W.receive("w|1|STAGE|STAGE") W.receive("wh|250") CFG.body.kids[2] = KID go(2)') # (it was taken off while they had said nothing)
ok(L.eval("SCREEN") is False and L.eval("W.n.errors") == 0, "the material is not ready: the screen is off, nothing is tried on it, no error")
L.execute('READY = true go(3)')
ok(L.eval("SCREEN") is True and "ui6010" in L.eval('TEX:call("get_ResourcePath")') and L.eval('said("it shows UI/ui2000/tex/ui6010")') is True, "ready: the screen has the second picture, and the log says which")
ok(L.eval('DISP.P["c_all/c_hp/c_stage"].frame') == 250.0 and L.eval('DISP.P["c_all/c_hp_icon"].frame') == 250.0, "it stands on THEIR health (250 of 1000), it does not run on to full")
ok(L.eval('MINE.P["c_all/c_hp/c_stage"].play') is True, "my own watch is not touched")
L.execute('W.receive("wh|900") go(1)'); ok(L.eval('DISP.P["c_all/c_hp/c_stage"].frame') == 900.0, "they heal: it follows")
L.execute('TEX = res("UI/ui2000/tex/ui2050_RenderTargetTex.rtex") W.receive("w|1|STAGE|STAGE") go(8)')
ok("ui6010" in L.eval('TEX:call("get_ResourcePath")') and L.eval("W.n.reverted") == 1, "the shared picture came back: put right again")
L.execute('KEEPS = true TEX = res("ui2050_RenderTargetTex.rtex") for _ = 1, 20 do W.receive("w|1|STAGE|STAGE") go(5) end')
ok(L.eval("SCREEN") is False and L.eval('said("kept the picture of my own watch")') is True, "a screen that never takes the second picture is left off: never my health on their arm")
L.execute('W.receive("wh|bad") W.receive("wh|99999")'); ok(L.eval("W.their_hp") == 1000, "nonsense is ignored, too much is full")

# 2. the sewn hand ---------------------------------------------------------------------------------------------------------------------------------------------------
L.execute(cut("CFG.mprobe = CFG.mprobe or {}" if "CFG.mprobe = CFG.mprobe or {}" in src else "function CFG.mprobe.try(", "-- The joint objects of a transform").replace("function CFG.mprobe.try(", "CFG.mprobe = CFG.mprobe or {} function CFG.mprobe.try(", 1))
L.execute(cut("CFG.armcut = {", '\n----------------------------------------------------------------------------------------------\n-- (13.54, 23 Dec, the owner: "Flashbacks'))
L.execute('''AC, CFG.watch, SENT, LOG, HAND = CFG.armcut, nil, {}, {}, "Character/Player/pl0000/pl0000/pl0020.mesh"
function player_object() return obj({ getComponent = function(_, t) if t == "app.PlayerMeshController" then return { get_field = function(_, f) if f == "LArmMesh" then return obj({ getMesh = res(HAND) }) end end } end
    if t == "app.PlayerStatus" then return obj({ get_isLArmCut = false }) end end }) end
MADE, LOADS = 0, true CFG.load = { part = function(p, n) if not LOADS then return nil, "no file" end return { name = n, mesh = p, material = {} } end }
CFG.body = { go = {}, xf = {}, kids = { { name = "pl0020", mc = {}, joined = true } }, hidden = {}, set_shown = function(mc, on) mc.on = on return true end, MAIN = "body",
    make_part = function(p) MADE = MADE + 1 local r = { name = p.name, mc = {}, waiting = NOW } CFG.body.kids[#CFG.body.kids + 1] = r return r end }''')
L.execute(cut("function CFG.body.apply_hidden()", "\n-- The names that are hidden"))
L.execute('function go(s) for _ = 1, s * 4 do NOW = NOW + 0.25 AC.update(NOW) AC.tick(NOW) CFG.body.apply_hidden() end end function plain() return CFG.body.kids[1].mc.on ~= false end go(2)')
ok(L.eval('sent("^h|pl0020$")') == 1 and L.eval("MADE") == 0, "chapter 1: my plain hand is told, theirs is plain")
L.execute('HAND = "Character/Player/pl0000/pl0000/pl0021.mesh" go(1)'); ok(L.eval('sent("^h|pl0021$")') == 1, "the main house: my sewn hand is told")
L.execute('AC.receive("h|pl0021") go(2)'); ok(L.eval("MADE") == 1 and L.eval("plain()") is True, "theirs is sewn: the part is made, the plain hand stays until it has loaded")
L.execute('CFG.body.kids[2].waiting, CFG.body.kids[2].joined = nil, true go(1)')
ok(L.eval("plain()") is False and L.eval("CFG.body.kids[2].mc.on ~= false") is True, "loaded: the sewn hand is on, the plain one off")
L.execute('AC.receive("h|pl0020") go(1)'); ok(L.eval("plain()") is True and L.eval("CFG.body.kids[2].mc.on") is False, "a new game (chapter 1): the plain hand again")
L.execute('table.remove(CFG.body.kids, 2) LOADS = false AC.receive("h|pl0021") go(60)'); ok(L.eval("plain()") is True, "it never loads: the plain hand stays, no hole")
L.execute('AC.receive("c|1|3") go(1) AC.receive("h|x") AC.receive("w|0")'); ok(L.eval("AC.theirs") is True and L.eval("AC.their_hand") == "pl0021", "the cut hand's messages are read as before")

# 3. the title screen ------------------------------------------------------------------------------------------------------------------------------------------------
L.execute('''TITLE, NOTES = false, {} CFG.hostdiff = { at_menu = function() return TITLE end } CFG.body.note = function(t) NOTES[#NOTES + 1] = t end
CFG.HIDE_NEAR_DISTANCE, CFG.POSE_SCENE = 0.3, 1 CFG.guard.cutscene = function() return false end function has() return false end function remote_flags_now() return 0 end
CFG.dw = { eye = function() return { x = 0, y = 0, z = 0 } end } state = { hidden_until = 0, render_pos = { x = 5, y = 0, z = 0 }, occ = {}, render_fwd = { 0, 0, 1 }, remote = nil }''')
L.execute(cut("function CFG.body.on_title(now)", "\n-- 9.28: the body's size.") + cut("local function remote_hidden(now)", "\n----------").replace("local function", "function", 1)
          + cut("state.overlay_hidden = function(now)", "\nlocal function draw_remote"))
L.execute('NOW = NOW + 1'); ok(L.eval("state.overlay_hidden(NOW)") is None, "in the game: drawn")
L.execute('TITLE = true NOW = NOW + 1'); ok("title screen" in L.eval("state.overlay_hidden(NOW)"), "at the title screen: no green man")
L.execute('CFG.busy = { busy = true } TITLE = false NOW = NOW + 1'); ok("loading" in L.eval("state.overlay_hidden(NOW)"), "nor over the loading screen after it")
ok(L.eval("remote_hidden(NOW)") is None, "a load does not count as hidden for the real body and the enemies' target")
L.execute('CFG.busy = nil NOW = NOW + 1'); ok(L.eval("state.overlay_hidden(NOW)") is None and L.eval("#NOTES") == 2, "the game has begun: drawn again; two lines in the log")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
