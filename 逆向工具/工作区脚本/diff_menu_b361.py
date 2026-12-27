import difflib
base=r'D:\19426\桌面\NOVA_CN-main\out\v13\tree\src\menu.c'
cur=r'D:\19426\桌面\NOVA_CN-main\src\menu.c'
a=open(base,encoding='utf-8').read().splitlines(); b=open(cur,encoding='utf-8').read().splitlines()
for l in difflib.unified_diff(a,b,fromfile='b360/menu.c',tofile='b361/menu.c',n=3,lineterm=''): print(l)
