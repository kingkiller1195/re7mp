# 13.179: the other player loads a save by hand or quits: I am asked whether I want to as well (CFG.leave).
# Outside the game, with stand-ins: two scripts, the game's own objects by their real names. Run: py -3.12 tools/lua_13179_ask.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
CODE = cut("CFG.ask = { HOLD_S", "function CFG.tapejoin.note(text)") + cut("CFG.leave = {", "-" * 94 + "\n-- (12.26) EVENT ENDS")
def game(ch=5):
    L = LuaRuntime()
    L.execute('''NOW, SENT, HOOK, KEY, CALLS, FLUSHED, CH, TITLE, SAVING, CAN = 0, {}, {}, {}, {}, 0, CHX, false, false, true
 local real = os.time os = { clock = function() return NOW end, time = real } function say() end function peer_present() return HERE ~= false end
 function net_send(k, m) SENT[#SENT + 1] = m end function net_on(k, f) KIND, GET = k, f end netmsg = { last_flush = 0 } function flush_messages() FLUSHED = FLUSHED + 1 end
 function hook_method(t, m, pre, post) HOOK[t .. "." .. m] = { pre, post } return true end
 reframework = { is_drawing_ui = function() return DRAWUI == true end, is_key_down = function(_, k) return KEY[k] == true end } state = { remote_name = "Ann" } pstat = { downed = false } json = {}
 function handle(result, closed) local h h = { result = result, closed = closed, call = function(_, m, v) if m == "get_Result" then return h.result elseif m == "set_Result" then h.result = v
   elseif m == "get_MenuHandle" then return { call = function(_, x) if x == "isClosed" or x == "isClose" then return h.closed elseif x == "requestClose" then h.closed = true end end } end end } return h end
 function menu(steps) local m m = { open = false, step = 0, want = nil } local h = { call = function(_, f, v) if f == "getStep" then return m.step elseif f == "changeStepNextUpdate" then m.want = v m.step = v end end,
   get_field = function(_, f) if f == "_Elements" then return { call = function(_, x, i) if x == "get_Count" then return #steps end return { call = function() return steps[i + 1] end } end } end end }
   m.get_field = function(_, f) if f == "_Step" then return h elseif f == "_cutinHandle" then return m.box end end
   m.call = function(_, f) if f == "get_IsOpen" then return m.open elseif f == "titleReturn" then CALLS[#CALLS + 1] = "titleReturn" HOOK["app.PauseMenu.titleReturn"][1]({}) TITLE = TITLE_COMES ~= false end end return m end
 PAUSE, MAIN = menu({ 0, 2, 3, 4, 5 }), menu({ 0, 1, 2, 3, 4, 5, 6, 8 })
 MM = { get_field = function() return { call = function() return PAUSE end } end, call = function(_, m, v) CALLS[#CALLS + 1] = m .. " " .. tostring(v) if m:find("^isCanOpen") then return CAN end if m == "openPauseMenu" then PAUSE.open, PAUSE.step = true, 0 CFG.menu.open = true end end }
 sdk = { typeof = function(t) return t end, find_type_definition = function(t) return {} end, to_managed_object = function(o) return o end, to_int64 = function(v) return v end,
   get_managed_singleton = function(n) if n == "app.MenuManager" then return MM end return { call = function(_, m) return SAVING end } end }
 function scene_object() return { call = function() return { MAIN } end } end draw = {}
 CFG = { DEFAULT_NAME = "?", busy = { busy = false }, menu = { open = false }, mold = { items = function(a) return a end }, marg = { jobs = {} }, mp = { sign = function() return SIGN or "" end }, retry = { thaw = function() THAWED = true end },
   body = { on_title = function() return TITLE end }, story = { my_chapter = function() return CH end }, chap = { rank = function(c) return ({ [5] = 1, [6] = 2 })[c] end }, vsync = {}, cutskip = {}, stuck = {}, tvask = {}, jack = { mine = function() return SCENE end },
   savedir = { state = "coop", rows = {}, read_labels = function() return CFG.savedir.rows end },
   tapejoin = { KEY_YES = 0x59, KEY_NO = 0x4E, TAPE_CHAPTERS = { [7] = true }, mid_text = function(t) DRAWN[#DRAWN + 1] = t end } }
 function go(t) for _ = 1, math.floor(t * 20 + 0.5) do NOW = NOW + 0.05 local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end CFG.leave.update(NOW) DRAWN = {} CFG.leave.draw(NOW) end end
 function press(k) go(0.1) KEY[k] = true go(0.1) KEY[k] = false go(0.1) end function said(t) for _, s in ipairs(CFG.leave.lines) do if s:find(t, 1, true) then return true end end return false end
 function hook(n, ...) HOOK[n][1]({ 0, ... }) end
 function load_by_hand(slot) hook("app.SaveMenu.updateStepLoadGame", {}) hook("app.SaveDataManager.loadFileAutoRequest", {}, slot) HOOK["app.SaveMenu.updateStepLoadGame"][2]() end
 function shown(t) return DRAWN[1] ~= nil and DRAWN[1]:find(t, 1, true) ~= nil end'''.replace("CHX", str(ch)))
    L.execute(CODE); L.execute("NOW = 100"); return L
