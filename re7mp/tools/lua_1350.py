# (13.50) The real functions of the script under lupa, the game's part made up: py -3.12 tools/lua_1350.py
# Mia's saw let go and silenced, the forgotten gun pose, running by the game's own answer, the two tables, the cutters during a cut, the watch, Jack's walk past.
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute('''NOW = 100 os = { clock = function() return NOW end } LOG = {} CALLS = {}
function say(t) LOG[#LOG + 1] = t end function note(t) LOG[#LOG + 1] = t end function said(p) for _, l in ipairs(LOG) do if l:find(p, 1, true) then return true end end return false end
sdk = { typeof = function(n) return n end, find_type_definition = function() return { get_method = function() return { call = function(_, _, go) go.gone = true end } end } end }
state = { role = "client", pose = {}, speed = 0, local_pos = { x = 0, z = 0 } } enemy = { remote = {}, in_ch4 = function() return false end } tracer = { crumb = function() end } FLAGS = {} SENT = {}
function net_send(k, p) SENT[#SENT + 1] = p end function peer_present() return true end function as_text(v) return v end
CFG = { marg = { jobs = {} }, miawalk = { flag = function(n) return FLAGS[n] end }, POSE_RUN = 1, clip = { get = function() end }, mold = { items = function(a) return a end } }
function run_jobs() for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end
function has(f, b) return f == b end
function obj(m, f) local o = f or {} o.call = function(s, n, ...) CALLS[#CALLS + 1] = n local h = m[n] or m[n:match("^[%w_]+")] if type(h) == "function" then return h(s, ...) end return h end
  o.get_field = function(s, n) return s[n] end o.set_field = function(s, n, v) s[n] = v end o.get_address = function(s) return tostring(s) end return o end''')

# 1. the gun pose
L.execute('CFG.gmot = { n = {}, SLOTS = {}, GUN = {}, num = function(o, m) local ok, v = pcall(function() return o:call(m) end) return ok and v or nil end, note = note, QUIET_S = 1.0, drives = function() return true end } CFG.mbank = { ACT_TTL = 2, act_on = true } CFG.jack = { MIN_BANK = 3 }')
L.execute(cut("function CFG.gmot.act_stop", "\n-- One slot:") + cut("function CFG.gmot.act_slot", "\nfunction CFG.gmot.act_drive"))
L.execute('''rate = 1 layer = obj({ get_BlendRate = function() return rate end, set_BlendRate = function(_, v) rate = v end })
rec = { m = obj({ getLayerCount = 5, getLayer = function() return layer end }), gun_key = "3/0/2020" }
S3 = { idx = 3, key = "gun_key", at = "gun_at", n = "gun", text = "gun_text", what = "gun pose", synth = "none" } CFG.gmot.none = function() return nil end CFG.gmot.SLOTS = { S3 }''')
L.execute('G, J = CFG.gmot, { MIN_BANK = 3 } function forget(rec) ' + cut("    for _, S in ipairs(G.SLOTS) do if rec[S.key] then pcall(G.act_stop", "\n    if G.cur and G.cur.bank and G.cur.bank >= J.MIN_BANK") + ' end forget(rec)')
ok(L.eval("rate") == 0 and L.eval("rec.gun_key") is None, "new banks on the body: the gun pose is switched off before it is forgotten")
L.execute('rate = 1 CFG.gmot.act_slot(rec, NOW, S3)')
ok(L.eval("rate") == 0 and L.eval("CFG.gmot.n.left_on") == 1, "a layer left on with no note of it: switched off")

