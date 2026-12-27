import sys, struct, ctypes, os
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace\pylibs')
from unicorn import *
from unicorn.arm_const import *
from unicorn.arm_const import UC_ARM_REG_C1_C0_2, UC_ARM_REG_FPEXC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_LR, UC_ARM_REG_PC
base=0x20000
prog=open(r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin','rb').read()
mu=Uc(UC_ARCH_ARM, UC_MODE_THUMB); mu.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A15)
mu.reg_write(UC_ARM_REG_C1_C0_2, mu.reg_read(UC_ARM_REG_C1_C0_2) | (0xf << 20)); mu.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
LOW=ctypes.create_string_buffer(0x8000000); mu.mem_map_ptr(0, 0x8000000, UC_PROT_ALL, LOW)
mu.mem_write(0x20000, prog)
RET=0xfff00000; mu.mem_map(RET, 0x1000)
R=lambda r: mu.reg_read(r)
def rd(a,n): return bytes(mu.mem_read(a,n))
def w32(a,v): mu.mem_write(a, struct.pack('<I',v&0xffffffff))
def ret(v=0): mu.reg_write(UC_ARM_REG_R0,v&0xffffffff); mu.reg_write(UC_ARM_REG_PC,R(UC_ARM_REG_LR))
def h_alloc():
    n=min(R(UC_ARM_REG_R1),0x1000000); a=mu.reg_read(UC_ARM_REG_R4) if False else 0
    return 0
# We'll copy alloc setup from emu
FAKE=0x05a40000; VT=FAKE+0x100; F_INFO=FAKE+0x210; F_REL=FAKE+0x200; RAWS=0x0b800000
# map 0x08000000.. and 0x0a000000.. areas
try: mu.mem_map(0x08000000, 0x08000000)
except Exception: pass
mu.mem_write(F_REL,b'\x70\x47'); mu.mem_write(F_INFO,b'\x70\x47'); w32(VT+4,F_REL|1); w32(VT+0xc,F_INFO|1)
st={}
def reset_alloc(): st.update(bump=0x08000000, objs={}, n=0, bands=[])
def h_alloc():
    o=FAKE+0x400+0x10*st['n']; st['n']+=1; a=st['bump']; n_=min(R(UC_ARM_REG_R1),0x1000000)
    st['bump']=(a+n_+0xffff)&~0xffff; w32(o,VT); st['objs'][o]=(a,R(UC_ARM_REG_R1)); ret(o)
def h_info():
    a,n=st['objs'][R(UC_ARM_REG_R0)]; w32(R(UC_ARM_REG_R1),n); w32(R(UC_ARM_REG_R1)+4,a); ret(0)
def h_m2m(): ret(0)
def h_entry():
    rq=struct.unpack('<22I', rd(R(UC_ARM_REG_R0),0x58)); st['bands'].append(rq);
    fullbase=R(UC_ARM_REG_R0)-0x13c
    full=struct.unpack('<12I', rd(fullbase,48))
    if len(st['bands'])<=2: print('  band',len(st['bands']),'h',rq[2],'st',rq[10],'A',hex(rq[5]),'Ac',hex(rq[6]),'D',hex(rq[12]),'full', [hex(x) for x in full[:7]])
    mu.reg_write(UC_ARM_REG_R0,1); mu.reg_write(UC_ARM_REG_PC,0xe3b57)
extra={0xe3c32:h_alloc, F_INFO:h_info, 0xe3e0e:h_m2m, 0x202a70:lambda:ret(0), 0x202afc:lambda:ret(0), 0x30fec:lambda:ret(0),
       0x2f86e:lambda:ret(0), 0x20bb2:lambda:ret(0), 0x2ce18:lambda:ret(0), 0x2e6f0:lambda:(w32(R(UC_ARM_REG_R0),58),ret(0)), 0xe3b52:h_entry}
hs=[]
for a,f in extra.items():
    hs.append(mu.hook_add(UC_HOOK_CODE, lambda mu,addr,size,user,f=f: f(), begin=a,end=a))
def call(addr, r0, stack=0x05a00000):
    mu.reg_write(UC_ARM_REG_R0,r0); mu.reg_write(UC_ARM_REG_LR,RET|1); mu.reg_write(UC_ARM_REG_SP,stack); mu.reg_write(UC_ARM_REG_PC,addr|1)
    mu.emu_start(addr|1, RET, count=20000000)
def worker(W,H,fmt=1,ST=None):
    if ST is None: ST=(W+15)&~15
    reset_alloc(); Q=0x05a50000; RQ=Q+0x10
    req=[fmt,W,H,ST,ST,0x0a000000,0x0a000000+ST*H,fmt,W,H,ST,ST,0x0a800000,0x0a800000+ST*H,1,0,0,0,0,0,2,0]
    mu.mem_write(RQ, struct.pack('<22I',*req)); w32(Q,1); w32(Q+4,RQ)
    try:
        call(0xe36c6,Q+4)
    except Exception as e:
        print('  ERR',type(e).__name__,e,'pc',hex(mu.reg_read(UC_ARM_REG_PC)),'lr',hex(mu.reg_read(UC_ARM_REG_LR)),'sp',hex(mu.reg_read(UC_ARM_REG_SP)),'r0',hex(mu.reg_read(UC_ARM_REG_R0)))
        raise
    return st['bands']
for W,H in ((4592,64),(1920,1080),(4592,3448),(4592,2584),(3328,2496)):
    try:
        bs=worker(W,H)
        print(W,H,'bands',len(bs),'hs',[b[2] for b in bs],'ws',[b[1] for b in bs])
    except Exception as e:
        print(W,H,'ERR',type(e).__name__,e)


