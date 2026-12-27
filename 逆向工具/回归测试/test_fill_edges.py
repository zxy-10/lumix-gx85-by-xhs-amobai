"""Exhaustive small-shape byte comparison: original cpy+kernel (b514 DLL) vs fused fill (b517 DLL)."""
import ctypes, os, itertools, numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)); P=ctypes.c_void_p
old=ctypes.CDLL(os.path.join(HERE,'libg9g_b514.dll')); new=ctypes.CDLL(os.path.join(HERE,'libg9g_fill.dll'))
SIG=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
for f in ('host_hal','host_glow','host_hal_fill','host_glow_fill'):
    (new if f.endswith('_fill') else old).__getattr__(f).argtypes=SIG
new.host_set_cfg.argtypes=[ctypes.c_int]*13; old.host_set_cfg.argtypes=[ctypes.c_int]*13
rng=np.random.default_rng(515); cases=0
for w,pad in [(16,0),(30,1),(32,3),(34,0),(63,5),(64,0),(130,7)]:
    st=w+pad
    for h in [3,5,16,31,32,33,48,65,97]:
        A=np.zeros((h,st),np.uint8); A[:,:w]=rng.integers(0,256,(h,w),dtype=np.uint8)
        yy,xx=np.mgrid[0:h,0:w]; A[:max(1,h//2),:w]=np.clip(90+2*xx[:max(1,h//2)]+yy[:max(1,h//2)],0,255).astype(np.uint8); A[::7,:]=255
        for fmt in (0,1):
            hc=h if fmt==0 else (h+1)//2
            C=np.zeros((hc,st),np.int8); tmp=rng.integers(-90,91,(hc,w),dtype=np.int16); C[:,:w]=tmp.astype(np.int8)
            for mode in ('hal','glow'):
                cfg=[1,1,1 if mode=='glow' else 0,2,2,2,2,1 if mode=='hal' else 0,2,2,2,2,0]
                old.host_set_cfg(*cfg); new.host_set_cfg(*cfg)
                for bw in (0,1):
                    cfg[-1]=bw; old.host_set_cfg(*cfg); new.host_set_cfg(*cfg)
                    # Camera hands whole bands / even-height split bands; keep both plane pointers aligned.
                    bandplans=[[h]]
                    if h>=6 and h%2==0: bandplans += [[h//2,h-h//2],[2,h-2],[h-2,2]]
                    for bands in bandplans:
                        D=np.full_like(A,0xA5); Dc=np.full_like(C,0x5A); Do=A.copy(); Dco=C.copy(); y=0
                        for bh in bands:
                            c0=y if fmt==0 else y//2
                            if mode=='hal':
                                old.host_hal(A[y:].ctypes.data,C[c0:].ctypes.data,Do[y:].ctypes.data,Dco[c0:].ctypes.data,w,bh,st,fmt,2,bw,y,h)
                                new.host_hal_fill(A[y:].ctypes.data,C[c0:].ctypes.data,D[y:].ctypes.data,Dc[c0:].ctypes.data,w,bh,st,fmt,2,bw,y,h)
                            else:
                                old.host_glow(A[y:].ctypes.data,C[c0:].ctypes.data,Do[y:].ctypes.data,Dco[c0:].ctypes.data,w,bh,st,fmt,2,bw,y,h)
                                new.host_glow_fill(A[y:].ctypes.data,C[c0:].ctypes.data,D[y:].ctypes.data,Dc[c0:].ctypes.data,w,bh,st,fmt,2,bw,y,h)
                            y+=bh
                        cases+=1
                        if not np.array_equal(Do,D) or not np.array_equal(Dco,Dc):
                            print('DIFF',w,pad,h,fmt,mode,bw,bands,'Y',np.count_nonzero(Do!=D),'C',np.count_nonzero(Dco!=Dc))
                            print(' C got',Dc.tolist()); print(' C old',Dco.tolist()); raise SystemExit(1)
print('all',cases,'edge/multi-band cases byte-identical')
