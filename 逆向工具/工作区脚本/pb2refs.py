import sys, struct
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB
base=0xd20000
pb=open(r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin','rb').read()
# string addresses: find all ASCII strings starting with backslash in media region and nearby
for target_off in (0x318136,0x318160,0x3181a8,0x3181d2,0x3181fc,0x318243,0x318273,0x318299,0x3183f8):
    addr=base+target_off
    pat=struct.pack('<I',addr)
    locs=[m for m in range(len(pb)) if pb.startswith(pat,m)]
    print('TARGET',hex(addr),'off',hex(target_off),'refs',[hex(base+l) for l in locs[:20]])
    for l in locs[:4]:
        # show 32 bytes around literal occurrence
        s=max(0,l-24); e=min(len(pb),l+16)
        print('  at',hex(base+l),':',pb[s:e].hex(' '))
