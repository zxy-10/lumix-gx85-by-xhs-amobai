import re
from pathlib import Path
ROOT = Path(r'D:/19426/桌面/NOVA_CN-main')
for fn in ['pages.c', 'g9menu.c', 'menu.c']:
    p = ROOT / 'src' / fn
    lines = p.read_text(encoding='utf-8', errors='replace').splitlines()
    print('====', fn)
    for i, l in enumerate(lines, 1):
        if 'IT_' in l and not l.lstrip().startswith(('//', '*', '#define', '/*')):
            ss = re.findall(r'"(?:\\.|[^"\\])*"', l)
            if ss:
                print(f'{i}: {ss[0]} :: {ss[-1]}')
