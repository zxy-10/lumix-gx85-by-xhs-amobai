import os
loc = r'D:\19426\桌面\NOVA_CN-main'
zipdir = r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova-b346-extract\NOVA-b346-固件与源码\源码'
def unesc(s): return s.replace('\\n','\n').replace('\\\\','\\')
def parse(path):
    tr, key = {}, None
    for raw in open(path, encoding='utf-8'):
        line = raw.rstrip('\n')
        if not line.strip(): key=None; continue
        if line.startswith('#') or line.startswith('@'): continue
        if line.startswith('= '):
            if key is not None: tr[key]=unesc(line[2:]); key=None
            continue
        key=unesc(line)
    return tr
l=parse(os.path.join(loc,'cn','lang','zh.txt')); z=parse(os.path.join(zipdir,'cn','lang','zh.txt'))
missing=[k for k in z if k not in l]
# search only real source dirs
texts={}
for sub in ('src','cn/src'):
    for root,dirs,files in os.walk(os.path.join(loc,sub)):
        for fn in files:
            if fn.lower().endswith(('.c','.h','.inc')):
                p=os.path.join(root,fn)
                texts[p]=open(p,encoding='utf-8',errors='replace').read()
for k in missing:
    hits=[]
    for p,t in texts.items():
        if k in t or k.replace('\n','\\n') in t:
            hits.append(os.path.relpath(p,loc))
    if hits:
        print('USED', repr(k), '=>', repr(z[k]), 'in', hits[:4])
    else:
        print('UNUSED', repr(k), '=>', repr(z[k]))
