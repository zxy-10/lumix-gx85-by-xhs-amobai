import re, sys
from pathlib import Path
ROOT = Path(r'D:/19426/桌面/NOVA_CN-main')

lines = (ROOT / 'cn/lang/zh.txt').read_text(encoding='utf-8').splitlines()
entries = []
key = None
for idx, raw in enumerate(lines, 1):
    if not raw.strip():
        key = None
    elif raw.startswith('#') or raw.startswith('@'):
        continue
    elif raw.startswith('= '):
        if key is not None:
            entries.append((key[0], raw[2:], key[1]))
        key = None
    else:
        key = (raw, idx)

MODULES = ['fw','gfx','menu','pages','feat','looks','assets','lut3d','native','opengate','cube','ui','can','filmdb','pstyle','hud','lcdcal','disp','ovl','lutc','grain','g9grain','monograin','expo','g9menu','g9_ae','g9_camset','g9_afscope','g9_fnx','g9_rating','g9_folder','splash','shutsnd','peaking','level']
blob = ''
for name in MODULES:
    p = ROOT / 'src' / (name + '.c')
    blob += '\n' + p.read_text(encoding='utf-8', errors='replace')
for p in list((ROOT / 'src').glob('*.h')) + list((ROOT / 'cn/src').glob('*.*')):
    if p.suffix in ('.c', '.h'):
        blob += '\n' + p.read_text(encoding='utf-8', errors='replace')
# mkzh unescapes backslash-backslash and backslash-n. Re-escape the decoded key to common C forms.
def esc_variants(raw):
    # raw is the zh.txt key spelling. Symbols built with C escapes can appear in source either escaped or via concatenation.
    out = {raw}
    out.add(raw.replace('\\', '\\\\'))
    out.add(raw.replace('\\n', '\n'))
    out.add(raw.replace('\\\\', '\\'))
    return out
seen = set()
unused = []
for raw, val, idx in entries:
    if raw.startswith('@') or raw.startswith('#'):
        continue
    if raw in seen:
        continue
    seen.add(raw)
    variants = esc_variants(raw)
    if not any(v in blob for v in variants):
        unused.append((idx, raw, val))
print('entries', len(entries), 'unique', len(seen), 'unused', len(unused))
for idx, raw, val in unused:
    print(f'{idx:4} {raw[:100]}  =>  {val[:45]}')
