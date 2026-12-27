import sys, os, struct, re
for path in sys.argv[1:]:
    d=open(path,'rb').read()
    print('====',os.path.basename(path),len(d))
    # all tag-like records: length byte 1..3, uppercase/digits tag, then 1e 00 00 00
    for m in re.finditer(rb'[\x01-\x03][A-Z0-9]{1,3}\x00*\x1e\x00\x00\x00', d[:300000]):
        s=m.start(); L=d[s]; tag=d[s+1:s+4]; marker=d[s+4:s+8]
        print(' record @%#x'%s, 'L',L,'tag',tag, 'after', d[s+4:s+16].hex(' '))
    for tag in (b'M60',b'MAA',b'QFH',b'QHD',b'QSD',b'FB',b'AM'):
        offs=[]; pos=0
        while True:
            i=d.find(tag,pos)
            if i<0: break
            offs.append(hex(i)); pos=i+1
            if len(offs)>=8: break
        if offs: print(' tag',tag,offs)