# 2. running
L.execute('RUNS = true function player_object() return obj({ getComponent = obj({ get_IsMoveRun = function() return RUNS end }) }) end REMOTE = 0 function remote_flags_now() return REMOTE end')
L.execute(cut("CFG.run = {", "\nCFG.clip = {").replace("CFG.clip.get(", "CFG.clip.get("))
L.execute('function walk(v, s) for i = 1, s * 25 do NOW = NOW + 0.04 state.local_pos.x = state.local_pos.x + v * 0.04 r = CFG.run.mine(NOW, false) end return r end')
ok(L.eval("walk(3.0, 2)") is True, "a run of 3.0 m/s (under the old line of 3.28) is told as running")
ok(L.execute("RUNS = false") is None and L.eval("walk(3.4, 2)") is False, "a fast walk is not")
ok(L.execute("RUNS = true") is None and L.eval("walk(0, 2)") is False, "the run button held while standing still is not")
L.execute("REMOTE = 1") ; a = L.eval("CFG.run.remote(NOW, 2.7)"); L.execute("REMOTE = 0"); b = L.eval("CFG.run.remote(NOW, 3.6)")
ok(a is True and b is False, "the body goes by what they told, not by the speed")

# 3. Mia's saw
L.execute('W = { on = true, want = {}, note = note } attached = true')
L.execute(cut("W.SAW_EVERY, W.SAW_HOST_S", "\n-- (13.38, 22 Dec report, the owner, the joiner") + cut("function W.saw_tick", "\nfunction W.on_message"))
L.execute('''function W.saw_sample() end mgr = obj({ dropWeapon = function() attached = false end }) function W.manager_of() return mgr end
saw = obj({ dropChainSaw = function(s) if s.IsEngineOn then s.IsEngineOn = false STOPSOUND = true end end }, { IsEngineOn = true })
sawgo = obj({ getComponent = function() return saw end, get_Transform = function() return obj({ get_Parent = function() return attached and {} or nil end }) end, set_UpdateSelf = function(_, v) FROZEN = not v end })
function W.roots() return { { name = "Em2000", go = {} } } end function W.list() return { { name = "ChainSaw", go = sawgo, drawn = true, attached = attached } } end
function go(s) for _ = 1, s * 2 do NOW = NOW + 0.5 W.saw_tick(NOW) run_jobs() end end
FLAGS["c01_Main_LastBattle"], FLAGS["Tips_ChainsawMia"] = true, true enemy.remote["Em2000"] = { alive = true } go(3)''')
ok(L.eval("saw.IsEngineOn") is True and L.eval("attached") is True, "she fights: the saw runs and stays in her hand")
L.execute('enemy.remote["Em2000"].alive = false FLAGS["Tips_ChainsawMia"] = false go(2)')
ok(L.eval("attached") is True, "she just died: her death is still playing, the saw is still hers")
L.execute('W.want["Em2000"] = { key = "ChainSaw~", at = NOW } go(1)')
ok(L.eval("STOPSOUND") is True and L.eval("attached") is False and L.eval("FROZEN") is None, "the host's Mia let go: this one does too, and the stop sound plays")
L.execute('go(5)')
ok(L.eval("FROZEN") is True, "it lies on the floor: it no longer updates")

# 4. the two tables
L.execute('P = { n = {}, event = note } STATE = "TriggerTest" fsm = obj({ hasState = true, setCurrentState = function(_, s) STATE = s end }) function scene_object() return obj({ findGameObject = function() return obj({ getComponent = fsm }) end }) end CFG.gsync = { state = function() return STATE end }')
L.execute(cut("function P.table_change()", "\nlocal function cc"))
ok(L.eval("P.table_change()") is True and L.eval("STATE") == "AdvancedEnd", "the dinner table is swapped for the one that breaks")

# 5. Jack walks past
# (13.51: the machine answers like the game's: an unnamed step's real name has spaces in it, and only that name is known)
L.execute('''STEPS = { ["new state B894F94C"] = true, ["new state F17B18DE"] = true, State00 = true }
fsm = { call = function(self, m, n) if m == "hasState(System.String)" then return STEPS[n] == true end if STEPS[n] then self.at = n end end }''')
L.execute('GS = { n = {} } ' + cut("function GS.full(", "\nfunction GS.child(") + cut("GS.VIA_STEP = ", "\n-- (13.50, 23 Dec, the owner: \"andres body"))
ok(L.eval('GS.via_step("50_JackEncounter", "newstateF17B18DE", "State00", fsm)') == "State00", "Jack's walk past: the step that puts him at its start comes first (13.51)")
ok(L.eval('GS.via_step("50_Other", "newstateF17B18DE", "State00", fsm)') is None, "other scripts are left alone")
L.execute('GS.put(fsm, "newstateB894F94C")')
ok(L.eval('fsm.at') == "new state B894F94C", "an unnamed step is set by the game's own name")

