# objects by name over all levels with trigger and machine: findobj.py REGEX [lev file]
import sys,re,pickle; sys.path.insert(0,'.')
import rsz
if len(sys.argv)>2: rsz.D=pickle.load(open(sys.argv[2],'rb'))
import trigs; trigs.D=rsz.D
rx=re.compile(sys.argv[1],re.I)
for e,b in rsz.D.items():
    b=bytes(b) if isinstance(b,(bytes,bytearray)) else bytes(b[0])
    if b[:4]!=b'SCN\0' or not any(w.encode('utf-16le') in b for w in re.findall(r'[A-Za-z_0-9]{4,}',sys.argv[1])): continue
    try:
        for n,p,c in trigs.comps(e):
            if rx.search(n): print(e,n,'<-',p,[x.split('.')[-1] for x in c if x!='via.Transform'])
    except Exception as x: print(e,'?',x)
