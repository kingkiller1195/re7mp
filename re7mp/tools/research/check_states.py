# Checks the machine names and state names that lua/re7mp.lua gives by hand (GS.RUN_ON, GS.VIA ..., the CFG tables) against the game's level files.
#   py -3.15 check_states.py index      once: builds fsmmap.pkl (which object has which machine file) next to lev.pkl; needs the installed game
#   py -3.12 check_states.py [REGEX]    one line per row (only rows whose table or name matches REGEX); -v also shows each machine and what is jumped over
#   py -3.12 check_states.py show NAME  every machine on objects of that name (a Python regular expression), state by state
# RE7_INDEX = the folder with lev.pkl, types.pkl, par.pkl (else pakread/). Read only: neither the game nor the script is changed. Never commit the .pkl files.
# (13.54, 23 Dec) Made after 13.38's phone rule turned out to have named an object without a machine, and set a state that does the opposite of what was wanted. What a line says:
#   ok                    the object is in the level, has a machine, and the machine has every state the row names
#   no such object        no scene or prefab has an object of that name
#   object has no machine the object is there, but no via.fsm.Fsm is on it (often a child has it)
#   no such state         "not everywhere" when some of the machines found have it and others do not
#   sets an end state     the state that is set has no way out; what it does itself is written behind it ("does nothing": the work was in the states before it)
#   two of that name      the machine has two states of the name that is set: which one the game takes is not known
#   never reached         "done" (left alone) names the state the machine STARTS in, or an earlier row catches the same objects
#   cannot tell           no file to read it from (an actor's .motfsm, an object made while the game runs)
#   py -3.12 check_states.py steps      the scripts that are followed step by step: work that is over before the look (every 0.05 s) can see it. "A -> C" is told then, and what B
#                                       does is lost in the other game (GS.VIA and GS.VIA_STEP are the cure). In the reports of 23 Dec 57 of 173 told steps had passed over a state.
# "jumped over" (-v): what lies between the state mine waits in and the state it is put in. That work is not done here: read it, it is the usual way such a row does harm.
import sys,os,re,struct,pickle,collections
HERE=os.path.dirname(os.path.abspath(__file__)); PAK=os.path.join(HERE,'pakread'); LUA=os.path.join(HERE,'..','..','lua','re7mp.lua')
sys.path.insert(0,PAK); os.chdir(os.environ.get('RE7_INDEX') or PAK); sys.stdout.reconfigure(encoding='utf-8')
import fsm
from fsm import D,U,Q,T,seen_as
FSM=next(h for h,(n,f) in T.items() if n=='via.fsm.Fsm')

# ---- the level files: every object, and the machine file on it
def objects():
    from bisect import bisect_right
    from gomap import scan
    rx=re.compile(rb'(?:[\x20-\x7e]\x00){5,}'); out=[]; links=set()
    for i,b in D.items():
        b=bytes(b); kind=b[:4]
        if kind not in(b'SCN\0',b'PFB\0'): continue
        for m in rx.finditer(b):
            t=m.group().decode('utf-16le')
            if t.endswith(('.scn','.pfb')): links.add(t)
        n=U(b,4); at,step=(64+16,32) if kind==b'SCN\0' else (0x38,12)
        g=sorted(struct.unpack_from('<iii',b,at+step*k) for k in range(n)); _,names=scan(b)
        if len(g)!=len(names): names=[x for x in names if re.fullmatch(r'[ -~\u3000-\u9fff]{2,}',x[1])] # (3 files: a stray byte that looks like a name)
        if len(g)!=len(names): print('left out:',i,len(g),'objects,',len(names),'names'); continue # (1 file, a test scene)
        if not g: continue
        base=b.index(b'RSZ\0'); io=Q(b,base+24); obj=lambda a:U(b,base+48+4*a); typ=lambda a:U(b,base+io+8*obj(a))
        off=[x[0] for x in names]; nm={a:x[1] for (a,p,c),x in zip(g,names)}; files=collections.defaultdict(list)
        for m in rx.finditer(b,base):
            if m.group().endswith(b'.\0f\0s\0m\0'): files[bisect_right(off,m.start())-1].append(m.group().decode('utf-16le'))
        for k,(a,p,c) in enumerate(g):
            has=sum(typ(x)==FSM for x in range(a+1,a+1+c)); f=files.get(k,[]); assert len(f)<=has<=1,(i,nm[a])
            out.append((i,nm[a],nm.get(p),has,f[0] if f else None))
    return out,links
