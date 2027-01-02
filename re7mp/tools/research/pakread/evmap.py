# which object of a level starts which scene: evmap.py REGEX-of-scenes [lev file]  -> scene file, object, its components, its machine's scenes
import sys,re,pickle; sys.path.insert(0,'.')
import rsz
if len(sys.argv)>2: rsz.D=pickle.load(open(sys.argv[2],'rb'))
import gomap, trigs; trigs.D=rsz.D
rx=re.compile(sys.argv[1]); u=re.compile(rb'(?:[\x20-\x7e]\x00){4,120}\x00\x00')
for e,b in rsz.D.items():
    b=bytes(b) if isinstance(b,(bytes,bytearray)) else bytes(b[0])
    if b[:4]!=b'SCN\0': continue
    try: g,pn=gomap.scan(b)
    except Exception: continue
    ev=[(m.start(),m.group().decode('utf-16le').rstrip('\0')) for m in u.finditer(b)]
    ev=[x for x in ev if rx.search(x[1]) and '/' not in x[1] and len(x[1])<24]
    if not ev: continue
    try: cm={n:c for n,p,c in trigs.comps(e)}
    except Exception: cm={}
    seen={}
    for p,x in ev:
        o=[n for q,n in pn if q<p]
        if o: seen.setdefault(o[-1],[]).append(x)
    for o,l in seen.items():
        c=cm.get(o,[])
        if any('Fsm' in y for y in c): print(e,o,'|',' '.join(dict.fromkeys(l)),'|','TRIG' if 'app.TriggerInAction' in c else '')
