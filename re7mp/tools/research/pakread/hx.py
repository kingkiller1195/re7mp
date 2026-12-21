import pickle,sys
D=pickle.load(open('lev.pkl','rb')); b=D[int(sys.argv[1])]; a=int(sys.argv[2],0); n=int(sys.argv[3],0)
for o in range(a,min(a+n,len(b)),16): print('%06x'%o,' '.join('%08x'%int.from_bytes(b[o+k:o+k+4],'little') for k in range(0,16,4)),''.join(chr(c) if 32<=c<127 else '.' for c in b[o:o+16]))
