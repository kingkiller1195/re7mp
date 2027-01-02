# 13.206, the characters' voices: Lucas, my own hurt sound, players 3 and 4. Outside the game. Run: py -3.12 tools/lua_13206.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); L.globals().CODE = cut("CFG.pvoice = {", "function V.report()") + "\nend"
L.globals().KIND64 = cut("net_on(CFG.mp.SAY_KIND, function(payload) -- (13.47)", "    if what ~= \"p\" then return end") + " end)"
L.execute("""NOW, GAMES = 100, {}
 function game(name, character, files, real) local E = setmetatable({ PLAYED = {}, STOPPED = {}, KIND = {}, name = name, pos = { x = #GAMES, y = 0, z = 0 } }, { __index = _G })
  E.os = { clock = function() return NOW end } E.state = { remote_name = "Bea", remote = { pos = { x = 1, y = 0, z = 0 } } } E.peer_present = function() return true end E.hook_method = function() return true end E.chat_add = function() end
  E.net_on = function(k, f) E.KIND[k] = f end E.net_send = function(k, p) for _, g in ipairs(GAMES) do if g ~= E and (k == 64 or g.partner == E.name) then g.KIND[k](p) end end end
  local me = { call = function(_, m, id) if m:find("^stopTriggered") then E.STOPPED[#E.STOPPED + 1] = id end end } E.player_object = function() return { call = function() return me end } end E.sdk = { typeof = function() end }
  E.CFG = { marg = { jobs = {} }, who = { mine = function() return character end, playing = function() return real or "ethan" end, remote = nil }, mp = { SAY_KIND = 64, peers = {}, say = function(w, t) if not LOBBY then return false end E.net_send(64, w .. "|" .. E.name .. "|" .. t) return true end },
   door = { get = function() return true end }, snd = { alive = function() return true end, fx_folder = function() return 1 end, settle = function(p) p.step, p.ready = 3, true end, trigger_at = function(c, id, at) E.PLAYED[#E.PLAYED + 1] = { id = id, x = at.x } return true end,
    build = function(_, paths) if files == 0 then return nil, "no sound file loaded" end return { step = SLOW and 0 or 3, folder = 1, files = #paths, c = { call = function(_, m, id) if m:find("^exists") then return files == nil or files[id] == true end E.PLAYED[#E.PLAYED + 1] = { id = id, me = true } end } } end } }
  assert(load(CODE, "voices", "t", E))() assert(load(KIND64, "kind64", "t", E))() GAMES[#GAMES + 1] = E return E end
 function tick(s) for _ = 1, s * 20 do NOW = NOW + 0.05 for _, g in ipairs(GAMES) do g.CFG.pvoice.update(NOW) local j = g.CFG.marg.jobs g.CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end end end
 function clear() for _, g in ipairs(GAMES) do g.PLAYED, g.STOPPED = {}, {} end end""")
