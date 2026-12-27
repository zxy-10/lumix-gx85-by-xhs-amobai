import sys, pathlib
sys.path.insert(0, 'pylibs')
from capstone import *

def load(v='v12', name='program.plaintext.bin', base=None):
    d = pathlib.Path(fr'D:/19426/桌面/gx85/decrypted_{v}/{name}').read_bytes()
    if base is None: base = 0x20000 if name.startswith('program') else 0x920000
    return d, base

def dis(v, base_img, start, end, thumb=True):
    d, ib = load(v, base_img)
    off = start - ib
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM)
    md.detail = False
    for i in md.disasm(d[off:off + (end - start)], start):
        print(f'{i.address:08x}: {i.bytes.hex():12} {i.mnemonic:8} {i.op_str}')

if __name__ == '__main__':
    v = sys.argv[1]; img = sys.argv[2]; a = int(sys.argv[3], 0); b = int(sys.argv[4], 0)
    dis(v, img, a, b)
