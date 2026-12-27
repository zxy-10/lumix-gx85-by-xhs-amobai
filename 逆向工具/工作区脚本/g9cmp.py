import difflib, hashlib
paths={
 'LOC':r'D:\19426\桌面\NOVA_CN-main\src\g9grain.c',
 'GH':r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main\src\g9grain.c',
 'B346':r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova-b346-extract\NOVA-b346-固件与源码\源码\src\g9grain.c',
}
for k,p in paths.items():
    b=open(p,'rb').read(); print(k,len(b),hashlib.sha1(b).hexdigest())
for a,b in (('LOC','B346'),('LOC','GH'),('GH','B346')):
    la=open(paths[a],encoding='utf-8',errors='replace').read().splitlines()
    lb=open(paths[b],encoding='utf-8',errors='replace').read().splitlines()
    sm=difflib.SequenceMatcher(None,la,lb)
    print(a,b,'lines',len(la),len(lb),'ratio',round(sm.ratio(),3))
    # show function-name differences roughly
