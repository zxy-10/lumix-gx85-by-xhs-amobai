import sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
b=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read(); base=0x20000
md=capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
for i in md.disasm(b[0xe37a0-base:0xe3940-base], 0xe37a0): print(f'{i.address:08x}: {i.bytes.hex():<16} {i.mnemonic} {i.op_str}')
