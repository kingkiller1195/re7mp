"""(13.9999) Mia's tape: what Marguerite notices, room for two in her hiding places, her entrances told, the crawl's jump off, the lid's row. Without the game.  py -3.12 tools/lua_1399b_tape.py"""
import re, lupa.lua54 as lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
def cut(a, z): i = src.index(a); return src[i:src.index(z, i)]
FF = cut("\nA.ff = {", "\nend -- do (A.ff)") + "\nend"
SEE = cut("A.STEALTH, A.SEE_M", "\n") + "\n" + cut("\nA.eye = {", "\n-- (13.6, 19 Dec")
MOCK = r'''
T=100 sent={} calls={} os.clock=function() return T end say=function() end
peer_present=function() return true end death={suppress_until=0} pstat={}
objs={} me={get_address=function() return 7 end} player_object=function() return me end tape=true
scene={call=function(_,k,n) return objs[n] end} scene_object=function() return scene end
hooks={} sdk={typeof=function(n) return n end,to_int64=function(x) return x end,to_ptr=function(x) return x end,get_managed_singleton=function() return cs end,
 hook=function(m,a,b) hooks[m]={a,b} end,find_type_definition=function(t) return {get_method=function(_,n) return t.."."..n end,get_field=function() return {get_data=function() return 1 end} end} end}
wall=false cs={call=function() return wall end} Vector3f={new=function(x,y,z) return {x=x,y=y,z=z} end}
rotate=function(_,v) return v end
function obj(n,on,k) local o={k=k or 0,on=on,col=true,armed=(k or 0)==0}
 o.walk=function() if o.armed then o.armed=false o.k=o.k+1 calls[#calls+1]='own' end end -- (as onOverlapping)
 o.fsm={call=function(_,f,v) calls[#calls+1]=n.." "..tostring(v) end}
 o.get_address=function() return n end
 o.call=function(_,f,t) if f=="get_UpdateSelf" then return o.on elseif f=="set_UpdateSelf" then o.on=t
  elseif t=="app.TriggerInAction" then return {get_field=function(_,f) if f=="_IsOnColliderSet" then return o.armed end return o.k end,set_field=function(_,f,v) o.armed=v end} elseif t=="via.fsm.Fsm" then return o.fsm
  elseif t=="via.physics.Colliders" then return {call=function(_,_,v) o.col=v end} end end
 objs[n]=o return o end
head={call=function() return {x=0,y=1.5,z=0} end}
xf={call=function(_,k) if k=="get_Position" then return {x=0,y=0,z=0} elseif k=="get_Rotation" then return {x=0,y=0,z=0,w=1} else return head end end}
root={name="Em3100",xf=xf,go={call=function() return true end}}
enemy={local_roots={root},hit={wall_between=function() return nil end}} state={role=ROLE,local_pos={x=0,y=-2.1,z=0},local_pose={crouch=true}}
CFG={EYE_HEIGHT=1.6,ids={family=function(n) return n:lower():match("^em%d+") end},who={in_other_scene=function() return tape end},busy={busy=false},dw={},hsend=function(k,v) sent[#sent+1]=k.." "..v end,
 tgt={dist2d=function(p,x,z) return math.sqrt((p.x-x)^2+(p.z-z)^2) end,think_of=function() return nil end}}
A={pick={},n={}}
'''
def game(role="host"):
    R = lupa.LuaRuntime(); R.execute("ROLE='%s'" % role); R.execute(MOCK); R.execute(SEE); R.execute(FF); return R
bad = 0
def check(what, ok, extra=""):
    global bad; bad += not ok; print(("ok    " if ok else "FAIL  ") + what, "" if ok else extra)
