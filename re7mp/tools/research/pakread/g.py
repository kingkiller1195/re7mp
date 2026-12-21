import pickle,re,sys
D=pickle.load(open('lev.pkl','rb'))
rx=re.compile(sys.argv[1],re.I)
u=re.compile(rb'(?:[\x20-\x7e]\x00){3,}')
for i,b in D.items():
    s=[x.decode('utf-16le') for x in u.findall(b)]
    h=sorted({x for x in s if rx.search(x)})
    if h: print(i,b[:4],len(b),h[:14])
