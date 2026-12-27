import re, ast
from pathlib import Path
root=Path(r'D:/19426/桌面/NOVA_CN-main/src')
labels=set(); helps=set()
for fn in ['pages.c','g9menu.c','g9menu.h']:
    for line in (root/fn).read_text(encoding='utf-8').splitlines():
        if 'IT_' in line or fn.endswith('.h'):
            ss=re.findall(r'"(?:\\.|[^"\\])*"',line)
            if len(ss)>=2:
                labels.add(ss[0][1:-1]); helps.add(ss[-1][1:-1])
mod=Path('analysis_hud/retune_zh.py').read_text(encoding='utf-8')
start=mod.index('NEW = {'); end=mod.index('\n}\n',start)
d=ast.literal_eval(mod[start+6:end+2])
print('wrong label-key count', len([k for k in d if k in labels and k not in helps]))
for k in d:
    if k in labels and k not in helps: print('WRONG', repr(k))
print('--- actual help strings for those labels ---')
for fn in ['pages.c','g9menu.c','g9menu.h']:
    for no,line in enumerate((root/fn).read_text(encoding='utf-8').splitlines(),1):
        if 'IT_' in line or fn.endswith('.h'):
            ss=re.findall(r'"(?:\\.|[^"\\])*"',line)
            if len(ss)>=2 and ss[0][1:-1] in d and ss[0][1:-1] not in helps:
                print(f'{fn}:{no} {ss[0]} => {ss[-1]}')
