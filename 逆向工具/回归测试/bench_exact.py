import ctypes, os, sys, time, hashlib
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__))
P=ctypes.c_void_p

def load(name):
    lib=ctypes.CDLL(os.path.join(HERE,name))
    lib.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    lib.host_chroma.argtypes=[P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint]
    for f in ('host_hal','host_glow'):
        getattr(lib,f).argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    lib.host_stamp.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]
    lib.host_set_cfg.argtypes=[ctypes.c_int]*13
    return lib

def h(*a):
    hh=hashlib.sha256()
    for x in a: hh.update(memoryview(np.ascontiguousarray(x)).cast('B'))
    return hh.hexdigest()[:16]

def run(lib,reps=1):
    w,hg=1920,1080
    yy,xx=np.mgrid[0:hg,0:w]
    # Gradients + hard highlights + dark, skin-like coloured chroma.
    A=np.clip(35+0.09*xx+0.05*yy+50*np.sin(xx/57.0)*np.cos(yy/41.0),0,255).astype(np.uint8)
    for cx,cy,r in ((450,240,55),(1100,400,80),(1500,800,38)):
        m=((xx-cx)**2+(yy-cy)**2)<=r*r; A[m]=255
    hc=hg
    C=np.empty((hc,w,2),np.int8); C[:,:,0]=((xx[::1,:]*0.09-50)//1).astype(np.int8); C[:,:,1]=((yy[:,::1]*0.08-36)//1).astype(np.int8)
    out={}; times={}
    def bench(name,fn,key,arrays):
        fn(); t=time.perf_counter(); ok=True
        for _ in range(reps):
            try: fn()
            except Exception as e: print('ERR',name,e); ok=False; break
        if not ok: return
        dt=(time.perf_counter()-t)*1000/reps
        if key not in out: out[key]=[h(*arrays),dt]
        else:
            if out[key][0]!=h(*arrays): out[key][0]='DIFF-'+h(*arrays)
            out[key][1]=min(out[key][1],dt)
    # Grain, luma variants
    for sz in (0,1,2):
        D=np.empty_like(A); lib.host_set_cfg(sz,1,0,1,1,1,1,0,1,1,1,1,0)
        bench(f'grain-sz{sz}',lambda D=D:lib.host_band(A.ctypes.data,D.ctypes.data,w,hg,w,2,3,0x12345678,1),f'grain-sz{sz}',[D])
    # Chroma grain
    Dc=np.empty_like(C); lib.host_set_cfg(1,1,0,1,1,1,1,0,1,1,1,1,0)
    bench('chroma',lambda:lib.host_chroma(A.ctypes.data,C.ctypes.data,Dc.ctypes.data,w,hg,w,0,3,3,0x12345678),'chroma',[Dc])
    # glow/halation: camera rough result in D/Dc starts as A/C; call in place.
    for mode in ('glow','hal'):
        for amt,rng,diff,col in ((0,0,0,0),(1,1,1,1),(2,2,2,2)):
            lib.host_set_cfg(1,1,1 if mode=='glow' else 0,amt,rng,diff,col,1 if mode=='hal' else 0,amt,rng,diff,col,0)
            D=A.copy(); Dc=C.copy()
            fn=getattr(lib,'host_glow' if mode=='glow' else 'host_hal')
            bench(f'{mode}-{amt}',lambda fn=fn,D=D,Dc=Dc:fn(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,hg,w,0,2 if mode=='hal' else 2,0,0,hg),f'{mode}-{amt}',[D,Dc])
    # date both styles, format0 and format1 (2-row chroma) on tiny location only
    for fmt in (0,1):
        for style in (1,2):
            try:
                hh=hg if fmt==0 else (hg+1)//2
                D=A.copy(); Dc=C[:hh].copy()
                kw=(fmt,1920,1080,0,style,2026,12,17)
                bench(f'stamp-f{fmt}-s{style}',lambda D=D,Dc=Dc:lib.host_stamp(D.ctypes.data,Dc.ctypes.data,w,hg,w,*kw),f'stamp-f{fmt}-s{style}',[D,Dc])
            except Exception as e: print('ERR',fmt,style,e)
    return out

if __name__=='__main__':
    lib=load(sys.argv[1]); reps=int(sys.argv[2]) if len(sys.argv)>2 else 1
    r=run(lib,reps)
    for k,v in r.items(): print(f'{k:18} {v[0]} {v[1]:.1f} ms')
