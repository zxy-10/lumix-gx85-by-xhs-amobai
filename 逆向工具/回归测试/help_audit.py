import re, sys
from pathlib import Path
ROOT = Path(r'D:/19426/桌面/NOVA_CN-main')

def parse_zh(path):
    out = {}
    key = None
    for raw in path.read_text(encoding='utf-8').splitlines():
        if not raw.strip():
            key = None
        elif raw.startswith('#') or raw.startswith('@'):
            continue
        elif raw.startswith('= '):
            if key is not None:
                out[key] = raw[2:].replace('\\n', '\n').replace('\\\\', '\\')
            key = None
        else:
            key = raw.replace('\\n', '\n').replace('\\\\', '\\')
    return out

tr = parse_zh(ROOT / 'cn' / 'lang' / 'zh.txt')
files = [
    ('pages.c', (ROOT / 'src' / 'pages.c').read_text(encoding='utf-8').splitlines()),
    ('g9menu.c', (ROOT / 'src' / 'g9menu.c').read_text(encoding='utf-8').splitlines()),
    ('g9menu.h', (ROOT / 'src' / 'g9menu.h').read_text(encoding='utf-8').splitlines()),
]
rows = []
for fn, lines in files:
    print('====', fn)
    for no, line in enumerate(lines, 1):
        if ('IT_' in line or fn.endswith('.h')) and not line.lstrip().startswith(('//', '*', '#define', '/*')):
            ss = re.findall(r'"(?:\\.|[^"\\])*"', line)
            if not ss:
                continue
            label = ss[0][1:-1]
            help_s = ss[-1][1:-1]
            # item rows have at least 15 fields; heuristic: last literal is help when it differs from first and not generic
            if len(ss) < 2 or label == help_s or help_s in ('Off','On','+','0','Open','Run'):
                continue
            zh = tr.get(help_s)
            if zh is None:
                zh = tr.get(help_s.replace('\\\\', '\\'))
            if zh is not None:
                rows.append((len(zh), fn, no, label, zh))
            else:
                rows.append((999, fn, no, label, 'MISSING :: ' + help_s))
for n, fn, no, label, zh in sorted(rows, reverse=True):
    print(f'{n:3} {fn}:{no} {label[:32]:32} :: {zh}')
