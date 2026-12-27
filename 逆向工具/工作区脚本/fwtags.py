import re, struct
d=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read()
for pat in [b'QFH',b'QHD',b'QSD',b'Q23',b'M60',b'MAA',b'Q05',b'Q2',b'FH\x00',b'HD\x00']:
    offs=[m.start() for m in re.finditer(re.escape(pat), d)]
    print('====',pat,'count',len(offs))
    for off in offs[:8]:
        s=max(0,off-24); e=min(len(d),off+40)
        chunk=d[s:e]
        print(hex(off), chunk.hex(' '), ' | ', ''.join(chr(c) if 32<=c<127 else '.' for c in chunk))
