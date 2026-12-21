from rsz import *
import sys
def parse(i):
    b=D[i]; H=[Q(b,0x14+8*k) for k in range(10)]
    so=H[7]; n=U(b,so); S=b[so+4:so+4+2*n].decode('utf-16le'); st=lambda o:S[o:].split('\0')[0] if o<n else f'#{o}'
    r=R(b,H[0]); act={}
    for o in r.obj:
        x=r.inst[o] if o<len(r.inst) else None
        if x: act[dict(x[1]).get('_id')]=o
    c=U(b,H[2]); cond={}
    for k in range(c):
        v=struct.unpack_from('<IIIIIIII',b,H[2]+4+32*k); cond[v[0]]=st(v[1])
    # transitions
    p=H[1]+4; tr=[]
    # header: 1,0,0,count? walk: find states list then n + 8-word rows
    w=[U(b,q) for q in range(H[1],H[2]-3,4)]
    # node recs
    nodes={}; k=0x64
    while k<H[0]-24:
        o,z,h,e,y,cnt=struct.unpack_from('<IIIIII',b,k)
        if z==0 and e==0 and h>0xffff and o<n and (o==0 or S[o-1]=='\0') and (b[k-1:k+1]==b'\0\0' or True) and cnt<60:
            hs=[U(b,k+24+5*j) for j in range(cnt)]
            if all(x>0xffff for x in hs) and h in w: k+=24+5*cnt; nodes[h]=(st(U(b,k+12)),hs); continue
        k+=1
    for q in range(len(w)-7):
        if w[q+4] in cond and w[q+1]==0 and w[q+3]==0 and w[q]>0xffff: tr.append((w[q],w[q+2],w[q+4]))
    return r,act,cond,nodes,tr,w
def show(i):
    r,act,cond,nodes,tr,w=parse(i)
    print(f'== FSM {i}', r.err or '')
    nm=lambda h:nodes[h][0] if h in nodes else ('root' if h in w[:8] else hex(h))
    seen=[x for x in w if x in nodes]; order=list(dict.fromkeys(seen))
    for h in order:
        print(' ['+nodes[h][0]+']')
        for a in nodes[h][1]: print('    ',re.sub(r'_(en|b|id|c)=[^,}]*(, )?','',str(r.show(act[a]))) if a in act else 'act '+hex(a))
        for f,t,c in tr:
            if f==h: print('      ->',nm(t),' if ',cond[c].replace('via.fsm.',''))
if __name__=='__main__':
    for a in sys.argv[1:]: show(int(a))
