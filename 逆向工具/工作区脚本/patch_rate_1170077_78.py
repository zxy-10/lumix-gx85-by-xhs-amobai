import os, hashlib
d=r'G:\DCIM\117_PANA'
pat=bytes.fromhex('035146481e00000032')
for n in ('P1170077.MP4','P1170078.MP4'):
    p=os.path.join(d,n); b=bytearray(open(p,'rb').read())
    hits=[]; i=0
    while True:
        i=b.find(pat,i)
        if i<0: break
        hits.append(i); i+=1
    print(n,'len',len(b),'pattern hits',[hex(x) for x in hits])
    for h in hits:
        print('  tag@',hex(h),'rate',hex(b[h+9]),'before',b[h-24:h+16].hex(' '))
    h=hits[0]
    old=b[h+9]; b[h+9]=0x72
    open(p,'wb').write(b)
    print('  set rate',hex(old),'-> 0x72; sha1',hashlib.sha1(b).hexdigest())
