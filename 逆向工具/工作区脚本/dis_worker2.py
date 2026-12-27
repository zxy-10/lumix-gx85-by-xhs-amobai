import sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
b=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read(); base=0x20000
md=capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
for a,n in ((0xe38e0,140),(0xe3a60,120),(0xe3b30,60)):
    print('---',hex(a),'---')
    for i in md.disasm(b[a-base:a-base+n], a): print(f'{i.address:08x}: {i.bytes.hex():<16} {i.mnemonic} {i.op_str}')
