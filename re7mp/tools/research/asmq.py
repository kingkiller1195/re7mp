# disassemble a game function with named calls: dis.py TYPE METHODREGEX [maxbytes] [nth]
import sys, pickle
from callq import *
from capstone import Cs, CS_ARCH_X86, CS_MODE_64
a2n, n2a = pickle.load(open(IDX,"rb")); x=Exe(); keys=sorted(a2n); md=Cs(CS_ARCH_X86,CS_MODE_64)
cap=int(sys.argv[3]) if len(sys.argv)>3 else 4000
import struct as S
def rd(va,n):
    o=x.off(va); return x.d[o:o+n] if o else b""
for i,(m,a) in enumerate(find(n2a, sys.argv[1], sys.argv[2])):
    if len(sys.argv)>4 and i!=int(sys.argv[4]): continue
    b=body(x,keys,a)[:cap]; print("==",m,hex(a),len(b))
    for q in md.disasm(b,a):
        t=""
        if q.mnemonic in("call","jmp") and q.op_str.startswith("0x"):
            k=int(q.op_str,16); t=" ; "+str(a2n.get(k,["?"])[0]) if (k in a2n or q.mnemonic=="call") else ""
        if "[rip" in q.op_str and "ss" in q.mnemonic:
            d=int(q.op_str.split("rip")[1].split("]")[0].replace(" ",""),16); r=rd(q.address+q.size+d,4)
            if len(r)==4: t=" ; f=%g"%S.unpack("<f",r)[0]
        if q.mnemonic in("int3","nop"): continue
        print("%04x %s %s%s"%(q.address-a,q.mnemonic,q.op_str,t))
