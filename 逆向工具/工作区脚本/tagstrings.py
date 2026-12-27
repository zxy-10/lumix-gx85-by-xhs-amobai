import os,re
root=r'D:\19426\桌面\gx85\decrypted_v13'
for fn in os.listdir(root):
    p=os.path.join(root,fn)
    if not os.path.isfile(p): continue
    b=open(p,'rb').read()
    for pat in (b'QFH',b'M60',b'M24',b'Q23',b'QSD',b'MAA',b'FHD',b'AG'):
        idxs=[m.start() for m in re.finditer(re.escape(pat), b)]
        if idxs:
            print(fn, pat, 'count',len(idxs), [hex(i) for i in idxs[:10]])
            for i in idxs[:3]:
                print('   ',b[max(0,i-32):i+32].hex(' '), ''.join(chr(x) if 32<=x<127 else '.' for x in b[max(0,i-32):i+32]))
