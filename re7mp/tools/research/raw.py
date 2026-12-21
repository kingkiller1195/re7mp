import sys; from callq import *; from capstone import *
x=Exe(); md=Cs(CS_ARCH_X86,CS_MODE_64)
for a in sys.argv[1:]:
    s,n=a.split(':'); s=0x140000000+int(s,16); o=x.off(s); print('==',hex(s))
    for q in md.disasm(x.d[o:o+int(n)],s): print('%x %s %s'%(q.address-0x140000000,q.mnemonic,q.op_str))
