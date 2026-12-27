import sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
b=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read(); base=0x20000
md=capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
lines=[]
for i in md.disasm(b[0xe36c6-base:0xe3c20-base], 0xe36c6):
    lines.append(f'{i.address:08x}: {i.mnemonic} {i.op_str}')
for l in lines:
    if any(x in l for x in ('0x13c','0x130','0x134','0x138','0x140','0x34c','0x350','0x354','0x348','0x2e8','0x2ec','0x2f0','0x30c','0x318','0x31c')):
        print(l)
