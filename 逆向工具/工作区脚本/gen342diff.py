import difflib
for a,b,n in [(r'D:\19426\桌面\NOVA_CN-main\tmp\fw-bak\b342\expo.c', r'D:\19426\桌面\NOVA_CN-main\src\expo.c','expo'),
              (r'D:\19426\桌面\NOVA_CN-main\tmp\fw-bak\b342\feat.c', r'D:\19426\桌面\NOVA_CN-main\src\feat.c','feat'),
              (r'D:\19426\桌面\NOVA_CN-main\tmp\fw-bak\b342\pages.c', r'D:\19426\桌面\NOVA_CN-main\src\pages.c','pages'),
              (r'D:\19426\桌面\NOVA_CN-main\tmp\fw-bak\b342\fw.c', r'D:\19426\桌面\NOVA_CN-main\src\fw.c','fw')]:
    x=open(a,encoding='utf-8',errors='replace').read().splitlines(); y=open(b,encoding='utf-8',errors='replace').read().splitlines()
    d=list(difflib.unified_diff(x,y,fromfile='b342/'+n,tofile='current/'+n,n=2,lineterm=''))
    print(n,'diff lines',len(d))
    open(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\b342_to_current_'+n+'.diff','w',encoding='utf-8').write('\n'.join(d))
