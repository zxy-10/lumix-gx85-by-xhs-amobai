import collections
p=r'D:\19426\桌面\NOVA_CN-main\cn\lang\zh.txt'
keys=[]; key=None
for raw in open(p,encoding='utf-8'):
    line=raw.rstrip('\n')
    if not line.strip(): key=None; continue
    if line.startswith('#') or line.startswith('@'): continue
    if line.startswith('= '): key=None; continue
    keys.append(line)
c=collections.Counter(keys)
dups=[(k,v) for k,v in c.items() if v>1]
print('keys',len(keys),'duplicates',len(dups))
for k,v in dups[:20]: print(v,repr(k))
for k in ['Starred','Hidden encoder modes (MP4). Clips can be played back in the camera. Set back to Camera menu before power-off','LIVE LUT','Saved NOVA']:
    print(k in c, k)
