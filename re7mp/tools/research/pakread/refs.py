# what an object of a scene holds: strings and the objects it points to.  refs.py SCENE NAMEREGEX [other scenes to resolve in ...]
import sys,re,uuid,struct
from rsz import D
from gomap import scan
i=int(sys.argv[1]); b=bytes(D[i]); G={}
for k in {i,*map(int,sys.argv[3:])}:
    g,nm=scan(bytes(D[k]))
    if len(g)!=len(nm): print('! scene',k,len(g),len(nm)); continue
    par={a:n[1] for (a,p,u),n in zip(g,nm)}
    for (a,p,u),n in zip(g,nm): G[u]=n[1]+(' <'+par[p]+'>' if p in par else '')
g,nm=scan(b); nm.append((len(b),''))
for k in range(len(nm)-1):
    if re.search(sys.argv[2],nm[k][1],re.I):
        s,e=nm[k][0],nm[k+1][0]; print('##',nm[k][1]); out=[]
        for m in re.finditer(rb'(?:[\x20-\x7e]\x00){3,}',b[s+2*len(nm[k][1]):e]): out.append((m.start()+s+2*len(nm[k][1]),'"'+m.group().decode('utf-16le')+'"'))
        for q in range(s,e-16):
            if b[q:q+16] in G: out.append((q,'-> '+G[b[q:q+16]]))
        print('   ',' | '.join(t for _,t in sorted(out) if not re.search(r'ActionAllEnd|ActionEnd|"none"|EventEnd"',t)))
