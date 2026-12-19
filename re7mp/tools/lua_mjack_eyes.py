"""(13.2) Mutated Jack's eyes between the two games, without the game.  py -3.12 tools/lua_mjack_eyes.py"""
import lupa.lua54 as lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
a = src.index("\nCFG.mjack = {"); body = src[a:src.index("\n-- (13.3, 19 Dec, the owner: \"the body bags", a)]
MOCK = r'''
T=100 sent={} calls={} os.clock=function() return T end say=function() end net_on=function(_,f) rx=f end net_send=function(_,t) sent[#sent+1]=t end peer_present=function() return true end player_object=function() end tracer={crumb=function() end}
function obj(f,c) return {f=f or {},c=c or {},add_ref=function() end,get_field=function(s,k) return s.f[k] end,set_field=function(s,k,v) s.f[k]=v end,call=function(s,k,...) local h=s.c[k] if h==nil then error("no method "..k) end if type(h)=="function" then return h(s,...) end return h end} end
function list(t) return obj({},{get_Count=#t,get_Item=function(_,i) return t[i+1] end}) end
E={} W={} for i=1,8 do E[i]=obj({Health=1000,IsWeakLostEnd=false}) W[i]=obj({n=i}) end
wc=obj({WeakSetInfoList=list(E)},{["setWeakParts(app.Em8100.WeakInfo, System.Boolean)"]=function(_,i,l) calls[#calls+1]="parts "..(i.f.n-1) end})
think=obj({},{get_BattleDirective=function() return obj({weak=obj({WeakInfoList=list(W)})}) end})
ac=obj({MyWeakController=wc,MyThink=think},{get_IsGrab=false,get_IsDead=false,get_IsTremors=false,get_IsBurnEnd=false,set_IsBurnEnd=function(s) s.c.get_IsBurnEnd=true end,changeBurn=function(_,v) calls[#calls+1]="burn "..tostring(v) end,breakBeam=function() calls[#calls+1]="beam" end,
 ["requestLargeDamage(app.Em8100.WeakDamageInfo, System.Single)"]=function(_,o) calls[#calls+1]="burst "..(o.f.Parts-9) E[o.f.Parts-8].f.IsWeakLostEnd=true E[o.f.Parts-8].f.Health=0 end})
go=obj({},{["getComponent(System.Type)"]=ac})
HK={} sdk={typeof=function() end,create_instance=function() return obj() end,find_type_definition=function() return {} end,to_int64=function(v) return v end,to_managed_object=function(v) return obj({},{["ToString()"]=v}) end}
enemy={roots={{name="Em8100",go=go}},driven={Em8100={go=go}},hit={quiet_why=function() end}} state={role=ROLE}
CFG={jackdo={hook=function(t,m,f) if t=="app.GameManager" and not NOHOOK then gm=f end HK[m]=f end}}
function run(n) for _=1,n do T=T+0.11 if gm then gm() end CFG.mjack.update(T) end end
'''
def game(role, nohook=False):
    R = lupa.LuaRuntime(); R.execute("ROLE='%s' NOHOOK=%s" % (role, str(nohook).lower())); R.execute(MOCK); R.execute(body); R.execute("run(3)"); return R
def pass_on(a, b):
    for m in list(a.globals().sent.values()): b.globals().rx(m)
    a.execute("sent={}")
bad = 0
def check(what, ok, extra=""):
    global bad; bad += not ok; print(("ok    " if ok else "FAIL  ") + what, extra)