ids = lambda g: [p["id"] for p in L.eval(f"{g}.PLAYED").values()]
# two players
L.execute("A, B = game('Ada', 'lucas'), game('Bea', 'ethan') A.partner, B.partner = 'Bea', 'Ada' tick(1) clear() A.CFG.pvoice.health(-40, NOW) tick(1)")
ok(len(ids("B")) == 1 and ids("B")[0] in (708246549, 220131612) and ids("A") and ids("A")[0] in (708246549, 220131612), "Lucas is hurt: his friend hears him, and he hears himself")
ok(L.eval("#A.STOPPED") >= 7 and L.eval("#B.STOPPED") == 0, "Ethan's pain is stopped in Lucas's own game only")
L.execute("clear() A.CFG.pvoice.health(-40, NOW) tick(1)"); ok(not ids("B") and not ids("A") and L.eval("#A.STOPPED") >= 7, "hurt again a second later: no second sentence, and no Ethan either")
L.execute("tick(5) clear() A.CFG.pvoice.health(-40, NOW) tick(1)"); ok(len(ids("B")) == 1, "after a while he speaks again")
L.execute("tick(5) clear() B.CFG.pvoice.health(-40, NOW) tick(1)"); ok(len(ids("A")) == 1 and not ids("B") and L.eval("#B.STOPPED") == 0, "Ethan as Ethan: his own game is left alone")
L.execute("GAMES = {} A, B = game('Ada', 'mia', nil, 'mia'), game('Bea', 'ethan') A.partner, B.partner = 'Bea', 'Ada' A.CFG.pvoice.health(-40, NOW) tick(1)"); ok(not ids("A") and L.eval("#A.STOPPED") == 0 and len(ids("B")) == 1, "Mia in her own part: the game's voice is hers already")
L.execute("GAMES = {} A, B = game('Ada', 'jack_before', nil, 'mia'), game('Bea', 'ethan') A.partner, B.partner = 'Bea', 'Ada' A.CFG.pvoice.health(-40, NOW) tick(1)"); ok(ids("A") == [2088825014] and L.eval("#A.STOPPED") >= 7, "Jack in Mia's part: Jack's grunt")
# without the add-on
L.execute("GAMES = {} A, B = game('Ada', 'lucas'), game('Bea', 'ethan', { [1838327457] = true, [530291449] = true }) A.partner, B.partner = 'Bea', 'Ada' tick(1) clear() A.CFG.pvoice.event('hurt', NOW) tick(1)"); a = ids("B")
L.execute("A.CFG.pvoice.event('kill', NOW) tick(1)"); ok(not a and len(ids("B")) == 1 and ids("B")[0] in (1838327457, 530291449) and L.eval("#B.CFG.pvoice.late") == 0, "a friend without Banned Footage: no pain, but a line for a kill")
L.execute("GAMES = {} A, B = game('Ada', 'lucas_mutated'), game('Bea', 'ethan', 0) A.partner, B.partner = 'Bea', 'Ada' A.CFG.pvoice.health(-200, NOW) tick(4)"); ok(ids("A") == [682146903] and not ids("B") and L.eval("#B.CFG.pvoice.late") == 0, "the mutated Lucas, badly hurt; a friend without Not a Hero hears nothing and nothing piles up")
# files still on the way
L.execute("SLOW = true GAMES = {} A, B = game('Ada', 'jack'), game('Bea', 'ethan') A.partner, B.partner = 'Bea', 'Ada' B.CFG.snd.settle = function(p, t) if t > 0 and NOW > T0 + 1 then p.step, p.ready = 3, true end end T0 = NOW A.CFG.pvoice.event('kill', NOW) tick(0.5)"); a = ids("B")
L.execute("tick(1.5)"); ok(not a and ids("B") == [515453888], "heard before the files are ready: said as soon as they are, once"); L.execute("SLOW = nil")
# four players
L.execute("""LOBBY, GAMES = true, {} A, B, C, D = game('Ada', 'lucas'), game('Bea', 'ethan'), game('Cem', 'joe'), game('Dan', 'ethan') A.partner, B.partner = 'Bea', 'Ada' C.state.remote_name, D.state.remote_name, B.state.remote_name = 'Zed', 'Zed', 'Ada'
 for _, g in ipairs({ B, C, D }) do g.CFG.mp.peers = { [1] = { name = 'Ada', target = { x = 50, y = 0, z = 0 } }, [3] = { name = 'Cem', target = { x = 70, y = 0, z = 0 } } } end A.CFG.mp.peers = { [3] = { name = 'Cem', target = { x = 70, y = 0, z = 0 } } } tick(1) clear() A.CFG.pvoice.health(-40, NOW) tick(1)""")
ok(all(len(ids(g)) == 1 for g in "BCD") and L.eval("C.PLAYED[1].x") == 50, "a lobby of four: all three others hear it once, from where he stands")
L.execute("clear() C.CFG.pvoice.event('kill', NOW) tick(1)"); ok(all(ids(g) == [596628025] or len(ids(g)) == 1 for g in "ABD") and L.eval("A.PLAYED[1].x") == 70, "player 3 is heard too, at player 3's place")
L.execute("clear() D.CFG.mp.peers = {} A.CFG.pvoice.event('heal', NOW) tick(1)"); ok(not ids("D") and len(ids("B")) == 1, "somebody in another part of the game: nothing is played at a wrong place")
ok(L.eval("A.CFG.pvoice.n.errors") == 0 and L.eval("D.CFG.pvoice.n.errors") == 0, "no errors")
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
