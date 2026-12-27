import struct,sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
import capstone
b=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read(); base=0x20000
md=capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB); md.detail=True
for ins in md.disasm(b[0xe3760-base:0xe3768-base], 0xe3760):
    print(hex(ins.address),ins.mnemonic,ins.op_str)
    for op in ins.operands:
        if op.type==capstone.arm.ARM_OP_MEM:
            # pc-relative
            target=ins.address+4+op.mem.disp
            print(' mem base',op.mem.base,'disp',hex(op.mem.disp),'target',hex(target))
            if target-base>=0:
                val=struct.unpack_from('<I',b,target-base)[0]; print(' literal',hex(val))
                if val-base>=0:
                    print(' value at +0xce',struct.unpack_from('<H',b,val-base+0xce)[0])
