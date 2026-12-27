import re
p=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\worker_bands.py'
s=open(p,encoding='utf-8').read()
s=s.replace("    call(0xe36c6,Q+4)\n    return st['bands']","    try:\n        call(0xe36c6,Q+4)\n    except Exception as e:\n        print('  ERR',type(e).__name__,e,'pc',hex(mu.reg_read(UC_ARM_REG_PC)),'lr',hex(mu.reg_read(UC_ARM_REG_LR)),'sp',hex(mu.reg_read(UC_ARM_REG_SP)),'r0',hex(mu.reg_read(UC_ARM_REG_R0)))\n        raise\n    return st['bands']")
open(p,'w',encoding='utf-8').write(s)
