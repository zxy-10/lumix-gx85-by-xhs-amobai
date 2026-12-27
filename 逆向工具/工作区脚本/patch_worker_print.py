p=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\worker_bands.py'
s=open(p,encoding='utf-8').read()
s=s.replace("    rq=struct.unpack('<22I', rd(R(UC_ARM_REG_R0),0x58)); st['bands'].append(rq); mu.reg_write(UC_ARM_REG_R0,1); mu.reg_write(UC_ARM_REG_PC,0xe3b57)",
"    rq=struct.unpack('<22I', rd(R(UC_ARM_REG_R0),0x58)); st['bands'].append(rq);\n    fullbase=R(UC_ARM_REG_R0)-0x13c\n    full=struct.unpack('<12I', rd(fullbase,48))\n    if len(st['bands'])<=2: print('  band',len(st['bands']),'h',rq[2],'st',rq[10],'A',hex(rq[5]),'Ac',hex(rq[6]),'D',hex(rq[12]),'full', [hex(x) for x in full[:7]])\n    mu.reg_write(UC_ARM_REG_R0,1); mu.reg_write(UC_ARM_REG_PC,0xe3b57)")
open(p,'w',encoding='utf-8').write(s)
