for fn in ('CONTENTS.D00','CONTENTS.B00'):
    d=open(r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX\\'+fn,'rb').read()
    print('====',fn)
    for key in (b'117_PANAP1170054', b'117_PANAP1170056', b'117_PANAP1170071', b'117_PANAP1170072'):
        i=d.find(key)
        r=d[i:i+68]
        print(key.decode())
        for off in range(0,68,8):
            print(f'  +{off:02x}:', r[off:off+8].hex(' '))
