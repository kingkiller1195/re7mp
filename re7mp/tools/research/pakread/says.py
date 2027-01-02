# who speaks the messages of a level's scripts: says.py SCENE REGEX [lev]   -> object, state, what the action holds
import sys,re,pickle; sys.path.insert(0,'.')
import rsz
if len(sys.argv)>3: rsz.D=pickle.load(open(sys.argv[3],'rb'))
b=bytes(rsz.D[int(sys.argv[1])]); import gomap
g,pn=gomap.scan(b); rx=re.compile(sys.argv[2],re.I)
u=re.compile(rb'(?:[\x20-\x7e]\x00){3,160}')
for k,(q,n) in enumerate(pn):
    if rx.search(n):
        e=pn[k+1][0] if k+1<len(pn) else min(len(b),q+4000)
        print(n,'|',' ; '.join(dict.fromkeys(m.group().decode('utf-16le')[-70:] for m in u.finditer(b,q+2*len(n),e)))[:600])
