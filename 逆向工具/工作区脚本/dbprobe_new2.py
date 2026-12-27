for fn in ('CONTENTS.D00','CONTENTS.B00'):
    p=r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX\\'+fn
    d=open(p,'rb').read()
    print('====',fn,len(d))
    for key in (b'117_PANAP1170077',b'117_PANAP1170078',b'117_PANAP1170079'):
        i=d.find(key); print(key.decode(), hex(i) if i>=0 else None)
        if i>=0:
            r=d[i:i+68]
            for off in range(0,68,16): print(' ',f'+{off:02x}:',r[off:off+16].hex(' '))
