import struct,pickle,uuid,re
T=pickle.load(open('types.pkl','rb')); D=pickle.load(open('lev.pkl','rb'))
U=lambda b,o:struct.unpack_from('<I',b,o)[0]; Q=lambda b,o:struct.unpack_from('<Q',b,o)[0]
PA=pickle.load(open('par.pkl','rb'))
def isa(n,b):
    while n:
        if n==b: return True
        n=PA.get(n)
PRE={'via.fsm.Action':[('_en','Bool',1,1,False,''),('_b','Bool',1,1,False,''),('_id','U32',4,4,False,''),('_c','Bool',1,1,False,'')],'via.fsm.Condition':[]}
for _h,(_n,_f) in list(T.items()):
    for _b,_p in PRE.items():
        if isa(_n,_b): T[_h]=(_n,_p+_f)
EX={'via.fsm.action.SetBool':[('Variable','String',4,4,False,''),('Guid','Guid',16,8,False,''),('Val','U32',4,4,False,''),('ActEnd','Bool',1,1,False,'')],
'app.fsm.SetStateSoundObject':[('g','U32',4,4,False,''),('s','U32',4,4,False,'')],'via.fsm.action.SetDrawGameObject':[('x%d'%q,'U32',4,4,False,'') for q in range(5)]}
for _h,(_n,_f) in list(T.items()):
    if _n in EX: T[_h]=(_n,_f+EX[_n])
class R:
    def __init__(s,b,base):
        s.b=b; s.base=base; assert b[base:base+4]==b'RSZ\0',hex(base)
        oc,ic=U(b,base+8),U(b,base+12); io,do=Q(b,base+24),Q(b,base+32)
        s.obj=[U(b,base+48+4*i) for i in range(oc)]; s.inst=[None]*ic; s.err=None
        p=base+do
        for i in range(1,ic):
            h=U(b,base+io+8*i); t=T.get(h)
            if not t: s.err=f'type {h:x} at {i}'; break
            try: p,v=s.read(t[1],p)
            except Exception as e: s.err=f'{t[0]} {e}'; break
            s.inst[i]=(t[0],v)
        s.end=p
    def al(s,p,a): q=p-0; return (q+a-1)//a*a
    def one(s,c,sz,a,p):
        b=s.b
        if c in('String','Resource'):
            p=s.al(p,4); n=U(b,p); p+=4; assert n<4000; return p+2*n,b[p:p+2*n].decode('utf-16le').rstrip('\0')
        p=s.al(p,a if c not in('Object','UserData') else 4)
        if c in('Object','UserData'): return p+4,('@',U(b,p))
        r=b[p:p+sz]
        if c=='Bool': v=bool(r[0])
        elif c=='F32': v=round(struct.unpack('<f',r)[0],3)
        elif c in('S32','S8','S16','S64','Enum'): v=int.from_bytes(r,'little',signed=True)
        elif c in('U32','U8','U16','U64'): v=int.from_bytes(r,'little')
        elif c in('Guid','GameObjectRef'): v=str(uuid.UUID(bytes_le=bytes(r)))
        elif sz%4==0 and (c.startswith(('Vec','Float','Quat','Range','Position','Mat'))): v=[round(x,3) for x in struct.unpack('<%df'%(sz//4),r)]
        else: v=r.hex()
        return p+sz,v
    def read(s,fs,p):
        o=[]
        for nm,c,sz,a,arr,ty in fs:
            if arr:
                p=s.al(p,4); n=U(s.b,p); p+=4; assert n<20000,(nm,n); l=[]
                for _ in range(n): p,v=s.one(c,sz,a,p); l.append(v)
                o.append((nm,l))
            else: p,v=s.one(c,sz,a,p); o.append((nm,v))
        return p,o
    def show(s,i,depth=0,brief=True):
        if i==0 or i>=len(s.inst) or not s.inst[i]: return None if i==0 else f'?{i}'
        n,fs=s.inst[i]; out=[]
        for k,v in fs:
            def f(v):
                if isinstance(v,tuple): return s.show(v[1],depth+1) if depth<7 else '..'
                return v
            w=[f(x) for x in v] if isinstance(v,list) and v and isinstance(v[0],tuple) else f(v)
            if brief and w is not False and w in (None,'',0,[],'None','00000000-0000-0000-0000-000000000000'): continue
            out.append(f'{k}={w}')
        out=[o for o in out if not o.startswith(('Group=','ChildGroup=5','GrandChildGroup=5'))]
        if brief and not out and depth: return None
        return n.replace('app.','')+'{'+', '.join(map(str,out))+'}'
def fsm(i,b=None):
    b=b or D[i]; H=[Q(b,0x14+8*k) for k in range(10)]
    rs=[R(b,H[k]) for k in (0,3,4,5)]
    so=H[7]; n=U(b,so); S=b[so+4:so+4+2*n].decode('utf-16le')
    st=lambda o:S[o:].split('\0')[0]
    # id -> object idx
    p=H[9]; c=U(b,p); ids={}
    for k in range(c): h,e,x=struct.unpack_from('<III',b,p+4+12*k); ids[h]=x
    # state names: scan node records (nameoffset,0,id) unaligned
    nodes={}; 
    tr=H[1]; nst=U(b,tr); p=tr+4
    trans=[]; allid=set()
    raw=[U(b,q) for q in range(H[1],H[2]-3,4)]
    for k in range(0x64,H[0]-12):
        o,_,h=struct.unpack_from('<III',b,k)
        if _==0 and o<n and h>0xffff and (o==0 or S[o-1]=='\0') and h not in nodes: 
            cnt=b[k+12:k+24]; nodes[h]=(st(o),k)
    return dict(b=b,H=H,rs=rs,ids=ids,nodes=nodes,raw=raw,S=S,st=st)
