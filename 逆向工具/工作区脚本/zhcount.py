for label,p in [('LOCAL',r'D:\19426\桌面\NOVA_CN-main\cn\lang\zh.txt'),('GH',r'D:\19426\MyDocuments\deepseek-harness\default-workspace\NOVA_CN-github-main\NOVA_CN-main\cn\lang\zh.txt')]:
    keys=[]
    for raw in open(p,encoding='utf-8',errors='replace'):
        s=raw.rstrip('\n')
        if not s.strip(): continue
        if s.startswith('#') or s.startswith('@') or s.startswith('='): continue
        keys.append(s)
    print(label, len(keys), 'chars', len(open(p,encoding='utf-8',errors='replace').read()))
