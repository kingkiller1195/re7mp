# 13.99996: a flag that went off is not told after a load, a scene run fast once both press, the voices, a Molded lost for a moment. py -3.12 tools/lua_1399996_voices.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new(extra=""):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''T0 = 100 os.clock = function() return T0 end function say() end sent = {} function net_send(k, t) sent[#sent + 1] = k .. ":" .. t end PEER = true function peer_present() return PEER end
state = { local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 1, y = 0, z = 0 }, remote_name = "Bob" } pstat = {} enemy = { hit = {} } HANDLER = {} function net_on(k, f) HANDLER[k] = f end
CFG = { ask = { take = function() end, words = function() return "" end }, DEFAULT_NAME = "x", tapejoin = { KEY_YES = 89, mid_text = function(t) TEXT = t end }, busy = {}, menu = {}, dw = {}, tvask = {}, vsync = { MSG = 39, receive = function(p) FILM = p end }, mp = { peers = {} } }
KEY = false reframework = { is_drawing_ui = function() return false end, is_key_down = function() return KEY end }
function one(pre, w) for _, x in ipairs(type(w) == 'table' and w or { w }) do if PLAYED[1] == pre .. x then return true end end return false end SPEED = {} sdk = { get_native_singleton = function() return 1 end, find_type_definition = function() return 1 end, typeof = function(t) return t end, call_native_func = function(_, _, m, v) SPEED[#SPEED + 1] = v end }
function player_object() return "me" end ''' + extra)
    return L
# 1. the flags
L = new("FG = { vars = {}, n = {}, MSG_CHARS = 900, event = function() end, value = function(e) return e.now end } function prefix_of() return 'c03_1_' end")
L.execute(cut("function FG.take_batch(", "\n-- the other player's message: flags that are on there"))
L.execute("for n, v in pairs({ c03_1_A = true, OlicanInteract = false, c03_1_B = true }) do FG.vars[n] = { set = 's', val = true, now = v } end")
L.execute("list = { 'c03_1_A', 'OlicanInteract', 'c03_1_B' } a, n = FG.take_batch(list, nil, true)")
ok(L.eval("a") == "g|s|A,B" and L.eval("n") == 2 and L.eval("#list") == 0 and L.eval("FG.vars.OlicanInteract.val") is False, "the barrel's flag went off after the list was written: left out, the others are told")
L.execute("FG.vars.OlicanInteract.val = true list = { 'OlicanInteract' } a = FG.take_batch(list, nil, true)"); ok(L.eval("a") is None and L.eval("#list") == 0, "a batch of only such flags: nothing is sent, the list goes on")
L.execute("FG.vars.OlicanInteract.val = true list, q = { 'OlicanInteract' }, { OlicanInteract = 1 } a = FG.take_batch(list, q)"); ok(L.eval("a") == "g|s|!OlicanInteract" and L.eval("next(q)") is None, "a flag that just came on is told as before")
# 2. the scene skip
SC = "Animation/Ingame/c03/c03e10_00/c03e10_00_pl0000.motlist"
def skip(scene=SC, theirs=SC):
    L = new(); L.execute('''ACTIVE, FRAME = true, 10 CFG.door = { get = function(o, m) if m == "get_isActive" then return ACTIVE elseif m == "get_Frame" then return FRAME elseif m == "get_EndFrame" then return 1000 end return 1 end }
MUTE = {} CFG.pnote = { sound = function(v) MUTE[#MUTE + 1] = v end, other_paused = function() return PAUSE == true end }''')
    L.execute(cut("CFG.cutskip = {", "\n-- (13.99996, 27 Dec, the owner: \"Put voice lines"))
    L.execute("net_on(39, function(payload) if not CFG.cutskip.receive(payload) then CFG.vsync.receive(payload) end end)")
    L.execute(f'''MINE, THEIRS = "{scene}", {'"%s"' % theirs if theirs else 'nil'}
function go(s) for _ = 1, math.floor(s * 10 + 0.5) do T0 = T0 + 0.1 CFG.jack = {{ TTL = 4, s = {{ path = MINE, t = T0 }}, remote = THEIRS and {{ path = THEIRS, at = T0 }} }} CFG.cutskip.update(T0) end TEXT = nil CFG.cutskip.draw(T0) end
function press() KEY = true go(0.1) KEY = false go(0.1) end''')
    return L
L = skip(); L.execute("go(3)"); ok("both must press" in (L.eval("TEXT") or ""), "in the same scene: it is offered, both must press")
L.execute("press()"); ok(L.eval("sent[1]") == "39:c|c03e10_00" and L.eval("#SPEED") == 0 and "1 of 2" in L.eval("TEXT"), "only I pressed: told, nothing runs fast")
L.execute("HANDLER[39]('c|c03e10_00') go(0.3)"); ok(L.eval("SPEED[#SPEED]") == 8 and L.eval("MUTE[1]") is True and L.eval("CFG.cutskip.last_error") is None, "both pressed: 8 times, silent")
L.execute("FRAME = 950 go(0.1)"); ok(L.eval("SPEED[#SPEED]") == 1, "the last frames of a clip run at 1")
L.execute("FRAME = 10 go(0.2) ACTIVE = false go(0.1)"); ok(L.eval("SPEED[#SPEED]") == 1 and L.eval("CFG.cutskip.fast") is None, "my player is free: speed 1 at once")
L.execute("go(2)"); ok(L.eval("MUTE[#MUTE]") is False, "and the sound comes back")
both = "go(3) press() HANDLER[39]('c|c03e10_00') go(0.3) "
for what, do in (("their scene is over", "THEIRS = nil go(0.1)"), ("they pause", "PAUSE = true go(0.1)"), ("a load", "CFG.busy.busy = true go(0.1)"), ("too long", "go(46)"), ("the scene is over", "MINE = 'x' go(0.1)")):
    L = skip(); L.execute(both + "S1 = SPEED[#SPEED] " + do); ok(L.eval("S1") == 8 and L.eval("SPEED[#SPEED]") == 1 and L.eval("CFG.cutskip.fast") is None, "ends at speed 1: " + what)
L = skip(); L.execute(both + "state.role = 'join' THEIRS = nil go(1) S1 = SPEED[#SPEED] MINE = 'x' go(0.1)"); ok(L.eval("S1") == 8 and L.eval("SPEED[#SPEED]") == 1, "the host is through first: the joiner's rest runs on fast, then speed 1") # (13.99997)
def never(what, L): L.execute(both); ok(L.eval("#SPEED") == 0 and L.eval("TEXT") is None, "not offered: " + what)
never("they are not in the scene", skip(theirs=None))
never("the ship's computer (it waits for presses)", skip(*[SC.replace("c03e10_00", "c04e70_00")] * 2))
never("the choice between Mia and Zoe", skip(*[SC.replace("c03e10_00", "c03e64_01")] * 2))
L = skip(); L.execute("CFG.mp.peers[3] = {}"); never("a lobby of 3 or 4", L)
L = skip(theirs=None); L.execute("PEER = false go(3) press() go(0.2)"); ok(L.eval("SPEED[#SPEED]") == 8, "nobody connected: my own press is enough")
L = skip(); L.execute("HANDLER[39]('v|vote')"); ok(L.eval("FILM") == "v|vote", "a film's message still goes to the films")
# 3. the voices
def voice(mine="mia", theirs="jack"):
    L = new(f'''CFG.who = {{ mine = function() return "{mine}" end, remote = "{theirs}" }} CFG.guard = {{ why = function() end, cutscene = function() return SCENE end }} CFG.door = {{ get = function() return true end }}
PLAYED = {{}} HAS = true CFG.snd = {{ alive = function() return true end, fx_folder = function() return "f" end, build = function(k, files) return {{ go = 1, folder = "f", step = 0, files = #files, c = {{ call = function(_, m, id) if m:find("^exists") then return HAS end PLAYED[#PLAYED + 1] = "me:" .. id end }} }} end,
settle = function(p) p.step, p.ready = 3, true end, trigger_at = function(_, id) PLAYED[#PLAYED + 1] = "them:" .. id return true end }} function hook_method(_, _, f) HOOK = f return true end sdk.to_managed_object = function(o) return o end ''')
    L.execute(cut("CFG.pvoice = {", "\nfunction CFG.vsync.report()").rstrip()); L.execute("CFG.mp = CFG.mp or {} CFG.mp.say = function() return false end CFG.mp.peers = CFG.mp.peers or {} V = CFG.pvoice V.not_the_games = function() return false end V.update(T0)"); return L
L = voice(); L.execute("V.health(-5, T0)"); ok(L.eval("#sent") == 0, "a scratch: no voice")
L.execute("V.health(-40, T0) V.health(-40, T0)"); ok(L.eval("#sent") == 1 and L.eval("sent[1]") == "95:s|mia|hurt" and L.eval("#PLAYED") == 0, "hurt: told once, with my character")
L.execute("T0 = T0 + 2 V.health(-300, T0) V.event('heal', T0)"); ok(L.eval("sent[2]") == "95:s|mia|hurtL" and L.eval("sent[3]") == "95:s|mia|heal" and L.eval("one('me:', V.WHO.mia.heal)"), "badly hurt; healing is heard by me too")
hit = "function info(n) return { call = function(_, m) return { call = function() return n end } end } end "
L.execute(hit + "HOOK({ 1, 2, info('wp1000') }) go = V.due enemy.hit.my_attack_at = T0 HOOK({ 1, 2, info('Em4000') }) go2 = V.due HOOK({ 1, 2, info('wp1000') }) T0 = T0 + 1 V.update(T0)")
ok(L.eval("go") is None and L.eval("go2") is None and L.eval("sent[4]") == "95:s|mia|kill", "a kill counts only with a weapon just after a shot of mine")
L.execute("SCENE = true T0 = T0 + 9 V.health(-40, T0)"); ok(L.eval("#sent") == 4, "silent in a scene")
L = voice(); L.execute("HANDLER[95]('s|jack|kill')"); ok(L.eval("one('them:', V.WHO.jack.kill)"), "their Jack laughs from their body")
L.execute("HAS = false HANDLER[95]('s|jack|heal') HANDLER[95]('s|nobody|kill') HANDLER[95]('s|jack|dance')"); ok(L.eval("#PLAYED") == 1 and L.eval("V.n.errors") == 0, "a sound that is not there, or nonsense: nothing")
L = voice("eveline", "ethan"); L.execute("V.health(-40, T0)"); ok(L.eval("#sent") == 0, "a character without voice sounds stays silent")
# 4. a Molded lost for a moment
L = new("CFG.molded = { n = {}, is_bug = function() return false end } CFG.mold = { molded = function() return true end } CFG.pnote = {} c = { xf = { call = function() return POS end } } POS = { x = 5, z = 0 }")
L.execute(cut("CFG.molded.LOST_S, CFG.molded.LOST_M", "\nfunction CFG.molded.holds_me(") + "f = function(e) return CFG.molded.just_lost('Em4000', c, e, T0) end")
L.execute("a = f(nil) T0 = T0 + 2 b = f({ inactive = true, alive = true, rx = 1 }) T0 = T0 + 2 d = f(nil)"); ok((L.eval("a"), L.eval("b"), L.eval("d")) == (True, True, False), "near me it stays 3 s, then it is put away")
L.execute("f({ alive = true, rx = 1 }) a = f(nil) POS.x = 90 b = f(nil)"); ok(L.eval("a") is True and L.eval("b") is False, "it came back: the time starts anew; a far one goes at once")
L.execute("POS.x = 5 a = f({ alive = false, inactive = true })"); ok(L.eval("a") is False, "a dead one is not held")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