def carry(a, b):
    out = [a.eval(f"SENT[{i}]") for i in range(1, a.eval("#SENT") + 1)]; a.execute("SENT = {}")
    for m in out: b.eval("GET")(m)
    return out
Y, N = "press(0x59)", "press(0x4E)"
ok('101 }, -- (13.179)' in src and game().eval("KIND") == 101, "kind 101, also passed on to players 3 and 4")
# --- what is told
a = game(); a.execute("hook('app.SaveDataManager.loadFileAutoRequest', {}, 0)"); ok(a.eval("#SENT") == 0, "Continue, Retry, game over, chapter jump: the same call, not from the Load menu: nothing is told")
a.execute("load_by_hand(4)"); ok(a.eval("#SENT == 1 and SENT[1] == 'load|4|0|'"), "a load from the Load menu: told")
a = game(); a.execute("HERE = false load_by_hand(4)"); ok(a.eval("#SENT") == 0, "nobody there: nothing")
a = game(); a.execute("m = menu({}) m.box = handle(2, false) hook('app.PauseMenu.updateStepQuit', m) m.box = handle(1, true) hook('app.PauseMenu.updateStepQuit', m)"); ok(a.eval("#SENT") == 0, "the box 'Quit?' open, or closed with a no: nothing")
a.execute("m.box = handle(0, true) for i = 1, 5 do hook('app.PauseMenu.updateStepQuit', m) end hook('app.PauseMenu.titleReturn')"); ok(a.eval("#SENT == 1 and SENT[1] == 'quit|title||'"), "closed with a yes: told once")
a.execute("NOW = NOW + 20 hook('app.TitleSubMenu.updateStepQuit', m)"); ok(a.eval("SENT[2] == 'quit|desk||' and FLUSHED == 1"), "the title's Quit: told, and written to the file at once")
# --- load
a, b = game(), game()
a.execute("CFG.savedir.rows = { [4] = { time = '2026-12-30 20:05:10' } } load_by_hand(4)"); b.execute("CFG.savedir.rows = { [2] = { time = '2026-12-30 20:07:00' }, [3] = { time = '2026-12-30 21:07:00' } }")
carry(a, b); b.execute("go(1)"); ok(b.eval("shown('Ann loads a save. Load one too?') and DRAWN[2]:find('20:07', 1, true) ~= nil"), "asked, with my own save from about the same time")
b.execute(N); ok(b.eval("SENT[1] == 'ans|no||' and #CALLS == 0 and CFG.leave.q == nil"), "N: nothing happens here"); carry(b, a); a.execute("go(0.1)"); ok(a.eval("shown('Ann plays on')"), "and they read it")
b = game(); b.execute("GET('load|4|0|') " + Y + " go(3)"); ok(b.eval("table.concat(CALLS, ',') == 'titleReturn' and MAIN.want == nil and #SENT == 1 and shown('Press a button: your Load list')"), "Y: the main story's pause menu has no Load (SEEN): back to the title first, not told as a quit")
b.execute("MAIN.open = true go(2) TITLE = false"); ok(b.eval("MAIN.want == 2 and THAWED and CFG.leave.act == nil"), "then the main menu opens its own Load list; nothing is loaded by itself")
b.execute("SENT = {} load_by_hand(2)"); ok(b.eval("#SENT") == 0, "the save I choose then is not asked about again")
b.execute("NOW = NOW + 100 CFG.menu.open = false load_by_hand(2)"); ok(b.eval("#SENT") == 1, "the next one is")
b = game(); b.execute("GET('load|4|0|') " + Y + " go(3) CFG.busy.busy = true TITLE = false go(5) CFG.busy.busy = false go(2)"); ok(b.eval("CFG.leave.act == nil and MAIN.want == nil"), "I pick Continue at the title instead: nothing hangs on")
b = game(28); b.execute("GET('load|4|0|') " + Y + " go(3)"); ok(b.eval("PAUSE.want == 5 and CALLS[1] == 'isCanOpenPauseMenuCH 1'"), "another episode: its pause menu opens at Load")
b = game(28); b.execute("PAUSE = menu({ 0, 4 }) GET('load|4|0|') " + Y + " go(3)"); ok(b.eval("PAUSE.want == nil and shown('Use Load in the main menu')"), "no Load line there: a line says what to do")
b = game(28); b.execute("CAN = false GET('load|4|0|') " + Y + " go(245)"); ok(b.eval("PAUSE.open == false and CFG.leave.act == nil and CFG.leave.n.not_done == 1"), "the game never allows its pause menu: given up, told in words")
for what, cond in (("I am at the title", "TITLE = true"), ("I just loaded one", "load_by_hand(1)"), ("a shared Retry", "CFG.retry.shared_at = NOW")):
    b = game(); b.execute(cond + " GET('load|4|0|') TITLE = false go(5)"); ok(b.eval("CFG.leave.q == nil and CFG.leave.n.left_out == 1"), "not asked: " + what)
