import difflib
new=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova1215-src\NOVA_CN\src\expo.c'
gh=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main\src\expo.c'
loc=r'D:\19426\桌面\NOVA_CN-main\src\expo.c'
for a,b,label in ((gh,new,'GH->NEW'),(loc,new,'LOC->NEW')):
    A=open(a,encoding='utf-8',errors='replace').read().splitlines()
    B=open(b,encoding='utf-8',errors='replace').read().splitlines()
    print('================',label)
    for line in difflib.unified_diff(A,B,fromfile=label.split('->')[0],tofile='new',n=2,lineterm=''):
        print(line)
