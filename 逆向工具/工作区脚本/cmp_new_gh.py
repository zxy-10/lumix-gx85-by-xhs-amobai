import os, hashlib
new=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova1215-src\NOVA_CN'
gh=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main'
loc=r'D:\19426\桌面\NOVA_CN-main'
def files(root):
    out={}
    for dp,dn,fn in os.walk(root):
        if any(x in dp for x in ('\\out','\\.git','__pycache__')): continue
        for f in fn:
            p=os.path.join(dp,f); rel=os.path.relpath(p,root).replace('\\','/')
            out[rel]=hashlib.sha1(open(p,'rb').read()).hexdigest()
    return out
N,G,L=files(new),files(gh),files(loc)
print('NEW vs GH differing:')
for k in sorted(set(N)|set(G)):
    if N.get(k)!=G.get(k): print(' ',k, 'new' if k in N else 'missing-new', 'gh' if k in G else 'missing-gh')
