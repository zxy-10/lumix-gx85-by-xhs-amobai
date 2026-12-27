import os, hashlib
d=r'G:\DCIM\117_PANA'
for n in ('P1170077.MP4','P1170078.MP4','P1170079.MP4'):
    p=os.path.join(d,n); b=bytearray(open(p,'rb').read())
    tag=b.find(b'PANA')
    box=tag-4
    sz=int.from_bytes(b[box:box+4],'big')
    data_start=box+8
    hdr=b[data_start]
    # find tag record 03QFH + marker
    pat=bytes.fromhex('035146481e00000032')
    ti=b.find(pat)
    print(n,'len',len(b),'PANA box',hex(box),'size',sz,'hdr',hex(hdr),'tag_off',hex(ti),'rate',hex(b[ti+9]))
    assert box>=0 and hdr in (0x47,0x48,0x49,0x4a) and ti>=0 and b[ti+9]==0x72, (n,hex(hdr),hex(b[ti+9]))
    b[data_start]=0x44
    b[ti:ti+4]=bytes.fromhex('034d3630')  # 03 'M60'
    open(p,'wb').write(b)
    print('  new hdr',hex(b[data_start]),'tag',b[ti:ti+4],'rate',hex(b[ti+9]),'sha1',hashlib.sha1(b).hexdigest())