def index():
    from path import find # (needs compression.zstd: py -3.15)
    o,links=objects(); m={}
    for f in {x[4] for x in o if x[4]}: r=find(f); m[f]=r and r[0]
    where={}
    for l in links:
        r=find(l)
        if r: where[r[0]]=l
    pickle.dump((o,m,where),open('fsmmap.pkl','wb')); print(len(o),'objects,',sum(x[3] for x in o),'machines,',len(m),'machine files,',sum(v is None for v in m.values()),'not found,',len(where),'scene names')

# ---- one machine file
class Machine:
    def __init__(s,i):
        s.i=i; s.r,s.act,cond,s.nodes,s.tr,_=fsm.parse(i); s.start=s.r.starts[0] if s.r.starts else None
        s.cond={k:v.replace('via.fsm.Condition','') for k,v in cond.items()}
        s.name={h:seen_as(n) for h,(n,a) in s.nodes.items()}; s.ids=collections.defaultdict(list)
        for h,n in s.name.items(): s.ids[n].append(h)
    def has(s,st): return isinstance(st,str) and seen_as(st) in s.ids # (13.211: a row's set can be a table, one step for each of theirs)
    def settable(s,st): # GS.full + setCurrentState: "newstateF17B18DE" is turned into the real name, anything else must be the real name
        m=re.fullmatch('newstate([0-9A-Fa-f]+)',st); real={n for n,a in s.nodes.values()}
        return any(x in real for x in (['new state '+m[1],'new state '+m[1].upper()] if m else [st]))
    def out(s,h): return [t for f,t,c in s.tr if f==h]
    def end(s,st): return all(not s.out(h) for h in s.ids[seen_as(st)])
    def does(s,h): return [short(s.r.inst[s.act[a]][0]) if a in s.act and s.r.inst[s.act[a]] else '?' for a in s.nodes[h][1]]
    def number_of(s,st): # a state's NUMBER written as if it were its name
        m=re.fullmatch('newstate([0-9A-Fa-f]+)',st); h=m and int(m[1],16); return s.name.get(h) if h else None
    def over(s,frm,to): # the shortest way from the waiting state(s) to the one that is set: what is jumped over
        prev={h:None for f in frm for h in s.ids.get(seen_as(f),[])}; q=list(prev); goal=set(s.ids.get(seen_as(to),[]))
        if set(q)&goal: return []
        while q:
            h=q.pop(0)
            for t in s.out(h):
                if t in prev: continue
                prev[t]=h
                if t in goal:
                    way=[]; h2=h
                    while prev[h2] is not None: way.append(h2); h2=prev[h2]
                    return way[::-1]
                q.append(t)
        return None
def short(t): return t.replace('app.fsm.','').replace('via.fsm.action.','').replace('app.','')
CACHE={}
def machine(i):
    if i not in CACHE: CACHE[i]=Machine(i)
    return CACHE[i]

# ---- the script's tables, read as Lua (lupa), each entry with its line
def skip(s,p): # past a string or a comment
    if s.startswith('--',p): e=s.find('\n',p); return len(s) if e<0 else e
    if s[p] in '"\'':
        q=s[p]; p+=1
        while s[p]!=q: p+=2 if s[p]=='\\' else 1
        return p+1
    return None
def close(s,p): # s[p] is '{': the index after its '}'
    d=0
    while True:
        e=skip(s,p)
        if e is not None: p=e; continue
        d+={'{':1,'}':-1}.get(s[p],0); p+=1
        if d==0: return p