L = lambda g, n: list(g.globals()[n].values())
g = game()
N = lambda name, x, z, sp, low="false": g.eval("(function() local a,b=A.notices({name='%s',xf=xf},{x=0,y=0,z=0},{x=%s,y=1.6,z=%s},%s,%s) return tostring(a)..' '..tostring(b) end)()" % (name, x, z, sp, low))
check("running behind her back is nothing to her", N("Em3100", 0, -4, 5) == "false nil", N("Em3100", 0, -4, 5))
check("the house Jack still hears it", N("Em3000", 0, -4, 5) == "true heard")
check("close and in the clear: felt", N("Em3100", 0, -1.5, 0) == "true close")
g.execute("wall=true"); check("close with a wall between, standing: not", N("Em3100", 0, -1.5, 5) == "false nil", N("Em3100", 0, -1.5, 5))
check("seen in front only without a wall", N("Em3100", 0, 4, 0) == "false nil"); g.execute("wall=false"); check("seen in front", N("Em3100", 0, 4, 0) == "true seen")
C = lambda x, y, z: g.eval("A.ff.by_cover({x=%s,y=%s,z=%s})" % (x, y, z))
check("the three places the joiner was caught in count", all(C(x, -2.1, z) for x, z in ((-23.0, 95.5), (-23.2, 95.3), (-23.4, 95.3))))
check("the middle of the room, the corridor and standing do not", not any((C(-20.2, -2.1, 91.1), C(-22.9, -2.1, 89.2), C(-22.5, -1.2, 95.3), C(-25, -2.1, 95.3))))
HOST = "A.ff.tick(T) h=hooks['app.Em3100Think.IsTargetVisionThrough'] function ask(t,r) h[1]({0,0,t}) return h[2](r) end "
g = game(); g.execute(HOST + "state.local_pos={x=-23.2,y=-2.1,z=95.3}"); check("her own question about the host: hidden beside the strip", g.eval("ask(7,0)") == 1 and g.eval("ask(8,0)") == 0)
g.execute("state.local_pose.crouch=false"); check("not when he stands", g.eval("ask(7,0)") == 0)
RUN = "function run(s) for _=1,s*10 do T=T+0.1 A.ff.tick(T) end end "
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true) run(1) o.k=1 run(1) o.k=2 run(1)"); check("my walking in is told once", L(g, "sent") == ["ffspawn 2"], L(g, "sent"))
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true,1) run(2)"); check("one that was over at the load is no news", L(g, "sent") == [])
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true) run(1) A.ff.on_spawn('2',T) run(1) o.k=1 run(1) A.ff.on_spawn('2',T) run(1)")
check("theirs starts mine once, and mine is then no news", L(g, "calls") == ["200_Fsm_MargaretAppear2nd true"] and L(g, "sent") == [], (L(g, "calls"), L(g, "sent")))
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true) run(1) A.ff.on_spawn('2',T) run(1) o.walk() run(1)")
check("my own walking in later does not run it again", L(g, "calls") == ["200_Fsm_MargaretAppear2nd true"] and L(g, "sent") == [], L(g, "calls"))
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true) run(1) o.walk() A.ff.on_spawn('2',T) run(1)")
check("both at once: told, theirs dropped, run once", L(g, "calls") == ["own"] and L(g, "sent") == ["ffspawn 2"], (L(g, "calls"), L(g, "sent")))
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true) run(1) A.ff.on_spawn('2',T) run(1) CFG.busy.busy=true run(1) CFG.busy.busy=false o=obj('200_Fsm_MargaretAppear2nd',true) run(1) o.walk() run(1)")
check("after a Retry my trigger works again", L(g, "calls") == ["200_Fsm_MargaretAppear2nd true", "own"] and L(g, "sent") == ["ffspawn 2"], (L(g, "calls"), L(g, "sent")))
g = game(); g.execute(RUN + "o=obj('200_Fsm_MargaretAppear2nd',true) o.armed=false run(1) A.ff.on_spawn('2',T) run(1)"); check("spent in the save: not run", L(g, "calls") == [])
g = game(); g.execute(RUN + "o=obj('230_Fsm_MargaretAppear',false) run(1) A.ff.on_spawn('3',T) run(25) o.on=true run(2)"); check("switched off here: left after a while, not started later", L(g, "calls") == [])
g = game(); g.execute(RUN + "o=obj('Fsm_MargueriteMoveCatch',true) run(1)"); check("the crawl's jump is off", g.eval("o.on") is False and g.eval("o.col") is False)
g = game(); g.execute("tape=false " + RUN + "o=obj('Fsm_MargueriteMoveCatch',true) run(1)"); check("not outside the tape", g.eval("o.on") is True)
check("no errors", g.eval("A.ff.n.errors") == 0, g.eval("A.ff.last_error"))
for pat, a, b in (("YukaFuta", "{x=-1.6,y=-1.4,z=77.7}", "{x=1.5,y=-4.2,z=79.6}"), ("Box_Close", "{x=2,y=-4.2,z=85}", "{x=2,y=-4.2,z=86.5}")):
    f = re.search(r'\^300_%s.*?busy = (function\(\).*?end),\n' % pat, src, re.S).group(1)
    r = lupa.LuaRuntime(); r.execute("state={}")
    up, down = (r.execute("state.local_pos=%s return (%s)()" % (q, f)) for q in (a, b))
    check(pat + ": waits while I am on the other side, then not", up is True and down is False, (up, down))
raise SystemExit(bad)
