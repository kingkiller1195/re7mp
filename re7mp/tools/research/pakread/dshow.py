# machines of a DLC's objects: dshow.py LEV REGEX   (steps with what they do, and where they go)
import sys,re,pickle; sys.path.insert(0,'.')
import rsz; rsz.D=pickle.load(open(sys.argv[1],'rb'))
import fsm,path,trigs; fsm.D=rsz.D; trigs.D=rsz.D
pak=re.search(r'(\d{6})',sys.argv[1])
rx=re.compile(sys.argv[2],re.I)
import struct as S
def dlcfind(n):
    f=open(f"C:/Program Files (x86)/Steam/steamapps/common/RESIDENT EVIL 7 biohazard/dlc/re_dlc_stm_{n}.pak",'rb'); h=f.read(16); c=S.unpack('<I',h[8:12])[0]; raw=f.read(48*c)
    L={S.unpack_from('<II',raw,48*i):i for i in range(c)}
    def find(p):
        for v in range(1,40):
            q=f'natives/stm/{p}.{v}'; a=(path.mm(q.lower().encode('utf-16le')),path.mm(q.upper().encode('utf-16le')))
            if a in L: return L[a],q
    return find
find=dlcfind(pak[1])
for i,b in rsz.D.items():
    b=bytes(b) if isinstance(b,(bytes,bytearray)) else bytes(b[0])
    if b[:4]!=b'SCN\0': continue
    import gomap
    try: g,pn=gomap.scan(b)
    except Exception: continue
    for k,(q,n) in enumerate(pn):
        if not rx.search(n): continue
        e=pn[k+1][0] if k+1<len(pn) else len(b)
        fs=[m.group().decode('utf-16le') for m in re.finditer(rb'(?:[\x20-\x7e]\x00){6,}',b[q:e])]
        fs=[x for x in fs if x.endswith('.fsm')]
        print('##',n,'in',i,fs)
        for f in fs:
            r=find(f)
            print('   file',r)
            for c in ([r[0]] if r else []):
                if c in rsz.D or True:
                    try:
                        rr,act,cond,nodes,tr,w=fsm.parse(c)
                    except Exception as x: print('   unread',type(x).__name__,x); continue
                    nm={h:fsm.seen_as(z) for h,(z,a) in nodes.items()}
                    st=rr.starts[0] if rr.starts else None
                    for h,(z,a) in nodes.items():
                        print('     ','*' if h==st else ' ',nm[h],':',', '.join(act[x][0].split('.')[-1] if isinstance(act[x],tuple) else str(rr.inst[act[x]][0]).split('.')[-1] for x in a if x in act),'=>',', '.join(nm.get(t,'?') for s,t,c2 in tr if s==h))
