import difflib
loc=r'D:\19426\桌面\NOVA_CN-main\src\g9grain.c'
b=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova-b346-extract\NOVA-b346-固件与源码\源码\src\g9grain.c'
a=open(b,encoding='utf-8',errors='replace').read().splitlines()
c=open(loc,encoding='utf-8',errors='replace').read().splitlines()
for line in difflib.unified_diff(a,c,fromfile='b346',tofile='local',n=2,lineterm=''):
    print(line)
