import sys, struct
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
base=0xd20000
pb=open(r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin','rb').read()
md=capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
def dis(addr,n=160):
    off=addr-base
    print('--- dis',hex(addr),'---')
    for i in md.disasm(pb[off:off+n], addr):
        print(f'{i.address:08x}: {i.bytes.hex():<16} {i.mnemonic} {i.op_str}')
# disassemble around literal ref to extension table
dis(0xd399e0, 220)
# scan for code references to tables
for target in (0x106ec10,0x106f4f4,0x1037dd4,0x1037de4,0x1037e04):
    pat=struct.pack('<I',target)
    locs=[m for m in range(len(pb)) if pb.startswith(pat,m)]
    print('TABLE',hex(target),'refs',[hex(base+l) for l in locs[:20]])
