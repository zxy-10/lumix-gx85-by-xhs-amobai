import os, hashlib
d = r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX'
for fn in ('CONTENTS.D00','CONTENTS.B00'):
    p = os.path.join(d, fn)
    data = bytearray(open(p, 'rb').read())
    i54 = data.find(b'117_PANAP1170054')
    i72 = data.find(b'117_PANAP1170072')
    r54 = bytes(data[i54:i54+68]); r72 = bytes(data[i72:i72+68])
    print(fn, 'P1170054', hex(i54), 'P1170072', hex(i72))
    print('  P1170054 +29:', r54[0x29:0x44].hex(' '))
    print('  P1170072 +29:', r72[0x29:0x44].hex(' '))
    tail = bytearray(r54[0x29:0x44])
    assert len(tail) == 27 and tail[0] == 0x37 and tail[10] == 0x37, tail.hex()
    tail[0] = 0x49; tail[10] = 0x49   # file 72 + 1 = 73
    data[i72+0x29:i72+0x44] = tail
    open(p, 'wb').write(data)
    chk = open(p, 'rb').read()
    print('  P1170072 after:', chk[i72+0x29:i72+0x44].hex(' '))
    print('  patched', fn, 'sha1', hashlib.sha1(chk).hexdigest())