def entries(s,p,e): # the entries of a table, (start, end) each
    p+=1; a=p; d=0; out=[]; code=False
    while p<e-1:
        q=skip(s,p)
        if q is not None:
            if s[p]!='-' and not code: a,code=p,True
            p=q; continue
        c=s[p]
        if not code and not c.isspace() and c!=',': a,code=p,True
        d+={'{':1,'(':1,'}':-1,')':-1}.get(c,0)
        if c==',' and d==0 and code: out.append((a,p)); code=False
        p+=1
    if code: out.append((a,e-1))
    return out
class Script:
    def __init__(s):
        import lupa
        s.t=open(LUA,encoding='utf-8').read(); s.lua=lupa.LuaRuntime(unpack_returned_tuples=True); s.match=s.lua.eval('function(n,p) return n:match(p)~=nil end')
        s.lua.execute('local m={} m.__index=function() return setmetatable({},m) end m.__call=function() return nil end CFG=setmetatable({},m) GS=CFG')
    def line(s,p): return s.t.count('\n',0,p)+1
    def py(s,v):
        import lupa
        if lupa.lua_type(v)!='table': return v
        k=list(v.keys()); return [s.py(v[x]) for x in k] if k and k==list(range(1,len(k)+1)) else {x:s.py(v[x]) for x in k}
    def value(s,name): # NAME = {...} -> (line, value)
        m=re.search(r'(?m)^[ \t]*'+re.escape(name)+r' = \{',s.t)
        if not m: sys.exit(name+' is not in the script any more: correct check_states.py')
        a=m.end()-1; e=close(s.t,a); return a,e,s.line(a),s.py(s.lua.eval(s.t[a:e]))
    def rows(s,name): # -> [(line, entry)] of a list, [(line, (key, value))] of a table with names
        a,e,_,_=s.value(name)
        for x,y in entries(s.t,a,e):
            v=s.py(s.lua.eval('{'+s.t[x:y]+'}')); yield s.line(x),(v[0] if isinstance(v,list) else next(iter(v.items())) if isinstance(v,dict) and v else v)
    def where(s,text): # the line of a name used in the code (not in a comment); None: gone
        for m in re.finditer(re.escape(text),s.t):
            l=s.t.rfind('\n',0,m.start())+1
            if '--' not in s.t[l:m.start()]: return s.line(m.start())
        return None
keys=lambda v:[] if v is None else [v] if isinstance(v,str) else list(v) if isinstance(v,(dict,list)) else []

