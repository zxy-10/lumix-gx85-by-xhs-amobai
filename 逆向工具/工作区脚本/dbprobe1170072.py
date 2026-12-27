import re
for fn in ('CONTENTS.D00','CONTENTS.B00'):
    p=r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX\\'+fn
    try: d=open(p,'rb').read()
    except Exception as e: print(fn,'ERR',e); continue
    print('====',fn,len(d))
    for key in (b'117_PANAP1170072', b'117_PANAP1170073', b'117_PANAP1170071'):
        i=d.find(key)
        if i>=0:
            rec=d[i:i+68]
            print(key, 'off',hex(i), 'len',len(rec))
            for off in range(0,len(rec),16):
                c=rec[off:off+16]
                print(' ',f'+{off:02x}:',c.hex(' '),''.join(chr(x) if 32<=x<127 else '.' for x in c))
        else: print(key,'not found')
