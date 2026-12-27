"""(13.13) Marguerite on Mia's tape: her death grab, her chase and the hiding places, without the game.  py -3.12 tools/lua_marg_tape.py"""
import lupa.lua54 as lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
a = src.index("\nA.ff = {"); body = src[a:src.index("\nend -- do (A.ff)", a)] + "\nend"
MOCK = r'''
T=100 sent={} calls={} os.clock=function() return T end say=function() end net_send=function(k,t) calls[#calls+1]="net "..k.." "..t end
peer_present=function() return true end DEATH_MSG=4 death={now=function() return 4 end,mode=4,exec_wipe=true,suppress_until=0,sent=0,exec_sent=0} pstat={}
RE7={kill_local_player=function() calls[#calls+1]="game over" return true end}
sdk={typeof=function(n) return n end,find_type_definition=function() return {get_method=function() return 1 end} end,hook=function() end} scene_object=function() return nil end me={} player_object=function() return me end
px,frame,hid,tape=1,0,false,true
pos={call=function(_,k) return {x=px,y=0,z=0} end}
layer={call=function(_,k) return frame end} motion={call=function() return layer end} go={call=function() return motion end}
root={name="Em3100",xf=pos,go=go}
think={call=function(_,k) assert(k=="IsTargetVisionThrough") return hid end}
enemy={local_roots={root}} state={role=ROLE,local_pos={x=0,y=1.6,z=0}}
CFG={mp={lobby4=function() return false end,death_text=function(k) return k end},dw={},who={in_other_scene=function() return tape end},guard={why=function() return held end},busy={busy=false},hsend=function(k,v) sent[#sent+1]=k.." "..v end,
 tgt={dist2d=function(p,x,z) return math.sqrt((p.x-x)^2+(p.z-z)^2) end,think_of=function() return think end}}
A={pick={},set_target=function(_,g) calls[#calls+1]=g==me and "aimed at me" or "?" end}
'''
def game(role):
    R = lupa.LuaRuntime(); R.execute("ROLE='%s'" % role); R.execute(MOCK); R.execute(body)
    R.execute("function run(s,f) for _=1,s*10 do T=T+0.1 if f then f() end if ROLE=='host' then A.ff.host_tick(T,{x=0,y=1.6,z=0}) end A.ff.tick(T) end end"); return R
bad = 0
def check(what, ok, extra=""):
    global bad; bad += not ok; print(("ok    " if ok else "FAIL  ") + what, "" if ok else extra)
L = lambda g, n: list(g.globals()[n].values())
H = "A.pick.Em3100={who='them',root=root} "
g = game("host"); g.execute("w={} A.grab_watch={Em3100=w} A.ff.grabbed('Em3100',w,'FFDeathGrapple_EM:FFDeathGrappleStart',T) run(30)")
check("a death grab on the stand-in is told, three times at most", L(g, "sent") == ["ffgrab Em3100.grab"] * 3, L(g, "sent"))
g = game("host"); g.execute("w={} A.ff.grabbed('Em3000_n1',w,'CommonTurn_EM:Turn',T) run(5)"); check("Jack's grabs are left alone", L(g, "sent") == [])
g = game("host"); g.execute(H + "run(5,function() frame=frame+1 end)"); check("running at the stand-in without a grab is told once", L(g, "sent") == ["ffgrab Em3100.near"], L(g, "sent"))
g = game("host"); g.execute(H + "run(5)"); check("not while the game stands still", L(g, "sent") == [], L(g, "sent"))
g = game("host"); g.execute(H + "run(5,function() frame=frame+1 A.ff.on_hide('1',T) end)"); check("not while the joiner is hidden", L(g, "sent") == [])
g = game("host"); g.execute(H + "tape=false run(5,function() frame=frame+1 end)"); check("not outside the tape", L(g, "sent") == [])
g.execute("A.ff.on_hide('1',T) x=A.ff.theirs_hidden('Em3100',T+1) y=A.ff.theirs_hidden('Em3100',T+9)"); check("hidden runs out when nothing more is heard", g.eval("x") is True and g.eval("y") is False)
ON = "A.ff.on('Em3100.%s',T) "
g = game("client"); g.execute(ON % "grab" + "run(1) enemy.grab_local.mine='x' run(3.8) death.suppress_until=T+30 run(5)")
check("the joiner's own Marguerite does it: nothing forced", L(g, "calls") == ["aimed at me"] and g.eval("A.ff.n.own_grab") == 1, L(g, "calls"))
g = game("client"); g.execute(ON % "grab" + "run(5)"); check("she does not: game over for both, once", L(g, "calls") == ["aimed at me", "net 4 exec", "game over"] and g.eval("enemy.grab_local.untilt") == 0, L(g, "calls"))
g = game("client"); g.execute("px=9 " + ON % "grab" + "run(5)"); check("too far on my screen: still the end", L(g, "calls") == ["net 4 exec", "game over"], L(g, "calls"))
g = game("client"); g.execute(ON % "near" + "run(5)"); check("'near' without a grab: back to the host's, nobody dies", L(g, "calls") == ["aimed at me"] and g.eval("A.ff.cur") is None, L(g, "calls"))
g = game("client"); g.execute("held='loading' " + ON % "grab" + "run(5)"); check("not during a load or a cutscene", L(g, "calls") == [])
g = game("client"); g.execute("hid=true run(4) hid=false run(1)"); s = L(g, "sent"); check("hiding is told, and repeated, and its end", s == ["ffhide 1"] * 3 + ["ffhide 0"], s)
g = game("client"); g.execute("death.suppress_until=T+30 CFG.busy.busy=true run(1) CFG.busy.busy=false run(1)"); check("a grab soon after the retry counts as a new death", g.eval("death.suppress_until - T") < 2.1)
check("no errors", g.eval("A.ff.n.errors") == 0, g.eval("A.ff.last_error"))
raise SystemExit(bad)
