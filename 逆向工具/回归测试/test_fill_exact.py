import ctypes, os, numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)); P=ctypes.c_void_p
old=ctypes.CDLL(os.path.join(HERE,'libg9g_b514.dll')); new=ctypes.CDLL(os.path.join(HERE,'libg9g_fill.dll'))
for l in (old,):
    for f in ('host_hal','host_glow'):
        getattr(l,f).argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    l.host_set_cfg.argtypes=[ctypes.c_int]*13
for f in ('host_hal_fill','host_glow_fill'):
    getattr(new,f).argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
new.host_set_cfg.argtypes=[ctypes.c_int]*13
w=320; stride=336; h=96; rng=np.random.default_rng(7)
A=np.zeros((h,stride),np.uint8); A[:,:w]=rng.integers(0,256,(h,w),dtype=np.uint8)
yy,xx=np.mgrid[0:h,0:w]; A[:h//2,:w]=np.clip(70+xx[:h//2]+yy[:h//2],0,255).astype(np.uint8)
A[::17,:]=255
tests=0
for fmt in (0,1):
    hc=h if fmt==0 else (h+1)//2
    C=np.zeros((hc,stride),np.int8)
    valid=C[:,:w].copy() if False else None
    if fmt==0:
        C[:,:w]=rng.integers(-128,128,(hc,w),dtype=np.int16).astype(np.int8)
    else:
        # real interleaved chroma: pairs Cb,Cr in each row, values within +/-120
        tmp=rng.integers(-180,181,(hc,w),dtype=np.int16)
        C[:,:w]=np.clip(tmp,-128,127).astype(np.int8)
        C[:,:w:2]=np.clip(rng.integers(-90,91,(hc,(w+1)//2),dtype=np.int16),-128,127).astype(np.int8)
        C[:,1:w:2]=np.clip(rng.integers(-90,91,(hc,w//2),dtype=np.int16),-128,127).astype(np.int8)
    for mode in ('hal','glow'):
        for amt,rn,df,co in ((0,0,0,0),(1,1,1,1),(2,2,2,2)):
            cfg=[1,1,1 if mode=='glow' else 0,amt,rn,df,co,1 if mode=='hal' else 0,amt,rn,df,co,0]
            for bw in (0,1):
                cfg[-1]=bw; old.host_set_cfg(*cfg); new.host_set_cfg(*cfg)
                for bands in ([h],[h//2,h//2]):
                    D=np.empty_like(A); D[:]=0xA5; Dc=np.empty_like(C); Dc[:]=0x5A
                    Dold=A.copy(); Dcold=C.copy()
                    y=0
                    for bh in bands:
                        if mode=='hal':
                            old.host_hal(A[y:].ctypes.data,C[y//2 if fmt else y:].ctypes.data,Dold[y:].ctypes.data,Dcold[y//2 if fmt else y:].ctypes.data,w,bh,stride,fmt,2,bw,y,h)
                            new.host_hal_fill(A[y:].ctypes.data,C[y//2 if fmt else y:].ctypes.data,D[y:].ctypes.data,Dc[y//2 if fmt else y:].ctypes.data,w,bh,stride,fmt,2,bw,y,h)
                        else:
                            old.host_glow(A[y:].ctypes.data,C[y//2 if fmt else y:].ctypes.data,Dold[y:].ctypes.data,Dcold[y//2 if fmt else y:].ctypes.data,w,bh,stride,fmt,2,bw,y,h)
                            new.host_glow_fill(A[y:].ctypes.data,C[y//2 if fmt else y:].ctypes.data,D[y:].ctypes.data,Dc[y//2 if fmt else y:].ctypes.data,w,bh,stride,fmt,2,bw,y,h)
                        y+=bh
                    tests+=1
                    if not np.array_equal(Dold,D) or not np.array_equal(Dcold,Dc):
                        print('DIFF',fmt,mode,amt,bw,bands,'Ydif',np.count_nonzero(Dold!=D),'Cdif',np.count_nonzero(Dcold!=Dc)); raise SystemExit(1)
print('fused fill vs baseline copy+kernel: exact over',tests,'image/config/band cases')
