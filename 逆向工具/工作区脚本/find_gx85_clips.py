import os, struct, re
roots=[r'D:\19426', r'F:\QQ']
found=[]
for root in roots:
    for dp,dn,fn in os.walk(root):
        # skip huge irrelevant trees
        if any(x in dp for x in ('NOVA_CN-main\\out','NOVA_CN-main\\tmp','node_modules','.git','System Volume')): continue
        for f in fn:
            if f.lower().endswith(('.mp4','.mov')):
                p=os.path.join(dp,f)
                try:
                    sz=os.path.getsize(p)
                    if sz<500000: continue
                    with open(p,'rb') as fp: d=fp.read(200000)
                    if b'DMC-GX8' in d and b'PANA' in d:
                        i=d.find(b'PANA'); box=i-4
                        if box>=0:
                            bsz=struct.unpack_from('>I',d,box)[0]
                            data=d[i+4:i+4+min(bsz-8,200)]
                            hdr=data[0]; tag=None; rate=None
                            for k in range(max(0,len(data)-10)):
                                L=data[k]
                                if 1<=L<=3 and all(33<=c<=57 or 65<=c<=90 for c in data[k+1:k+1+L]) and data[k+4:k+8]==b'\x1e\x00\x00\x00':
                                    tag=data[k+1:k+1+L].decode(); rate=data[k+9]; break
                            audio='mp4a' if b'mp4a' in d else ('twos' if b'twos' in d else '?')
                            found.append((p,sz,hdr,tag,rate,audio))
                except Exception: pass
print('found',len(found))
for r in found[:80]:
    print(r)
