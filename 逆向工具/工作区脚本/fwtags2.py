import os, re
files=[]
for root in [r'D:\19426\桌面\gx85\decrypted_v13', r'D:\19426\桌面\gx85\decrypted_v12']:
    for fn in os.listdir(root):
        if fn.endswith('.plaintext.bin'):
            files.append(os.path.join(root,fn))
patterns={
 'QFH':b'QFH','QHD':b'QHD','QSD':b'QSD','Q23':b'Q23','M60':b'M60','MAA':b'MAA','AM':b'AM',
 '03QFH':bytes([3])+b'QFH','03QSD':bytes([3])+b'QSD','02AM0':bytes([2])+b'AM\x00',
 '1e00000032':bytes.fromhex('1e00000032'),
}
for f in files:
    d=open(f,'rb').read()
    print('====',os.path.basename(f),len(d))
    for name,pat in patterns.items():
        offs=[m.start() for m in re.finditer(re.escape(pat),d)]
        if offs:
            print(name, len(offs), [hex(x) for x in offs[:10]])
