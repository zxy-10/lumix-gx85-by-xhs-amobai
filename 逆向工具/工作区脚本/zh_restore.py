import os
loc = r'D:\19426\桌面\NOVA_CN-main'
zipdir = r'D:\19426\MyDocuments\deepseek-harness\default-workspace\nova-b346-extract\NOVA-b346-固件与源码\源码'

def unesc(s):
    return s.replace('\\n', '\n').replace('\\\\', '\\')

def esc(s):
    return s.replace('\\', '\\\\').replace('\n', '\\n')

def parse(path):
    tr, key = {}, None
    raw_lines = []
    for raw in open(path, encoding='utf-8'):
        line = raw.rstrip('\n')
        raw_lines.append(line)
        if not line.strip():
            key = None; continue
        if line.startswith('#') or line.startswith('@'):
            continue
        if line.startswith('= '):
            if key is not None:
                tr[key] = unesc(line[2:]); key = None
            continue
        key = unesc(line)
    return tr, raw_lines

l, l_lines = parse(os.path.join(loc, 'cn', 'lang', 'zh.txt'))
z, z_lines = parse(os.path.join(zipdir, 'cn', 'lang', 'zh.txt'))
used = [
    'Exposure comp. in M',
    'Grain: firmware bytes differ, left off',
    'Hold MENU',
    'Image-engine hook site not as expected: live features off',
    'LIVE LUT',
    'LOADS LIVE',
    'Language',
    'Limit check not as expected: left alone',
    'Loaded',
    'Lumix grain: firmware bytes differ, Rough grain used',
    'Open NOVA with',
    'ROLLEI',
    'Rating',
    'Red frame while recording',
    'Remove 29:59 limit',
    'Saved NOVA',
    'Start-up indicator',
    'Status chip in live view',
    'Touch control',
    'Touch hook site not as expected',
    'Try live',
    'VLogL',
    'restore default',
    'Starred',
]
missing = [k for k in used if k not in l]
absent_from_zip = [k for k in used if k not in z]
print('to add:', len(missing), 'absent from zip:', absent_from_zip)
assert not absent_from_zip
add = []
for k in missing:
    assert '\n' not in k and '\\' not in k, repr(k)
    add.append(k)
    add.append('= ' + z[k])
p = os.path.join(loc, 'cn', 'lang', 'zh.txt')
with open(p, 'a', encoding='utf-8', newline='\n') as f:
    f.write('\n# b354: translations restored from b346 zh.txt (the b333 prune dropped these still-used strings)\n')
    for line in add:
        f.write(line + '\n')
print('appended', len(missing), 'entries')
# verify reload
l2, _ = parse(p)
print('local entries now', len(l2), 'missing now', [k for k in used if k not in l2])
