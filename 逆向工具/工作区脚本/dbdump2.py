import re
d=open(r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX\CONTENTS.D00','rb').read()
# find folder+filename occurrences
for m in re.finditer(rb'117_PANA(P11700\d\d)', d):
    off=m.start()
    if off < 0x16000: continue
    rec=d[off:off+68]
    print('off',hex(off), rec[:16].decode('latin1'), 'len',len(rec))
    for i in range(0,68,16):
        c=rec[i:i+16]
        print(f'  +{i:02x}: {c.hex(" "):<47} {"".join(chr(x) if 32<=x<127 else "." for x in c)}')
# also check spacing all occurrences
occ=[m.start() for m in re.finditer(rb'117_PANA',d)]
print('spacings', [occ[i+1]-occ[i] for i in range(len(occ)-1)][-15:])
