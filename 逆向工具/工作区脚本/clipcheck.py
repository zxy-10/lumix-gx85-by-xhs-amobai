import struct, sys, os, glob
def find_pana(d):
    # outermost udta/PANA: search for 'PANA' box header where preceding 4 bytes size plausible
    i = d.find(b'PANA')
    while i >= 0:
        box = i - 4
        if box >= 0:
            sz = struct.unpack_from('>I', d, box)[0]
            if 8 <= sz <= len(d) - box:
                data = d[i+4:i+4+min(sz-8, 128)]
                hdr = data[0]
                # find record L tag 1e 00 00 00 [32] rate
                tag = None; rate = None
                for k in range(0, max(0,len(data)-10)):
                    L = data[k]
                    if 1 <= L <= 3:
                        chars = data[k+1:k+1+L]
                        if all(chr(c).isalnum() and (chr(c).isupper() or chr(c).isdigit()) for c in chars) and data[k+4:k+8] == b'\x1e\x00\x00\x00':
                            tag = data[k:k+4]; rate = data[k+9] if k+9 < len(data) else None
                            break
                return hdr, tag, rate, box
        i = d.find(b'PANA', i+1)
    return None
def audio_cc(d):
    if b'mp4a' in d[:20000]: return 'mp4a'
    if b'twos' in d[:20000]: return 'twos'
    if b'lpcm' in d[:20000]: return 'lpcm'
    return '?'
def video_cc(d):
    for cc in (b'avc1', b'hvc1', b'hev1', b'mp4v'):
        if cc in d[:20000]: return cc.decode()
    return '?'
for path in sys.argv[1:]:
    d = open(path,'rb').read()
    p = find_pana(d)
    hdr, tag, rate, box = p if p else (None,None,None,None)
    print(f'{os.path.basename(path)} size={len(d)} mtime={os.path.getmtime(path):.0f} PANA@{box} hdr={hdr:#04x}/{"H" if hdr==0x48 else "J" if hdr==0x4a else "?"} tag={tag!r} rate={rate if rate is None else hex(rate)} audio={audio_cc(d)} video={video_cc(d)}')
