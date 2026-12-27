import struct, sys
def dump_boxes(d, start, end, depth=0, maxdepth=8):
    p = start
    while p + 8 <= end:
        sz, typ = struct.unpack_from('>I4s', d, p)
        hdr = 8
        if sz == 1 and p + 16 <= end:
            sz = struct.unpack_from('>Q', d, p + 8)[0]; hdr = 16
        elif sz == 0:
            sz = end - p
        if sz < hdr or p + sz > end:
            print('  '*depth + f'BAD box at {p} sz {sz} typ {typ!r}')
            break
        t = typ.decode('latin1')
        print('  '*depth + f'{t} @{p} sz={sz}')
        if t in ('moov','trak','mdia','minf','stbl','udta','edts','dinf'):
            dump_boxes(d, p+hdr, p+sz, depth+1)
        elif t == 'stsd':
            q = p+hdr+4
            n = struct.unpack_from('>H', d, q)[0]; q += 2
            print('  '*(depth+1) + f'entries={n}')
            for i in range(n):
                esz, etyp = struct.unpack_from('>I4s', d, q)
                print('  '*(depth+1) + f'entry {i}: {etyp!r} size {esz} @{q}')
                q += esz
        elif t == 'hdlr':
            handler = d[p+hdr+8:p+hdr+12]
            print('  '*(depth+1) + f'handler={handler!r}')
        p += sz

for path in sys.argv[1:]:
    d = open(path,'rb').read()
    print('====', path, len(d))
    for cc in (b'twos', b'mp4a', b'lpcm', b'alaw', b'ulaw', b' sowt', b'sowt'):
        idxs=[]; pos=0
        while True:
            i=d.find(cc,pos)
            if i<0: break
            idxs.append(i); pos=i+1
            if len(idxs)>5: break
        if idxs: print('fourcc', cc, 'at', [hex(x) for x in idxs])
    dump_boxes(d, 0, len(d))