h, j = game("host"), game("client"); pass_on(h, j); pass_on(j, h)
h.execute("E[1].f.Health=0 E[1].f.IsWeakLostEnd=true run(2)"); pass_on(h, j); j.execute("run(12)")
check("the host bursts an eye: burst on the joiner's copy by the mesh switch only", j.eval("E[1].f.IsWeakLostEnd") is True and list(j.globals().calls.values()) == ["parts 0"], list(j.globals().calls.values()))
check("...and the joiner does not tell it back as its own", not any(m.startswith("d|") for m in j.globals().sent.values()))
j.execute("E[3].f.Health=0 E[3].f.IsWeakLostEnd=true run(2)"); pass_on(j, h); h.execute("run(3)")
check("the joiner bursts an eye: burst on the host inside the game's update", list(h.globals().calls.values()) == ["burst 2"], list(h.globals().calls.values()))
n = game("host", True); n.globals().rx("d|2|1000.0|1"); n.execute("run(5)")
check("no hook on the game's update: no burst call is made", len(list(n.globals().calls.values())) == 0)
# (13.3) the fall into the water
h, j = game("host"), game("client"); pass_on(h, j); pass_on(j, h)
h.execute("ac.c.get_IsTremors=false run(2) ac.c.get_IsTremors=true run(3)")
check("the early flag alone is not the fall", "a|fall|0" not in list(h.globals().sent.values()))
h.execute("HK['startInteract(System.String)']({0,0,'em8100_Shout_PL'}) HK['startInteract(System.String)']({0,0,'em8100_Tremors_PL'}) run(3)"); sent = list(h.globals().sent.values())
check("the host's own fall is told once", sent.count("a|fall|0") == 1, sent)
j.execute("""fell=nil moved=nil pl=obj() player_object=function() return pl end give={player_pose=function() return 0,0,0 end}
ev=obj({},{["findEventSetting(System.String)"]=function() return obj() end,["startInteract(System.String)"]=function(_,n) fell=n end})
bp=obj({},{get_Transform=function() return obj({},{get_Position=function() return {x=1,y=2,z=3} end}) end})
scene_object=function() return obj({},{["findComponents(System.Type)"]=function() return {get_elements=function() return {ev} end} end,["findGameObject(System.String)"]=function() return bp end}) end
CFG.tp={place=function(_,x) moved=x end,why_not=function() end,target=function() return 20,-5,0 end,go=function(_,w) gone=w end}""")
pass_on(h, j); j.execute("run(2)")
check("the joiner is thrown down from his blow point", j.eval("fell") == "em8100_Tremors_PL" and j.eval("moved") == 1)
j.execute("run(60)"); check("still far from the host afterwards: taken there", j.eval("gone") is not None and j.eval("CFG.mjack.fall_at") is None)
# (13.6) the fire
h, j = game("host"), game("client"); pass_on(h, j); pass_on(j, h)
h.execute("HK.changeBurn({0,0,0}) ac.c.get_IsBurnEnd=true run(2)"); pass_on(h, j); j.execute("run(3)")
check("the host's fire starts on the joiner's game, once", list(j.globals().calls.values()) == ["burn false"], list(j.globals().calls.values()))
pass_on(j, h); h.execute("run(40)"); check("...and is not started again on the host", list(h.globals().calls.values()) == [])
h, j = game("host"), game("client"); pass_on(h, j); pass_on(j, h)
j.execute("ac.c.get_IsBurnEnd=true run(2)"); pass_on(j, h); h.execute("run(10)"); early = len(list(h.globals().calls.values())); h.execute("run(30)")
check("the joiner's fire starts on the host's if it has not by itself", early == 0 and list(h.globals().calls.values()) == ["burn false"])
# (13.6) his questions about his target (CFG.aim.mj)
a = src.index("A.mj = { hooked"); mj = src[a:src.index("\n-- an enemy that went for the stand-in is given back", a)]
R = lupa.LuaRuntime(); R.execute("""H={} N={} function at(x,y,z) local o o={call=function(_,k) if k=="get_Transform" then return o elseif k=="get_Position" then return {x=x,y=y,z=z} elseif k=="get_Rotation" then return {x=0,y=0,z=0,w=1} end end} return o end
function rotate(_,v) return v end sdk={PreHookResult={},to_int64=function(v) return v end,to_ptr=function(v) return v end,find_type_definition=function(t) return {get_method=function(_,m) return t:match("[%w]+$").."."..m end} end,hook=function(m,_,f) H[m]=f end}
CFG={mjack={ac={get_field=function(_,k) return ({_EMClimb=at(0,5,0),_EMClimbOffset=1})[k] end,call=function() return true end}}} A={pick={},forced={},note=function(t) N[#N+1]=t end}""")
R.execute("local A=A " + mj + """ A.mj.install() A.mj.name="Em8100" them={who="them",addr=7,root={xf=at(0,0,0)},think={get_field=function() return 0 end},tg=at(0,0,5)} """)
ask = lambda k, v: R.eval("H['%s'](%d)" % (k, v))
check("on the host: the game's own answers stay", ask("Base.hasTarget", 0) == 0)
R.execute("A.pick.Em8100=them A.forced[7]=true")
check("on the joiner: he has a target, in front, below the walkway", ask("Base.hasTarget", 0) == 1 and ask("IsTargetFront.condition", 0) == 1 and ask("IsAttackDirection.condition", 0) == 1 and ask("Em8100ActionController.isTargetBeam", 1) == 0 and ask("IsAttackBeam.condition", 0) == 1)
R.execute("them.tg=at(0,6,-5) them.ang=nil")
check("behind him and up on the walkway: no swing to the front", ask("IsTargetFront.condition", 1) == 0 and ask("IsAttackDirection.condition", 1) == 0 and ask("Em8100ActionController.isTargetBeam", 0) == 1 and R.eval("A.mj.n.errors") == 0, R.eval("A.mj.last_error"))
check("no errors", all(g.eval("CFG.mjack.n.failed") == 0 for g in (h, j, n)), h.eval("CFG.mjack.last_error"))
raise SystemExit(bad)