b = game(); b.execute("CFG.busy.busy = true GET('load|4|0|t') CFG.busy.busy = false go(2)"); ok(b.eval("CFG.leave.q") is None, "both start from the title: not asked")
# --- waiting, one question at a time
b = game(); b.execute("CFG.tapejoin.incoming = {} GET('load|4|0|') go(40) " + Y); ok(b.eval("#DRAWN == 0 and CFG.leave.q ~= nil and CFG.leave.q.left == 30"), "another question is up: this one waits, its time stands still")
b.execute("KEY[0x59] = true go(0.2) CFG.tapejoin.incoming = nil go(0.5)"); ok(b.eval("shown('Load one too?') and CFG.leave.q ~= nil"), "the key still held from that one is no answer"); b.execute("KEY[0x59] = false " + Y); ok(b.eval("CFG.leave.n.yes") == 1, "a new press is")
b = game(); b.execute("SCENE = true GET('load|4|0|') go(10)"); ok(b.eval("#DRAWN == 0"), "a cutscene: it waits"); b.execute("go(115)"); ok(b.eval("CFG.leave.q == nil and CFG.leave.act == nil"), "never a moment: over")
b = game(); b.execute("GET('load|4|0|') go(31)"); ok(b.eval("CFG.leave.q == nil and CFG.leave.act == nil and SENT[1] == 'ans|no||' and #CALLS == 0"), "no answer is a no")
b = game(); b.execute("GET('load|4|0|') go(1) CFG.busy.busy = true go(1)"); ok(b.eval("CFG.leave.q") is None, "my own game loads meanwhile: the question is gone")
# --- quit
b = game(); b.execute("GET('quit|title||') go(1)"); ok(b.eval("shown('Ann quits to the main menu. Quit too? What you have not saved is LOST.')"), "asked, and it says what is lost")
b.execute(Y + " go(3)"); ok(b.eval("table.concat(CALLS, ',') == 'titleReturn' and SENT[1] == 'ans|yes||' and #SENT == 1 and CFG.leave.act == nil"), "Y: my game goes to the title by its own call, and does not ask back")
b = game(); b.execute("SAVING = true GET('quit|title||') " + Y + " go(3)"); ok(b.eval("#CALLS") == 0, "not while the game saves"); b.execute("SAVING = false go(1)"); ok(b.eval("CALLS[1]") == "titleReturn", "then it does")
b = game(); b.execute("GET('quit|title||') go(31)"); ok(b.eval("#CALLS == 0 and CFG.leave.act == nil"), "no answer: I play on"); b.execute("GET('quit|desk||') go(1)"); ok(b.eval("CFG.leave.q") is None, "they leave RE7 right after: not asked twice")
b = game(28); b.execute("GET('quit|title||') " + Y + " go(3)"); ok(b.eval("PAUSE.want == 4 and CALLS[1] == 'isCanOpenPauseMenuCH 1' and CALLS[3] == nil"), "another episode: its own pause menu at Quit, the game's box is mine to answer")
b = game(); b.execute("TITLE = true GET('quit|title||') go(1)"); ok(b.eval("CFG.leave.q") is None, "I am at the title: not asked")
b = game(); b.execute("GET('quit|desk||') " + Y + " go(3)"); ok(b.eval("CALLS[1] == 'titleReturn' and TITLE and MAIN.want == nil and shown('Press a button')"), "to the desktop: the title first")
b.execute("MAIN.open = true go(2) MAIN.box = handle(2, false) SENT = {} go(1) hook('app.TitleSubMenu.updateStepQuit', MAIN)"); ok(b.eval("MAIN.want == 8 and MAIN.box.result == 0 and MAIN.box.closed"), "then the main menu's own Quit, its box gets the yes")
b.execute("hook('app.TitleSubMenu.updateStepQuit', MAIN)"); ok(b.eval("#SENT") == 0, "and that is not asked back")
b = game(); b.execute("TITLE = true MAIN.box = handle(2, false) hook('app.TitleSubMenu.updateStepQuit', MAIN)"); ok(b.eval("MAIN.box.result") == 2, "my own Quit at the title is never answered for me")
b = game(); b.execute("GET('quit|title||') go(1) GET('load|4|0|') go(1)"); ok(b.eval("CFG.leave.q.kind") == "load", "who quit and loads again: the newest word counts, one question")
# --- 3 and 4 players, older builds
a, b = game(), game(); a.execute("SIGN = '|Bob' load_by_hand(1)"); carry(a, b); b.execute("go(1)"); ok(b.eval("shown('Bob loads a save')"), "in a lobby: by name")
b = game(); b.execute("GET('') GET('hello') GET('quit|x') GET('load') go(1)"); ok(b.eval("CFG.leave.last_error") is None, "words nobody knows do no harm")
print("FAILED" if bad else "all ok"); raise SystemExit(bad > 0)
