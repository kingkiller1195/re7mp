import pickle,re,sys
D=pickle.load(open('lev.pkl','rb')); u=re.compile(rb'(?:[\x20-\x7e]\x00){3,}')
need=sys.argv[1].split(',')
for i,b in D.items():
    if b[:4]!=b'HFSM': continue
    s={x.decode('utf-16le') for x in u.findall(b)}
    if all(any(n==t or (n.startswith('~') and n[1:] in t) for t in s) for n in need): print(i,len(b),sorted(t for t in s if not t.startswith('via.'))[:26])
