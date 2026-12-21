import struct,zlib,collections,pickle,sys
from compression import zstd
import os; P=os.environ.get("RE7_DIR","C:/Program Files (x86)/Steam/steamapps/common/RESIDENT EVIL 7 biohazard")+"/re_chunk_000.pak"
f=open(P,'rb'); h=f.read(16); n=struct.unpack('<I',h[8:12])[0]
E=[]
raw=f.read(48*n)
for i in range(n):
    lo,up,off,cs,ds,fl,ck=struct.unpack_from('<IIQQQQQ',raw,i*48); E.append((lo,up,off,cs,ds,fl))
def data(e,cap=None):
    f.seek(e[2]); t=e[5]&0xf
    b=f.read(e[3] if t else e[4])
    if t==1: return zlib.decompressobj(-15).decompress(b, cap or 0)
    if t==2:
        d=zstd.ZstdDecompressor(); return d.decompress(b, cap or -1)
    return b if not cap else b[:cap]
if __name__=='__main__':
    print(E[:2], collections.Counter(e[5]&0xff for e in E))
    c=collections.Counter(); s=collections.Counter(); M={}
    for i,e in enumerate(E):
        f.seek(e[2]); t=e[5]&0xf; b=f.read(min(e[3],4096) if t else 16)
        try:
            if t==1: b=zlib.decompressobj(-15).decompress(b,16)
            elif t==2: b=zstd.ZstdDecompressor().decompress(b,16)
        except Exception as x: b=b'ERR'+str(x)[:8].encode()
        k=b[:4]; k2=b[4:8]
        c[k]+=1; s[k]+=e[4]; M[i]=b[:16]
    pickle.dump(M,open('magic.pkl','wb'))
    for k,v in c.most_common(45): print(k,v,s[k]>>20,'MB')
