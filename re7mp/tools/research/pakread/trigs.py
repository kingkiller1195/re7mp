# the objects of a scene with ALL their components (read from the object table, also where the values cannot be read): trigs.py SCENE REGEX
import sys,re,struct; sys.path.insert(0,'.')
from rsz import *
from gomap import scan
def comps(e):
    b=bytes(D[e]); base=b.find(b'RSZ\0'); g,pn=scan(b); oc,ic=U(b,base+8),U(b,base+12); io=Q(b,base+24)
    obj=[U(b,base+48+4*i) for i in range(oc)]; ty=lambda i:T.get(U(b,base+io+8*i),('?',))[0]
    cnt={}
    for k in range(U(b,4)): o=64+32*k; a,p,c=struct.unpack_from('<iii',b,o+16); cnt[a]=c&0xffff
    nm=[x[1] for x in pn]; out=[]
    par={}
    if len(g)==len(nm): par={a:n for (a,p,u),n in zip(g,nm)}
    for k,(a,p,u) in enumerate(g):
        out.append((nm[k] if len(g)==len(nm) else '?%d'%k,par.get(p),[ty(obj[a+1+j]) for j in range(cnt[a]) if a+1+j<oc]))
    return out
if __name__=='__main__':
    rx=re.compile(sys.argv[2],re.I)
    for n,p,c in comps(int(sys.argv[1])):
        if rx.search(n): print(n,'<-',p,[x.replace('app.','').replace('via.','') for x in c if x not in('via.Transform',)])
