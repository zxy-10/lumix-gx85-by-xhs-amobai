import re
for fn in ('CONTENTS.D00','CONTENTS.B00'):
    p=r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX\\'+fn
    d=open(p,'rb').read()
    ms=list(re.finditer(rb'\d{3}_PANA[PM]\d{7}', d))
    print('====',fn,'keys',len(ms))
    picked=[m for m in ms if m.group(0) in (b'117_PANAP1170050',b'117_PANAP1170051',b'117_PANAP1170052',b'117_PANAP1170053',b'117_PANAP1170054',b'117_PANAP1170055',b'117_PANAP1170056',b'117_PANAP1170071',b'117_PANAP1170072')]
    for i,m in enumerate(picked):
        # next key offset in full ms list
        nxt=ms[ms.index(m)+1].start() if ms.index(m)+1<len(ms) else len(d)
        seg=d[m.start():nxt]
        print(m.group(0), 'off',hex(m.start()), 'gap',nxt-m.start())
        for off in range(0,len(seg),16):
            c=seg[off:off+16]
            print(' ',f'+{off:03x}:',c.hex(' '))
