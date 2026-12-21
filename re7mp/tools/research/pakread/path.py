# resource path -> entry index (murmur3 32, utf16, seed 0xffffffff)
import sys
from pak import E
def mm(k,seed=0xffffffff):
    h=seed; n=len(k)
    for i in range(0,n//4*4,4):
        x=int.from_bytes(k[i:i+4],'little'); x=x*0xcc9e2d51&0xffffffff; x=(x<<15|x>>17)&0xffffffff; x=x*0x1b873593&0xffffffff
        h^=x; h=(h<<13|h>>19)&0xffffffff; h=(h*5+0xe6546b64)&0xffffffff
    t=k[n//4*4:]
    if t: x=int.from_bytes(t,'little'); x=x*0xcc9e2d51&0xffffffff; x=(x<<15|x>>17)&0xffffffff; x=x*0x1b873593&0xffffffff; h^=x
    h^=n; h^=h>>16; h=h*0x85ebca6b&0xffffffff; h^=h>>13; h=h*0xc2b2ae35&0xffffffff; return h^h>>16
L={(e[0],e[1]):i for i,e in enumerate(E)}
def find(p):
    for pre in ('natives/stm/','natives/x64/'):
        for v in range(1,int(__import__("os").environ.get("VMAX","70"))):
            q=pre+p+'.'+str(v); a=(mm(q.lower().encode('utf-16le')),mm(q.upper().encode('utf-16le')))
            if a in L: return L[a],q
            q2=q+'.x64'; a=(mm(q2.lower().encode('utf-16le')),mm(q2.upper().encode('utf-16le')))
            if a in L: return L[a],q2
if __name__=='__main__':
    for p in sys.argv[1:]: print(p,find(p))
