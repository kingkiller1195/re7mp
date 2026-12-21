# (13.34) Step 3 piece C: deaths and revives with 3 or 4 players (the owner, 21 Dec: "dead player 3 and 4 is the same as player 2, everyone can revive each other").
# The real script text (the new team block, apply_remote_death, H.clamp_active) under lupa: py -3.12 tools/lua_1334.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
team_code = cut("\nCFG.mp.TEAM_KIND = 61", "\n----------------------------------------------------------------------------------------------\n-- (12.34, 2 Dec) THE BLEED-OUT")
death_code = cut("\nlocal function apply_remote_death(who, kind)", "\nnet_on(DEATH_MSG")
clamp_code = cut("\nfunction H.clamp_active(now)", "\n-- The game reloaded or ended")
send_code = cut("\nfunction H.send_event(kind, arg)", "\nCFG.apiH = H")
bad = 0

def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute('''NOW = 10 KILLED, CHAT, GOT = 0, {}, {}
os = { clock = function() return NOW end }
CFG = { mp = { peers = {} }, team = { list = {} }, dw = { remote_dead = function() return false end }, DEFAULT_NAME = "the other player" }
state = { role = "join", remote_name = "Hal", local_pos = { x = 0, y = 0, z = 0 }, remote = { pos = { x = 30, y = 0, z = 0 } } }
pstat = { sent = 0, downed = false, bleed = { on = true }, revive_radius = 3, revive_accept_m = 12.5, revive_hold = 3, no_hold_until = 0, remote = nil }
death = { mode = 4, exec_wipe = true, suppress_until = 0, received = 0, exec_received = 0, exec_skipped = 0, last = "" }
RE7 = { kill_local_player = function() KILLED = KILLED + 1 return true end }
H = { PH_MSG = 7 } netmsg = { handlers = {} }
net_on = function(k, h) netmsg.handlers[k] = h end
chat_add = function(who, text) CHAT[#CHAT + 1] = text end say = function() end
peer_present = function() return true end
netmsg.handlers[7] = function(p) GOT[#GOT + 1] = { p = p, who = CFG.mp.who_override } if pstat.remote then pstat.remote.at = NOW end end
SENT = {} net_send = function(k, t) SENT[#SENT + 1] = k end''')
L.execute(team_code + death_code + "\n_G.apply_remote_death = apply_remote_death\n" + clamp_code + send_code)
L.execute('''function lobby(team) CFG.mp.peers = { [3] = { name = "Ben", target = { x = 1, y = 0, z = 0 } }, [4] = { name = "Cat", target = { x = 6, y = 0, z = 0 } } } CFG.team.list = team end
function two() CFG.mp.peers = {} CFG.team.list = {} end
UP, DOWN, DEAD = function(n) return { name = n, down = false, dead = false } end, function(n) return { name = n, down = true, dead = false } end, function(n) return { name = n, down = false, dead = true } end''')
# 1. two players: nothing changes
L.execute("two()")
ok(L.eval("CFG.mp.lobby4()") is False and L.eval("CFG.mp.death_text('died')") == "died", "two players: not a lobby of 4, deaths are sent as before")
L.execute("KILLED = 0 apply_remote_death('Hal', 'died')")
ok(L.eval("KILLED") == 1, "two players, a joiner: the host's death still ends my game (13.22)")
# 2. the team counts
L.execute("lobby({ [1] = UP('Hal'), [3] = DOWN('Ben'), [4] = DEAD('Cat') })")
ok(L.eval("CFG.mp.others_up()") is True and L.eval("CFG.mp.all_others_dead()") is False, "Hal up, Ben down, Cat dead: someone else is up")
L.execute("lobby({ [1] = DOWN('Hal'), [3] = DOWN('Ben'), [4] = DEAD('Cat') })")
ok(L.eval("CFG.mp.others_up()") is False, "everyone else down or dead: nobody up")
L.execute("lobby({ [1] = DEAD('Hal'), [3] = DEAD('Ben'), [4] = DEAD('Cat') })")
ok(L.eval("CFG.mp.all_others_dead()") is True, "everyone else dead")
L.execute("lobby({ [1] = UP('Hal') })")
ok(L.eval("CFG.mp.death_text('died')") == "died|j", "a joiner's death says it came from a joiner")
L.execute("state.role = 'host'")
ok(L.eval("CFG.mp.death_text('exec')") == "exec|h", "the host's says the host")
L.execute("state.role = 'join'")
# 3. deaths from everyone
L.execute("lobby({ [1] = UP('Hal'), [2] = UP('Ann') }) KILLED = 0 apply_remote_death('Hal', 'died|j')")
ok(L.eval("KILLED") == 0, "a joiner hears another JOINER's game over while up: nothing happens (it is not the host's)")
L.execute("KILLED = 0 death.suppress_until = 0 apply_remote_death('Hal', 'died|h')")
ok(L.eval("KILLED") == 1, "the host's game over ends everyone's (13.22, for players 3 and 4 too)")
L.execute("KILLED = 0 death.suppress_until = 0 apply_remote_death('Hal', 'exec|j')")
ok(L.eval("KILLED") == 1, "an execution of anyone wipes the team")
L.execute("KILLED = 0 death.suppress_until = 0 pstat.downed = true apply_remote_death('Hal', 'died|j')")
ok(L.eval("KILLED") == 1, "a real death of anyone while I am down: I die too, as with two")
L.execute("pstat.downed = false death.suppress_until = 0 pstat.no_hold_until = 0")
# 4. the hold
L.execute("lobby({ [1] = DOWN('Hal'), [3] = UP('Ben') })")
ok(L.eval("H.clamp_active(NOW)") is True, "the host is down but Ben is up: my lethal hit is held (I go down)")
L.execute("lobby({ [1] = DOWN('Hal'), [3] = DEAD('Ben'), [4] = DOWN('Cat') })")
ok(L.eval("H.clamp_active(NOW)") is False, "everyone else down or dead: my death is real (team wipe)")
# 5. revives from anyone
L.execute("lobby({ [1] = UP('Hal'), [3] = UP('Ben') }) GOT = {} pstat.downed = true netmsg.handlers[61]('e|revive||1.00|0.00|0.00')")
ok(L.eval("#GOT") == 1 and L.eval("GOT[1].who") == "Ben", "I am down, Ben's F8 revive arrives: handled as the other player's would be, in Ben's name")
ok(L.eval("CFG.mp.who_override") is None, "and the name is put back afterwards")
L.execute("GOT = {} pstat.downed = false netmsg.handlers[61]('e|revive||1.00|0.00|0.00')")
ok(L.eval("#GOT") == 0, "not down: a revive meant for someone else is ignored")
L.execute("GOT = {} pstat.downed = true netmsg.handlers[61]('e|reviving||50.00|0.00|0.00')")
ok(L.eval("#GOT") == 0, "someone reviving another player 50 m away does not pause my bleed-out clock")
L.execute("GOT = {} pstat.downed = false netmsg.handlers[61]('e|saved|tape|9.00|0.00|0.00')")
ok(L.eval("#GOT") == 1, "a save by anyone is passed on (it brings a dead player back)")
L.execute("pstat.downed = false")
# 6. F8 picks the nearest downed teammate, the other player (the host, for players 3 and 4) included
L.execute("lobby({ [1] = UP('Hal'), [3] = DOWN('Ben'), [4] = DOWN('Cat') })")
ok(L.eval("(CFG.mp.downed_near())") == "Ben", "F8: Ben (1 m, down) is picked")
L.execute("lobby({ [1] = UP('Hal'), [3] = UP('Ben'), [4] = DOWN('Cat') })")
ok(L.eval("(CFG.mp.downed_near())") == "Cat" and abs(L.eval("select(2, CFG.mp.downed_near())") - 6) < 0.01, "Cat is down 6 m away: found, with her distance (too far for F8)")
L.execute("lobby({ [1] = DOWN('Hal'), [3] = UP('Ben') }) pstat.remote = nil")
ok(L.eval("(CFG.mp.downed_near())") == "Hal", "the host down, with no kind 7 from him (a player 3 or 4): found from the team file and his stand-in")
# 6b. two downed players near the helper: only the one the helper meant gets up
L.execute("lobby({ [1] = UP('Hal'), [3] = DOWN('Ben') }) GOT = {} pstat.downed = true netmsg.handlers[61]('e|revive||1.50|0.00|0.00')")
ok(L.eval("#GOT") == 0, "Ann's F8 from 0.5 m of Ben and 1.5 m of me: meant for Ben, I stay down")
L.execute("GOT = {} netmsg.handlers[61]('e|revive||0.60|0.00|0.00')")
ok(L.eval("#GOT") == 1, "a near tie (0.6 m of me, 0.4 m of Ben): I get up too, rather than neither")
# 6c. one copy of each event, and a player 3 or 4's event leaves the other player's state alone
L.execute("SENT = {} lobby({ [1] = UP('Hal') }) H.send_event('revive', '') H.send_event('down', '')")
ok(L.eval("SENT[1]") == 61 and L.eval("SENT[2]") == 7 and L.eval("#SENT") == 2, "3 or 4 players: a revive goes on kind 61 only, a 'down' on kind 7 as before")
L.execute("SENT = {} two() H.send_event('revive', '')")
ok(L.eval("SENT[1]") == 7 and L.eval("#SENT") == 1, "two players: a revive goes on kind 7 only, as before")
L.execute("lobby({ [1] = UP('Hal'), [3] = UP('Ben') }) pstat.remote = { at = 1, h_at = 1 } pstat.downed = true GOT = {} netmsg.handlers[61]('e|revive||1.00|0.00|0.00')")
ok(L.eval("#GOT") == 1 and L.eval("pstat.remote.at") == 1, "Ben's revive: handled, and the other player's 'last heard' is not touched")
L.execute("pstat.downed = false GOT = {} netmsg.handlers[61]('e|heal|Herb|30.00|0.00|0.00')")
ok(L.eval("#GOT") == 1 and L.eval("GOT[1].who") == "Hal", "the other player's heal while I am up: passed on as before (their heal pose, the chat line)")
# 7. announcements
L.execute("CHAT = {} CFG.mp.announce({ [3] = UP('Ben') }, { [3] = DOWN('Ben') })")
ok(L.eval("CHAT[1]") is not None and "Ben is down" in L.eval("CHAT[1]"), "Ben goes down: everyone is told")
L.execute("CHAT = {} pstat.remote = { h_at = NOW } CFG.mp.announce({ [1] = UP('Hal') }, { [1] = DOWN('Hal') })")
ok(L.eval("#CHAT") == 0, "the other player (Hal), whose kind 7 reaches me, says it there himself: not said twice")
L.execute("CHAT = {} pstat.remote = nil CFG.mp.announce({ [1] = UP('Hal') }, { [1] = DOWN('Hal') })")
ok(L.eval("#CHAT") == 1, "a player 3 or 4 (no kind 7 from the host): the host going down is said from the team file")
print("all good" if not bad else f"{bad} FAILED")
