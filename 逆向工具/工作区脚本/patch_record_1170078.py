import os, hashlib
d=r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX'
for fn in ('CONTENTS.D00','CONTENTS.B00'):
    p=os.path.join(d,fn); data=bytearray(open(p,'rb').read())
    i77=data.find(b'117_PANAP1170077'); i78=data.find(b'117_PANAP1170078')
    print(fn,'77',hex(i77) if i77>=0 else None,'78',hex(i78) if i78>=0 else None)
    if i77<0 or i78<0: continue
    r77=bytes(data[i77:i77+68]); r78=bytes(data[i78:i78+68])
    print(' 77 +29:',r77[0x29:0x44].hex(' '))
    print(' 78 +29 before:',r78[0x29:0x44].hex(' '))
    tail=bytearray(r77[0x29:0x44])
    if len(tail)!=27 or tail[0]!=0x4e or tail[10]!=0x4e:
        print('  unexpected template',len(tail),tail.hex()); continue
    tail[0]=0x4f; tail[10]=0x4f   # file 78 + 1 = 79
    data[i78+0x29:i78+0x44]=tail
    open(p,'wb').write(data)
    print(' 78 +29 after:',bytes(tail).hex(),'sha1',hashlib.sha1(data).hexdigest())
