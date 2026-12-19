"""(12.178) chainsaw Jack: the joiner's hits, both games in one test without the game.  py -3.12 tools/lua_jack_hits.py"""
import lupa.lua54 as lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
a = src.index("\nCFG.jackdo = {"); b = src.index("\n-- (12.155, 17 Dec, the owner: \"Jacks eyes are not synced")
body = src[a:b]
MOCK = r'''
T=100 sent={} log={} CFG={mold={items=function() return {} end}} tracer={crumb=function() end}
os.clock=function() return T end  say=function(t) log[#log+1]=t end peer_present=function() return true end net_on=function(m,f) rx=f end net_send=function(m,t) sent[#sent+1]=t end
PIECE=setmetatable({},{__index=function() return nil end})
function obj(f,c) return {f=f or {},c=c or {},get_field=function(s,k) return s.f[k] end,set_field=function(s,k,v) s.f[k]=v end,call=function(s,k,...) local h=s.c[k] if h==nil then error("no method "..k) end if type(h)=="function" then return h(s,...) end return h end} end
function list(t) return obj({},{get_Count=#t,get_Item=function(_,i) return t[i+1] end}) end
function unit(mask,max) return obj({health=max,healthMax=max,partsTypes=mask,isThisMoment=false},{currentHealthUnit=function() return obj({healthMax=max}) end}) end
L={unit(123,800),unit(1922,700),unit(4,600),unit(4095,1100),unit(2048,350)}
knee,dead,orders,mode=false,false,{},1
st=obj({},{get_CurrentMode=function() return mode end,get_ObjGetScissorsStart=function() return nil end,get_IsCountDamage=true,get_DamageCount=function() return dc or 0 end,set_DamageCount=function(_,v) dc=v end,get_DamageNumCount=function() return dn or 0 end,set_DamageNumCount=function(_,v) dn=v end,get_IsDead=false})
open,die=true,true
core=obj({},{get_IsEnableDamage=function() return open end,get_IsEnableDie=function() return die end,requestAction=function() end})
RES=obj({},{findResistParts=function(_,p,s) return ({[1]=2,[2]=0})[p] end})
ac=obj({enemyResistController=obj({units=list({obj({resistType=5}),obj({resistType=2,parts=list(L)})})}),CurrentResistParameter=RES,MyEm8000DamageDecider=obj({},{["getWeaponGroup(app.Collision.HitController.DamageInfo)"]=1}),
 ["<myCommandActionController>k__BackingField"]=obj({},{["requestCommandAction(app.ActionCode)"]=function(_,c) orders[#orders+1]=c.f.No.."/"..c.f.Type if takes then knee=true end end})},
 {get_Valid=true,get_IsKneeDownActionEm=function() return knee end,get_IsDead=false,get_IsDeadActionEm=function() return dead end,get_isForbidDamageReaction=false,get_Em8000ActionStatus=function() return st end,get_Em8010Core=function() return core end,
 ["requestDeadAction()"]=function() if dies then dead=true end end,
 ["applyResistParts(app.Collision.HitController.DamageInfo)"]=function(_,i) if broken then error("threw") end local r=i.f.Parts==1 and 2 or 0 for _,u in ipairs(L) do if (u.f.partsTypes>>r)&1==1 then u.f.health=u.f.health-i.f.Stun*0.65 end end end})
ValueType={new=function() return obj({}) end} sdk={find_type_definition=function() return nil end,get_managed_singleton=function() end}
enemy={hit={quiet_why=function() return quiet end},read_grab=function() return nil end,roots={}} state={role=ROLE}
'''
def game(role):
    R = lupa.LuaRuntime(); R.execute("ROLE='%s'" % role); R.execute(MOCK); R.execute(body)
    R.execute("J=CFG.jackdo J.host_ac=ac J.host_e={} J.mode_tick=function() end J.scissors=function() end J.hooked=true J.copy=function() return ac end")
    return R
def shoot(j, h, n, part=1, stun=100):
    for _ in range(n):
        j.execute("sent={} J.my_hit('Em8000_x',obj({Parts=%d,Side=0,Stun=%d}),T)" % (part, stun))
        for m in list(j.globals().sent.values()): h.globals().rx(m)
def tick(h, secs):
    for _ in range(int(secs * 10)): h.execute("T=T+0.1 J.update(T)")
def check(what, ok, extra=""):
    print(("ok    " if ok else "FAIL  ") + what, extra); global bad; bad += not ok
bad = 0
j, h = game("client"), game("host"); g = h.globals(); g.takes = True
shoot(j, h, 9); tick(h, 1); check("9 head hits of 65: still on his feet, head total 15", not g.knee and abs(g.L[3].f.health - 15) < 1, g.L[3].f.health)
check("the whole body total fell too, the legs did not", abs(g.L[4].f.health - 515) < 1 and g.L[2].f.health == 700)
shoot(j, h, 1); tick(h, 1); check("the 10th brings him down with one order 32/10, the head total is full again", g.knee and list(g.orders.values()) == ["32/10"] and g.L[3].f.health == 600, list(g.orders.values()))
g.L[3].f.health = 10; shoot(j, h, 1); tick(h, 1); check("on his knees: no second order", len(g.orders) == 1)
g.knee = False; g.mode = 3; g.quiet = "loading"; g.L[3].f.health = 10; shoot(j, h, 1); tick(h, 1); n = len(g.orders); g.quiet = None; tick(h, 1)
check("held while the game is not ready, then 32/4 with the scissors", n == 1 and list(g.orders.values())[-1] == "32/4")
g.knee = False; g.takes = False; g.L[3].f.health = 10; shoot(j, h, 1); tick(h, 6); check("an order he does not take is dropped after 4 s", h.eval("J.fall") is None and len(g.orders) <= 10, len(g.orders))
j.execute("broken=true"); g.L[3].f.health = 600; shoot(j, h, 2); check("the copy cannot say: worked out from the stun", abs(g.L[3].f.health - 470) < 1, g.L[3].f.health)
h.execute("hi=obj({Health=300}) J.bubble_hit(120)"); check("the bubble: counted for his get-up", g.dc == 120 and g.dn == 1)
g.die = False; check("he cannot die now: refused", h.eval("J.last_blow(hi,50)") is False and g.hi.f.Health == 300)
g.die = True; h.eval("J.last_blow(hi,50)"); tick(h, 4); check("his death did not start: 1 health back", g.hi.f.Health == 1)
h.execute("J.no_last=nil hi.f.Health=40"); g.dies = True; r = h.eval("J.last_blow(hi,40)"); tick(h, 4); check("the joiner's last blow ends him", r and g.dead and g.hi.f.Health == 0)
check("no errors inside", h.eval("J.n.tick_errors") is None and h.eval("J.no_fall") is None, h.eval("J.last_error"))
raise SystemExit(bad)
