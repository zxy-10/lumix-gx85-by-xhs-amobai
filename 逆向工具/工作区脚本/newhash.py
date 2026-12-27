import hashlib, os, difflib
paths={
 'new':r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova1215-src\NOVA_CN',
 'local':r'D:\19426\桌面\NOVA_CN-main',
 'gh':r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main',
}
for label,p in paths.items():
    print('====',label)
    for f in ('src/expo.c','src/feat.c','src/g9grain.c','src/fw.c','src/pages.c','src/menu.c','cn/lang/zh.txt','README.md'):
        q=os.path.join(p,f)
        if os.path.exists(q):
            b=open(q,'rb').read(); print(f,len(b),hashlib.sha1(b).hexdigest()[:12])
        else: print(f,'MISSING')
