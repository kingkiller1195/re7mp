"""(13.4) Marguerite's pit fight and the insects on doors, without the game.  py -3.12 tools/lua_marg_pit.py"""
import lupa.lua54 as lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
a = src.index("\nCFG.marg = {"); body = src[a:src.index("\n-- (12.155, 17 Dec, the owner: \"when one player blows up the bombs", a)]
MOCK = r'''
T=100 sent={} calls={} F={} dead=false os.clock=function() return T end say=function() end net_on=function(_,f) rx=f end net_send=function(_,t) sent[#sent+1]=t end
peer_present=function() return true end tracer={crumb=function() end} scene_object=function() return scene end enemy_is_dead=function() return dead end
function obj(f,c) return {f=f or {},c=c or {},add_ref=function() end,release=function() end,get_address=function(s) return tostring(s) end,get_field=function(s,k) return s.f[k] end,set_field=function(s,k,v) s.f[k]=v end,
 call=function(s,k,...) local h=s.c[k] if h==nil then error("no method "..k) end if type(h)=="function" then return h(s,...) end return h end} end
ty=6
think=obj({},{get_currentThinkType=function() return ty end,set_currentThinkType=function(_,v) ty=v calls[#calls+1]="type "..v end})
order=obj({},{["setThinkState(app.AI.AIThinkStateSet)"]=function(_,s) ty=s.f.ThinkState calls[#calls+1]="state "..ty end})
ac=obj({},{["requestDeadAction()"]=function() calls[#calls+1]="death at "..ty end})
go=obj({},{["getComponent(System.Type)"]=function(_,t) return ({["app.Em3100ActionController"]=ac,["app.Em3100Think"]=think,["app.Em3100Order"]=order})[t] end})
hp=300
ddc=obj({},{get_health=function() return hp end,getHealthInfo=function() return obj({},{set_health=function(_,v) hp=v end}) end})
dac=obj({},{selfDie=function() hp=0 calls[#calls+1]="door gone" end})
tr=obj({},{get_Position={x=1,y=0,z=2}})
dgo=obj({},{get_Transform=tr,["getComponent(System.Type)"]=function(_,t) return t=="app.Em5540ActionController" and dac or ddc end})
bug=obj({},{get_GameObject=dgo}) scene=obj({},{["findComponents(System.Type)"]={bug}})
reason={get_field=function() return {get_data=function() return 1 end} end}
sdk={typeof=function(n) return n end,create_instance=function() return obj({},{[".ctor()"]=function() end}) end,find_type_definition=function() return reason end,
 get_managed_singleton=function() return obj({bugEnemyCommonBoard=board}) end}
info=obj({CurrentUseNum=3,MaxNum=3}) board=obj({Em5400SpawnEnableNum=0,Em5520SpawnEnableNum=2},{getUseBugEnemysNumInfo=function() return info end})
enemy={roots={{name="Em3100",go=go}}} state={role=ROLE}
CFG={mold={items=function(t) return t end},jack={s={}},jackdo={flag=function(n) return F[n] end,hook=function(_,_,f) gm=f end}}
function run(s) for _=1,s*10 do T=T+0.1 CFG.marg.update(T) CFG.doorbugs.update(T) if gm then gm() end end end
function push(s) for _=1,s*10 do T=T+0.1 CFG.jack.s={path="Animation/Ingame/c03/c03e61_00/motlist/x.motlist",t=T} CFG.marg.update(T) gm() end end
'''
def game(role="host"):
    R = lupa.LuaRuntime(); R.execute("ROLE='%s'" % role); R.execute(MOCK); R.execute(body); R.execute("run(1) calls={}"); return R
bad = 0
def check(what, ok, extra=""):
    global bad; bad += not ok; print(("ok    " if ok else "FAIL  ") + what, extra)
calls = lambda g: list(g.globals().calls.values())
g = game(); g.execute("run(60)"); check("on the hunt nothing is touched", calls(g) == [], calls(g))
check("room is made for her insects, not without end", g.eval("info.f.MaxNum") == 5 and g.eval("board.f.Em5520SpawnEnableNum") == 5 and g.eval("board.f.Em5400SpawnEnableNum") == 0)
g.execute("F.c03_3_Main_InsectFallEventLineOn=true push(20)"); check("not during the push", calls(g) == [], calls(g))
g.execute("run(4)"); check("after the push she is the pit fight's, once", calls(g) == ["state 4"], calls(g))
g = game(); g.execute("push(20) dead=true run(4)"); check("killed too early: her pit death is asked for", calls(g) == ["type 4", "death at 4"], calls(g))
g = game(); g.execute("F.c03_3_Main_InsectFallBattleFinish=true push(20) run(4)"); check("after the fight's end nothing", calls(g) == [], calls(g))
g = game("client"); g.execute("push(5) run(3) calls={} ty=6 CFG.marg.before_death({name='Em3100',go=go})"); check("the joiner's copy dies the pit death", calls(g) == ["type 4"], calls(g))
h, j = game(), game("client"); h.execute("hp=100 run(2) hp=0 run(2)")
m = list(h.globals().sent.values()); [j.globals().rx(x) for x in m]; j.execute("run(2)")
check("door insects burned in one game are gone in the other, told once", calls(j) == ["door gone"] and len(m) == 2 and len(list(j.globals().sent.values())) == 0, m)
check("no errors", all(x.eval("CFG.marg.n.errors + CFG.doorbugs.n.errors") == 0 for x in (g, h, j)), [x.eval("CFG.marg.last_error") for x in (g, h, j)])
raise SystemExit(bad)
