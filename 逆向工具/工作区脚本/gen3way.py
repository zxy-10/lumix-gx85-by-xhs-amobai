import difflib, os
base = r'D:\19426\桌面\NOVA-b333-源码与固件-转交版\源代码'
loc = r'D:\19426\桌面\NOVA_CN-main'
zipdir = r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova-b346-extract\NOVA-b346-固件与源码\源码'
outdir = r'D:\19426\MyDocuments\deepseek-harness\default-workspace\merge'
os.makedirs(outdir, exist_ok=True)
files = [r'src\expo.c', r'src\feat.h', r'src\g9_camset.c', r'src\feat.c',
         r'src\g9grain.c', r'src\g9grain.h', r'src\pages.c', r'src\menu.c',
         r'src\opengate.c', r'src\preset_cfg.h', r'tools\mksites.py',
         r'cn\lang\zh.txt', r'cn\tools\mkzh.py', r'gen\mkluts.py', r'src\donate_img.h',
         r'src\preset_cfg.h', r'cn\build-map.sh']
for rel in files:
    bp, lp, zp = (os.path.join(x, rel) for x in (base, loc, zipdir))
    if not (os.path.exists(bp) and os.path.exists(lp) and os.path.exists(zp)):
        print('skip', rel, os.path.exists(bp), os.path.exists(lp), os.path.exists(zp))
        continue
    b = open(bp, encoding='utf-8', errors='replace').read().splitlines()
    l = open(lp, encoding='utf-8', errors='replace').read().splitlines()
    z = open(zp, encoding='utf-8', errors='replace').read().splitlines()
    name = rel.replace('\\', '_')
    dl = list(difflib.unified_diff(b, l, fromfile='base/' + rel, tofile='local/' + rel, n=2, lineterm=''))
    dz = list(difflib.unified_diff(b, z, fromfile='base/' + rel, tofile='zip/' + rel, n=2, lineterm=''))
    open(os.path.join(outdir, name + '.loc.diff'), 'w', encoding='utf-8').write('\n'.join(dl))
    open(os.path.join(outdir, name + '.zip.diff'), 'w', encoding='utf-8').write('\n'.join(dz))
    print(rel, 'base->local', len(dl), 'base->zip', len(dz))