# 6. the cutters
L.execute('W = { CUTTER_MESH = "cm", CUTTER_MDF = "cd", got = { key = "axe" } } CFG.jack = { alive = function() return true end, remote = { path = "Animation/SetModel/sm0316/x.motlist" } }')
L.execute(cut("function W.their_weapon()", "\nfunction W.tick(now)"))
ok(L.eval("W.their_weapon().key") == "cm|cd", "while they cut a chain: the cutters")
L.execute('CFG.jack.remote = nil')
ok(L.eval("W.their_weapon().key") == "axe", "after it: what they really hold")
L.execute('W.got = { key = "cm|cd" }')
ok(L.eval("(W.their_weapon())") is None, "cutters told too late: not shown")

# 7. the watch
L.execute(cut("CFG.watch = {", "\n----------------------------------------------------------------------------------------------\n-- (13.4, the owner: \"the spiders"))
L.execute('W = CFG.watch KIDS = {} CFG.body = { go = {}, xf = {}, kids = {} } hand = { name = "pl0020" } CFG.body.kids[1] = hand CFG.load = { part = function() return { material = {} } end } CFG.body.make_part = function() CFG.body.kids[2] = { name = "pl0023", go = {}, mc = obj({ getMaterialTextureNum = 0 }) } return true end')
L.execute('W.receive("w|1|DANGER|CAUTION") W.tick(NOW)')
ok(L.eval("#CFG.body.kids") == 2 and L.eval("W.theirs.line") == "DANGER", "they have the watch: it is put on, their state is known")
L.execute('NOW = NOW + 1 W.tick(NOW)')
ok(L.eval('W.disp.gui') is None and L.eval('said("does not show my health")') is True, "no display of its own: the screen is left off, no error")
L.execute('W.receive("w|0") NOW = NOW + 1 W.tick(NOW)')
ok(L.eval("#CFG.body.kids") == 1 and L.eval("W.n.errors") == 0, "they do not have it: it is taken off")
L.execute('W.receive("w|1|bad text;x|y")')
ok(L.eval("W.theirs.on") is False, "a message that is not one of ours is ignored")
# (13.57) the owner's 13.54 file: the first try at the display threw, a later one worked, and the screen stayed off
L.execute('''SCREEN, TRIES = true, 0 KID = { name = "pl0023", go = {}, mc = obj({ getMaterialTextureNum = function(_, m) return m == 1 and 1 or 0 end, getMaterialTextureName = function() return "_Texture2D" end,
    setMaterialsEnable = function(_, m, on) assert(m == 1) SCREEN = on end, setMaterialTexture = true }) } CFG.body.kids[2] = KID W.disp, W.held = nil, { [W.PICTURE] = {}, [W.GUI] = {} }
    CFG.body.create = function() TRIES = TRIES + 1 if TRIES == 1 then error("Invoke threw an exception") end return obj({ createComponent = obj({ get_RenderTarget = true }) }) end W.receive("w|1|FINE|FINE") NOW = NOW + 1 W.tick(NOW)''')
ok(L.eval("SCREEN") is False and L.eval("W.disp.gui") is None, "the display fails: the screen is off, my health is not shown on their arm")
L.execute('for _ = 1, 20 do NOW = NOW + 0.5 W.receive("w|1|FINE|FINE") W.tick(NOW) end')
ok(L.eval("TRIES") == 2 and L.eval("W.disp.gui ~= nil") and L.eval("SCREEN") is True, "13.57: tried again without a load, and the screen is switched on with the display")
L.execute('CFG.busy = { busy = true } NOW = NOW + 1 W.tick(NOW) CFG.busy = nil CFG.body.create = function() TRIES = TRIES + 1 error("no") end TRIES = 0 for _ = 1, 200 do NOW = NOW + 0.5 W.receive("w|1|FINE|FINE") W.tick(NOW) end')
ok(L.eval("TRIES") == 6 and L.eval("SCREEN") is False, "it never works: five more tries, then left off")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
