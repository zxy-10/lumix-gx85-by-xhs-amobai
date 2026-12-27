import difflib, os
loc = r'D:\19426\桌面\NOVA_CN-main'
zipdir = r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova-b346-extract\NOVA-b346-固件与源码\源码'
outdir = r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
for rel in [r'src\expo.c', r'src\feat.h', r'src\g9_camset.c', r'src\feat.c',
            r'src\g9grain.c', r'src\g9grain.h', r'src\pages.c', r'src\menu.c']:
    a = open(os.path.join(loc, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(zipdir, rel), encoding='utf-8', errors='replace').read().splitlines()
    d = list(difflib.unified_diff(b, a, fromfile='zip/' + rel, tofile='local/' + rel, n=2, lineterm=''))
    out = os.path.join(outdir, 'diff_' + os.path.basename(rel) + '.txt')
    open(out, 'w', encoding='utf-8').write('\n'.join(d))
    print(rel, 'diff lines', len(d), '->', out)
