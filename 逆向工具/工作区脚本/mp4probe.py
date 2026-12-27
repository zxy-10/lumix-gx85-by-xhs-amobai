import struct, sys, os
def boxes(d, start, end, depth=0, out=None):
    p = start
    while p + 8 <= end:
        sz, typ = struct.unpack_from('>I4s', d, p)
        hdr = 8
        if sz == 1 and p + 16 <= end:
            sz = struct.unpack_from('>Q', d, p + 8)[0]; hdr = 16
        elif sz == 0:
            sz = end - p
        if sz < hdr or p + sz > end: break
        out.append((depth, typ.decode('latin1'), p, sz))
        if typ in (b'moov', b'trak', b'mdia', b'minf', b'stbl', b'udta', b'edts', b'dinf'):
            boxes(d, p + hdr, p + sz, depth + 1, out)
        elif typ == b'stsd':
            # full box: 8 bytes header + version/flags 4 + entry_count 2
            q = p + hdr + 4
            if q + 2 <= p + sz:
                n = struct.unpack_from('>H', d, q)[0]; q += 2
                for i in range(n):
                    if q + 8 > p + sz: break
                    esz, etyp = struct.unpack_from('>I4s', d, q)
                    out.append((depth + 1, 'stsd-entry:' + etyp.decode('latin1'), q, esz))
                    q += esz
        p += sz

def parse(path):
    d = open(path, 'rb').read()
    out = []
    boxes(d, 0, len(d), 0, out)
    print('====', path, len(d))
    print('top:', [(t, s) for dep,t,p,s in out if dep==0])
    for dep,t,p,s in out:
        if t == 'PANA':
            data = d[p+8:p+min(s, 8+160)]
            print('PANA box at', p, 'size', s, 'hdrbyte=0x%02x' % d[p+8])
            print('PANA data:', data.hex(' '))
        if t.startswith('stsd-entry'):
            print(t, 'at', p, 'size', s)
            # mdia/hdlr handler type somewhere before stsd? print entry first bytes
            print('  entry head:', d[p:p+min(s,64)].hex(' '))
    return d

for path in sys.argv[1:]:
    parse(path)
