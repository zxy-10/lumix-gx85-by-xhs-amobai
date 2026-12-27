import difflib
gh=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main'
loc=r'D:\19426\桌面\NOVA_CN-main'
for f in ('src/expo.c','src/feat.c','src/fw.c','src/pages.c','src/g9grain.c','src/menu.c','src/level.c','cn/lang/zh.txt'):
    try:
        a=open(gh+'/'+f,encoding='utf-8',errors='replace').read().splitlines()
        b=open(loc+'/'+f,encoding='utf-8',errors='replace').read().splitlines()
        sm=difflib.SequenceMatcher(None,a,b)
        adds=dels=mods=0
        for tag,i1,i2,j1,j2 in sm.get_opcodes():
            if tag=='replace': mods+=max(i2-i1,j2-j1)
            elif tag=='insert': adds+=j2-j1
            elif tag=='delete': dels+=i2-i1
        print(f, 'GH lines',len(a),'LOC lines',len(b),'add',adds,'del',dels,'replace',mods,'ratio',round(sm.ratio(),3))
    except Exception as e: print(f,'ERR',e)
