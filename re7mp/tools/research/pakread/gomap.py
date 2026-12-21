# guid -> object name of a scene.  gomap.py ID REGEX lists guid name <- parent
import struct,uuid,re,sys
def scan(b):
    n=struct.unpack_from('<I',b,4)[0]; off=b.index(b'RSZ\0'); g=[]
    for k in range(n):
        o=64+32*k; a,p=struct.unpack_from('<ii',b,o+16); g.append((a,p,bytes(b[o:o+16])))
    g.sort(); names=[]; q=(off+3)&~3; L=len(b)
    while q<L-12:
        ln=struct.unpack_from('<I',b,q)[0]
        if 1<=ln<120 and q+4+2*ln<L and b[q+4+2*ln-2:q+4+2*ln]==b'\0\0':
            s=q+4; e=s+2*ln; r=(e+3)&~3; tl=struct.unpack_from('<I',b,r)[0] if r+8<L else 0
            if 0<tl<60 and r+4+2*tl+8<L and b[r+4+2*tl-2:r+4+2*tl]==b'\0\0':
                f=r+4+2*tl; w=(f+5)&~3; t=struct.unpack_from('<f',b,w)[0]
                nmx=bytes(b[s:e-2]).decode('utf-16le','replace')
                if b[f] in(0,1) and b[f+1] in(0,1) and t==-1 and (nmx.isprintable()): names.append((s,nmx)); q=w+4; continue
        q+=4
    return g,names
if __name__=='__main__':
    from rsz import D
    i=int(sys.argv[1]); g,pn=scan(bytes(D[i])); nm=[x[1] for x in pn]; print('objects',len(g),'names',len(nm))
    par={a:n for (a,p,u),n in zip(g,nm)}
    if len(g)==len(nm):
        for (a,p,u),n in zip(g,nm):
            if re.search(sys.argv[2],n+' '+str(uuid.UUID(bytes_le=u)),re.I): print(uuid.UUID(bytes_le=u),n,'<-',par.get(p))
