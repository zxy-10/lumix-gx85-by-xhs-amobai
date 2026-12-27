import sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
b=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read()
base=0x20000
md=capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
def dis(addr,n=160):
    off=addr-base; print('---',hex(addr),'off',hex(off),'---')
    if off<0: print('negative'); return
    for i in md.disasm(b[off:off+n], addr): print(f'{i.address:08x}: {i.bytes.hex():<16} {i.mnemonic} {i.op_str}')
dis(0xe36c6, 180)