def collect(S): # what has to be true: dicts of table, line, pat (Lua pattern) or name, need (states), waits (where mine stands), sets
    R=[]
    def add(table,line,**k): R.append(dict(table=table,line=line,**k))
    for l,u in S.rows('GS.RUN_ON'):
        st=[x for k in('from','enter','out_of','only','done','wait','tv_states') for x in keys(u.get(k))]; sets=list(u['set'].values()) if isinstance(u['set'],dict) else [u['set']]
        w=keys(u.get('only')) or ([u['from']] if u.get('from') else [])+([u['wait']] if u.get('wait') else [])
        add('GS.RUN_ON',l,pat=u['pat'],need=list(dict.fromkeys(st)),waits=w,sets=sets,done=keys(u.get('done')) if u.get('enter') is not None else [],order=len(R))
        for k in('spend','stand_in'):
            if isinstance(u.get(k),str): add('GS.RUN_ON.'+k,l,name=u[k],object_only=True)
    for l,v in S.rows('GS.VIA'): add('GS.VIA',l,part=v[0],sets=[v[1]])
    for l,v in S.rows('GS.VIA_STEP'): add('GS.VIA_STEP',l,part=v[0],need=[v[1]],sets=[v[2]])
    for l,(k,v) in S.rows('GS.VIA_STATE'): add('GS.VIA_STATE',l,with_state=[k,'EndCheck',v],need=[k],sets=[v])
    for l,u in S.rows('GS.MEND'): add('GS.MEND',l,name=u['name'],waits=[u['from']],need=[u['from']],sets=[u['set']])
    for t in('GS.TRIGGERS','GS.JACK_FOLLOW','GS.ALWAYS'):
        for l,p in S.rows(t): add(t,l,pat=p,many=True)
    for l,(k,v) in S.rows('GS.OWN_STEPS'): add('GS.OWN_STEPS',l,name=k,need=list(v))
    for l,(k,v) in S.rows('GS.UNNAMED_OK'): add('GS.UNNAMED_OK',l,name=k,need=['newstate'+x for x in v.split()],unnamed=True)
    G=S.value('CFG.gsync'); g=G[3]
    for n in g['NAMES']+[g['MIA']]: add('CFG.gsync.NAMES',S.where('"'+n+'"'),name=n)
    for n in g['SKIP_NAMES']: add('CFG.gsync.SKIP_NAMES',S.where('"'+n+'"'),name=n)
    for n,v in g['UP_TO'].items(): add('CFG.gsync.UP_TO',S.where('"'+n+'"'),name=n,need=list(v))
    a,e,_,p=S.value('CFG.phring')
    for n,c in p['CALLS'].items():
        l=S.where('["'+n+'"]'); add('CFG.phring.CALLS',l,name=n,need=[p['OPEN']]); add('CFG.phring.CALLS.phone',l,name=c['phone'],object_only=True)
        if c.get('ring'): add('CFG.phring.CALLS.ring',l,name=c['ring'],need=keys(c.get('from')),waits=keys(c.get('from')),sets=keys(c.get('step')))
        for x in keys(c.get('spend')): add('CFG.phring.CALLS.spend',l,name=x,object_only=True)
    for x in list(p['RING'])+list(p['IDLE']): add('CFG.phring.RING/IDLE',S.line(a)+2,pat=r'^sm%d+_Phone%d+%a_AnswerPhone',need=[x],any=True)
    _,_,l,k=S.value('CFG.cakefire')
    for n,part in k['PART'].items(): add('CFG.cakefire.PART',l+1,name=n,need={'blow':['State00','StateEnd'],'cake':list(k['SOON'])+['BombEnd']}.get(part,[]))
    _,_,l,k=S.value('CFG.sharedkey')
    for x in [y for y in k['LOCKS'] if y.get('hatch') or y.get('reader') or y.get('door')]: add('CFG.sharedkey.LOCKS',S.where('"'+(x.get('hatch') or x.get('reader') or x['door'])+'"'),name=x.get('hatch') or x.get('reader') or x['door'],**(dict(need=['StartState'],waits=['StartState'],sets=['SelectSuccess']) if x.get('hatch') else dict(object_only=True)))
    _,_,l,k=S.value('CFG.pc')
    add('CFG.pc.CLICK/DONE',l,name='c04e70_00_pl2000',need=list(k['DONE']),sets=list(k['CLICK'].values()),motion=True)
    _,_,l,k=S.value('CFG.flash')
    for n in [k['START'],k['NORMAL']]+list(k['LOOPS'].values()): add('CFG.flash',S.where('"'+n+'"'),name=n,object_only=True)
    _,_,l,k=S.value('CFG.statue'); add('CFG.statue.KINDS',l,name=k['NAME'],need=list(k['KINDS']))
    # names written into the code itself: (a name to find the line by, object, states it is compared with, state it is put in)
    for text,name,waits,need,sets in CODE:
        l=S.where(text)
        if not l: add('code (gone from the script: '+text+')',0,name=name,object_only=True); continue
        add('code',l,**({'pat':name} if name.startswith('^') else {'name':name}),need=waits+need,waits=waits,sets=sets)
    return R
