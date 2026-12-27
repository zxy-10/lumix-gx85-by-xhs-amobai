import ctypes, os, time, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll'))
P=ctypes.c_void_p
lib.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; lib.host_band.restype=ctypes.c_int
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None
lib.host_chroma.argtypes=[P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint]; lib.host_chroma.restype=None
lib.host_set_cfg.argtypes=[ctypes.c_int]*5; lib.host_set_cfg.restype=None
w,h=4592,3448
rng=np.random.default_rng(1)
A=(rng.random((h,w))*255).astype(np.uint8)
C=np.zeros((h,w,2),np.int8)
D=np.empty_like(A); Dc=np.empty_like(C)
def t(name,fn,n=2):
    fn(); ts=[]
    for _ in range(n):
        t0=time.perf_counter(); fn(); ts.append(time.perf_counter()-t0)
    print(f'{name}: min {min(ts):.3f}s mean {sum(ts)/len(ts):.3f}s')
for sz in (0,1,2):
    lib.host_set_cfg(0,sz,1,0,0)
    t(f'grain step1 size{sz}', lambda: lib.host_band(A.ctypes.data,D.ctypes.data,w,h,w,2,3,12345,1))
lib.host_set_cfg(0,1,1,0,0)
t('grain step2', lambda: lib.host_band(A.ctypes.data,D.ctypes.data,w,h,w,2,3,12345,2))
t('chroma', lambda: lib.host_chroma(A.ctypes.data,C.ctypes.data,Dc.ctypes.data,w,h,w,0,2,3,12345))
# halation on same image (random bright has heavy halation)
for lvl in (1,2,3):
    t(f'halation lvl{lvl}', lambda lvl=lvl: lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,0,lvl,0,0), n=2)
