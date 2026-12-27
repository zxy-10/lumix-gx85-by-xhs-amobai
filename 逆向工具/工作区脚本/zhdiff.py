def keys(p):
    out=[]
    for raw in open(p,encoding='utf-8',errors='replace'):
        s=raw.rstrip('\n')
        if not s.strip() or s.startswith('#') or s.startswith('@') or s.startswith('='): continue
        out.append(s)
    return out
loc=keys(r'D:\19426\桌面\NOVA_CN-main\cn\lang\zh.txt')
gh=keys(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main\cn\lang\zh.txt')
sl=set(loc); sg=set(gh)
print('LOC',len(loc),'GH',len(gh))
print('GH-only',len(sg-sl),'LOC-only',len(sl-sg))
print('--- GH-only sample (video/hidden/level/etc) ---')
for k in sorted(sg-sl):
    if any(w in k.lower() for w in ('hidden','video','level','rec','movie','quality','play','4k','bitrate','record')):
        print('  ',k[:160])
print('--- LOC-only sample ---')
for k in sorted(sl-sg)[:30]: print('  ',k[:160])
