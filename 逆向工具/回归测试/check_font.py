import re
s = open(r'D:/19426/桌面/NOVA_CN-main/src/minihud.c', encoding='utf-8').read()
c = re.search(r'MH_CHARS\[\] = "([^"]+)"', s).group(1)
r = re.search(r'MH_GLYPH\[\]\[5\] = \{(.*?)\n\};', s, re.S).group(1)
rows = [[int(x) for x in m.split(',')] for m in re.findall(r'\{([0-9,]+)\}', r)]
print(len(c), len(rows))
for i, ch in enumerate(c):
    print(i, repr(ch), rows[i])