CODE=[('"Fsm_Ch4BeforeEvent"','Fsm_Ch4BeforeEvent',['BeforeEvent_State'],[],['EventState']),
    ('"sm9233_KeyboardMoniter01A_Event"','sm9233_KeyboardMoniter01A_Event',[],['EndMovie','EventEnd'],[]),
    ('"sm2270_FuseBox04A_Open"','sm2272_PicturePuzzle01A_Puzzle',[],['newstate4C72E8D6'],[]),
    ('RINGER = "900_EngineRoomEvelineActive_BGM"','900_EngineRoomEvelineActive_BGM',[],['newstate9629A6CD'],[]),
    ('"200_TableChange"','200_TableChange',[],[],['AdvancedEnd']),
    ('"Em6260_Andre"','Em6260',[],[],['Start','EventStart']),
    ('"_Corpse_Appear$"','^%d+_Corpse_Appear$',['CheckState'],['StateEnd'],['StateEnd']),
    ('"ThinkState")','^WithBugEvent',[],['EventStart'],['ThinkState']),
    ('"sm1790_Fsm_ItemGet"','sm1790_Fsm_ItemGet',[],[],['EndState']),
    ('"newstate9748F380"','sm2111_LadyPanel_BalloonSetGimmick',['InteractEvent_BalloonSet'],['newstate9748F380'],['StateCheck_Get_Quillpen']),
    ('st == "NotOpenInteract"','sm1750_MoldedTray01A_ItemTray',['NotOpenInteract'],['OpenInteract','OpenEnd'],['Open']),
    ('st == "WireHit"','sm1812_TrapBomb_Bomb',[],['WireHit','Broken'],['Explosion']),
    ('"NumberInput"','sm1396_BedKingsize01A_Open',[],['NumberInput'],[]),
    ('"0_Event_MealScene_ADE_Event_Obj"','0_Event_MealScene_ADE_Event_Obj',[],['State00','State01'],[]),
    ('"800_SwitchOnGarageShutter"','800_SwitchOnGarageShutter',[],['newstate921DCBCA','AdvancedEnd'],[]),
    ('"_SeKnockDoor_BathRoom$"','^%d+_SeKnockDoor_BathRoom$',['state02'],[],['StateEnd'])]

# ---- the check
class Level:
    def __init__(s):
        if not os.path.exists('fsmmap.pkl'): sys.exit('no fsmmap.pkl here: run "py -3.15 check_states.py index" first')
        o,s.file,s.where=pickle.load(open('fsmmap.pkl','rb')); s.by=collections.defaultdict(list)
        for i,n,p,has,f in o:
            if n: s.by[n].append((i,p,has,f))
        s.states=collections.defaultdict(set)
        for n,l in s.by.items():
            for i,p,has,f in l:
                if f:
                    for st in machine(s.file[f]).ids: s.states[st].add(n)
    def scene(s,i): return s.where.get(i,str(i)).split('/')[-1].replace('.scn','').replace('.pfb','(prefab)')
