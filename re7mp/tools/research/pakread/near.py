# strings and guids around an object name in a scene: near.py ENTRY NAME [bytes]
from rsz import *
import sys,uuid
b=D[int(sys.argv[1])]; key=sys.argv[2].encode('utf-16le')+b'\0\0'; n=int(sys.argv[3]) if len(sys.argv)>3 else 1400
p=b.find(key)
while p>=0:
    print('@',hex(p)); q=p; e=p+n; out=[]
    while q<e:
        m=re.match(rb'(?:[\x20-\x7e]\x00){2,}',b[q:q+600])
        if m: out.append('"'+m.group().decode('utf-16le')+'"'); q+=len(m.group()); continue
        g=b[q:q+16]
        if q%4==p%4 and len(g)==16 and (g[7]&0xf0)==0x40 and (g[8]&0xc0)==0x80: out.append(str(uuid.UUID(bytes_le=bytes(g)))); q+=16; continue
        q+=2
    print('  ',' | '.join(out)); p=b.find(key,p+10)
