# a level state machine file: fsm.py ENTRY...  every state with its real name, what it does, and where it goes on what condition.
# "(start)" marks the state the machine begins in. Names are the game's own; for an unnamed state ("new state 6D3CD45A") the form
# the mod's script and the reports use is printed behind it (newstate6D3CD45A: GS.state takes everything but letters, digits and _ out).
#
# (13.54, 23 Dec) This file used to FIND the state records by scanning for the end of the record before them, so the first record was never found: every
# machine lacked one state, and a transition to it was printed as "-> root". It is mostly the start state (the one that waits). Now the file is read by its layout
# (tree() below): all 1589 machines of the game are read to their last byte, the count in the file agrees, and every transition ends in a known state.
from rsz import *
import sys
def seen_as(n): return re.sub(r'[^A-Za-z0-9_]','',n) # what GS.state gives for this name (lua/re7mp.lua)
def strings(b):
    so=Q(b,0x14+8*7); n=U(b,so); return n,b[so+4:so+4+2*n].decode('utf-16le')
def tree(b):
    # 0x64: how many states, then the root record. A record: id, 0, 0, actions, that many (action id, a byte), kind, first state, entry rows, that many
    # (state, 0, condition, 0, 0, 0), name offset, children, the children themselves (a state can hold a machine of its own)
    b=bytes(b); n,S=strings(b); out=[]
    def rec(p,parent):
        h,_,_,c=struct.unpack_from('<4I',b,p); p+=16; assert c<200,'actions'
        a=[U(b,p+5*j) for j in range(c)]; p+=5*c
        k,first,ne=struct.unpack_from('<3I',b,p); p+=12; assert ne<50,'entry rows'
        en=[(U(b,p+24*j),U(b,p+24*j+8)) for j in range(ne)]; p+=24*ne
        o,ch=struct.unpack_from('<2I',b,p); p+=8; assert ch<500 and o<n and (o==0 or S[o-1]=='\0'),'name'
        out.append(dict(id=h,name=S[o:].split('\0')[0],acts=a,first=first if ch else None,entry=en,parent=parent,kids=ch))
        for _ in range(ch): p=rec(p,h)
        return p
    end=rec(0x68,None); assert len(out)==U(b,0x64),'count'; assert (end+15)//16*16==Q(b,0x14),'end'
    return out
def trans(b):
    # one group per machine: whose it is, its states twice counted, their ids, then the rows (from, 0, to, 0, condition, 0, 0, 0)
    q=Q(b,0x1c); g=U(b,q); q+=4; out=[]
    for _ in range(g):
        a=U(b,q+8); q+=16+8*a; m=U(b,q); q+=4
        for j in range(m): v=struct.unpack_from('<8I',b,q+32*j); out.append((v[0],v[2],v[4]))
        q+=32*m
    assert 0<=Q(b,0x24)-q<16,'transitions'
    return out
def parse(i):
    # what rawfsm.py, mach.py and check_states.py use: actions' reader, action id -> object, condition id -> name, state id -> (name, action ids), transitions, words
    b=bytes(D[i]); H=[Q(b,0x14+8*k) for k in range(10)]; n,S=strings(b); st=lambda o:S[o:].split('\0')[0] if o<n else f'#{o}'
    r=R(b,H[0]); act={}
    for o in r.obj:
        x=r.inst[o] if o<len(r.inst) else None
        if x: act[dict(x[1]).get('_id')]=o
    cond={}
    for k in range(U(b,H[2])): v=struct.unpack_from('<II',b,H[2]+4+32*k); cond[v[0]]=st(v[1])
    t=tree(b); nodes={x['id']:(x['name'],x['acts']) for x in t[1:]}
    r.tree=t; r.starts=[x['first'] for x in t if x['first'] in nodes]
    return r,act,cond,nodes,trans(b),[U(b,q) for q in range(H[1],H[2]-3,4)]
def show(i):
    r,act,cond,nodes,tr,w=parse(i); par={x['id']:x['parent'] for x in r.tree}
    print(f'== FSM {i}', r.err or '')
    nm=lambda h:nodes[h][0] if h in nodes else hex(h)+' (no such state)'
    for h,(n,a) in nodes.items():
        s=seen_as(n); up=nodes.get(par[h])
        print(' ['+n+']'+('' if s==n else ' = '+s)+(' (start)' if h in r.starts else '')+(' inside ['+up[0]+']' if up else ''))
        for x in a: print('    ',re.sub(r'_(en|b|id|c)=[^,}]*(, )?','',str(r.show(act[x]))) if x in act else 'act '+hex(x))
        for f,t,c in tr:
            if f==h: print('      ->',nm(t),' if ',cond.get(c,hex(c)).replace('via.fsm.',''))
if __name__=='__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    for a in sys.argv[1:]: show(int(a))
