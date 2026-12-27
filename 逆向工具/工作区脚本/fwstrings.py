import os,re
root=r'D:\19426\桌面\gx85\decrypted_v13'
for fn in os.listdir(root):
    p=os.path.join(root,fn)
    if not os.path.isfile(p): continue
    b=open(p,'rb').read()
    for pat in (b'CONTENTS.D00', b'CONTENTS', b'PANA_GRP', b'FILEINFO', b'PRIVATE', b'GROUPINF', b'AVC', b'LUMIX'):
        idxs=[m.start() for m in re.finditer(re.escape(pat), b)]
        if idxs: print(fn, len(b), pat, [hex(i) for i in idxs[:5]], 'count',len(idxs))