def check(S,L,r):
    if r.get('name'): names=[r['name']] if r['name'] in L.by else []
    elif r.get('pat'): names=[n for n in L.by if S.match(n,r['pat'])]
    elif r.get('part'): names=[n for n in L.by if r['part'] in n]
    else: names=sorted(set.intersection(*(L.states.get(x,set()) for x in r['with_state'])))
    if r.get('motion'): return 'cannot tell',"a cutscene actor's own machine (.motfsm) is not in lev.pkl",names,{}
    if not names: return 'no such object','',[],{}
    ms=collections.defaultdict(list); bare=[]
    for n in names:
        for i,p,has,f in L.by[n]:
            if f: ms[L.file[f]].append((n,i,p))
            else: bare.append((n,i,p))
    if r.get('object_only'): return 'ok',f'{sum(len(L.by[n]) for n in names)} object(s)'+(', with a machine' if ms else ''),names,ms
    if not ms: return 'object has no machine','',names,ms
    bad=[]; notes=[]; ends=[]; twice=[]; dead=[]
    sets=r.get('sets') or []
    for st in list(dict.fromkeys((r.get('need') or [])+sets)):
        lack=[m for m in ms if not (machine(m).settable(st) if st in sets else machine(m).has(st))]
        if r.get('any') and len(lack)<len(ms): continue
        if lack:
            num={machine(m).number_of(st) for m in lack}-{None}
            who='' if len(lack)==len(ms) else ' (not on '+', '.join(sorted({n for m in lack for n,_,_ in ms[m]})[:6])+')'
            bad.append(st+who+(f' (it is the NUMBER of {"/".join(num)})' if num else ''))
        for m in ms:
            if len(machine(m).ids.get(seen_as(st),[]))>1: (twice if st in sets else notes).append(f'{st} is there {len(machine(m).ids[seen_as(st)])} times')
    for st in sets:
        for m in ms:
            M=machine(m)
            if M.has(st) and M.end(st):
                w=sorted({x for h in M.ids[seen_as(st)] for x in M.does(h)}); ends.append(f'{st}: '+('does '+', '.join(w) if w else 'does nothing'))
    if bare: notes.append(f'{len(bare)} of {len(bare)+sum(map(len,ms.values()))} objects have no machine: '+', '.join(sorted({n for n,_,_ in bare})[:5]))
    n=len({x[0] for v in ms.values() for x in v}); notes.insert(0,f'{n} name(s), {len(ms)} machine file(s)')
    for m in ms:
        M=machine(m); s0=M.name.get(M.start)
        if s0 in [seen_as(x) for x in r.get('done') or []]: dead.append(f'{s0} is in "done", and it is also the state the machine starts in')
    if r.get('earlier') and all(any(S.match(n,p) for p in r['earlier']) for ns in ms.values() for n,_,_ in ns): dead.append('an earlier row catches the same objects')
    if bad: whole=any('(not on' not in x for x in bad); return 'no such state' if whole else 'no such state (not everywhere)','; '.join(bad+list(dict.fromkeys(notes))),names,ms
    if dead: return 'never reached','; '.join(dict.fromkeys(dead+twice+notes)),names,ms
    if twice: return 'two of that name','; '.join(dict.fromkeys(twice+notes)),names,ms
    if ends: return 'sets an end state','; '.join(list(dict.fromkeys(ends))+list(dict.fromkeys(notes))),names,ms
    return 'ok','; '.join(dict.fromkeys(notes)),names,ms
def detail(L,r,ms):
    for m,l in ms.items():
        M=machine(m); print(f'      file {m}: '+'; '.join(sorted({f'{n} (under {p}, {L.scene(i)})' for n,i,p in l})[:4])+(f' and {len(l)-4} more' if len(l)>4 else ''))
        for st in r.get('sets') or []:
            waits=[w for w in (r.get('waits') or []) if M.has(w)] or ([M.name[M.start]] if M.start else [])
            if not M.has(st) or not waits: continue
            o=M.over(waits,st)
            print(f'        {"/".join(waits)} => {st}: '+('no way from there' if o is None else 'nothing jumped over' if not o else 'jumped over: '+' ; '.join(M.name[h]+'('+', '.join(M.does(h))+')' for h in o)))
def show(L,rx):
    done=set()
    for n in sorted(L.by):
        if not re.search(rx,n): continue
        for i,p,has,f in L.by[n]:
            print(f'## {n}  under {p}  in {L.scene(i)} ({i})  '+(f if f else 'a machine without a file' if has else 'NO MACHINE'))
            if f and L.file[f] not in done:
                done.add(L.file[f]); M=machine(L.file[f])
                for h,nm in M.name.items(): print(f'     {"*" if h==M.start else " "} {nm}: {", ".join(M.does(h)) or "-"}  => '+', '.join(M.name.get(t,hex(t))+('' if M.cond.get(c)=='NodeWorkEnd' else f' [{M.cond.get(c)}]') for f_,t,c in M.tr if f_==h))
# actions that are over in the frame they begin (read off the reports: these states are the ones the looks missed)
QUICK=set('''ActivateObject CollidersEnable PartsEnable SetBool FsmStateSet SetLightEnable LightEnableControl SystemSet SetStateSoundObject StopPlayContainer TimeLineStop StopEffect StartEffect
    ChangeDamageGUI SwitchCandleSate setGenomeCodexMode Em3000ThinkState Em3100ThinkState Em3000ThinkOrder Em5540ThinkOrder SetDoorState EnemyGenerate ItemReduce DisablePauseControl HandLightPower
    InteractParamSet InteractPause ItemMoveInventory2ItemBox SetDrawGameObject SetMotionDestructAfter SetMansionAI EndEvent SetPosition MapExObject InGameContentAction DrawObjective'''.split())
def steps(S,L): # which machines are followed is asked of the script's own functions, lifted out of it
    S.lua.execute('CFG={} GS={}')
    for n in('CFG.gsync','GS.NEVER','GS.ONLY','GS.TRIGGERS','GS.JACK_FOLLOW','GS.JACK_FOLLOW_NOT','GS.ALWAYS','GS.RUN_ON','GS.UNNAMED_OK','GS.VIA','GS.VIA_STEP'):
        a,e,_,_=S.value(n); S.lua.execute(('GS=' if n=='CFG.gsync' else n+'=')+S.t[a:e])
    for n in('left_out','jack_follow','run_on','up_to_ok','wanted'):
        a=S.t.index('function GS.'+n+'('); S.lua.execute(S.t[a:S.t.index('\nend',a)+4])
    wanted=S.lua.eval('function(n,p,all) GS.ALL=all return GS.wanted(n,p) and GS.run_on(n)==nil end'); done=set(); k=collections.Counter()
    may=S.lua.eval('function(n,to) local h=to:match("^newstate(%x+)$") return not h or (" "..(GS.UNNAMED_OK[n] or "").." "):find(" "..h.." ",1,true)~=nil end')
    cured=S.lua.eval('function(n,to) for _,v in ipairs(GS.VIA) do if to:match("End$") and n:find(v[1],1,true) then return true end end for _,v in ipairs(GS.VIA_STEP) do if v[2]==to and n:find(v[1],1,true) then return true end end return false end')
    for n in sorted(L.by):
        for i,p,has,f in L.by[n]:
            if not f or (n,f) in done: continue
            always=wanted(n,p or '-',False)
            if not always and not wanted(n,p or '-',True): continue
            done.add((n,f)); M=machine(L.file[f]); quick=lambda h: all(x in QUICK for x in M.does(h))
            for h in M.nodes:
                if quick(h) and M.out(h) and h!=M.start: continue
                for x in M.out(h):
                    way=[]
                    while quick(x) and M.out(x) and x not in way: way.append(x); x=M.out(x)[0]
                    way=[y for y in way if M.does(y)]
                    if not way or not may(n,M.name[x]): continue # (an unnamed step that is not listed is never set: nothing is lost, mine does it itself)
                    ok=cured(n,M.name[x]); k['cured' if ok else 'always' if always else 'force']+=1
                    print(('has a row  ' if ok else 'always     ' if always else 'force only ')+f'{n} ({L.scene(i)}): told {M.name[h]} -> {M.name[x]}, lost: '+' ; '.join(M.name[y]+'('+', '.join(M.does(y))+')' for y in way))
    print('\n'+', '.join(f'{a}: {b}' for a,b in k.items()),'("force only": with Force gimmicks ticked)')
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x!='-v']
    if a[:1]==['index']: index(); sys.exit()
    L=Level()
    if a[:1]==['show']: show(L,a[1]); sys.exit()
    S=Script(); c=collections.Counter()
    if a[:1]==['steps']: steps(S,L); sys.exit()
    rows=collect(S); before=[]
    for r in rows:
        if r['table']=='GS.RUN_ON': r['earlier']=list(before); before.append(r['pat'])
    for r in rows:
        who=r.get('name') or r.get('pat') or ('*'+r['part']+'*' if r.get('part') else 'any machine with '+'+'.join(r['with_state']))
        if a and not re.search(a[0],r['table']+' '+who): continue
        v,t,names,ms=check(S,L,r); c[v]+=1; print(f'{r["line"]}: {r["table"]} {who}: {v}'+(' - '+t if t else ''))
        if '-v' in sys.argv: detail(L,r,ms)
    print('\n'+', '.join(f'{k}: {n}' for k,n in c.most_common()),'of',sum(c.values()))
