import ctypes, os, time, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
old=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); old.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]
new=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll')); new.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
w,h=4592,3448; hc=(h+1)//2; rng=np.random.default_rng(5)
for name,A in (('random',(rng.random((h,w))*255).astype(np.uint8)),('dark',np.full((h,w),20,np.uint8))):
    C=(rng.random((hc,w))*255-128).astype(np.int8) if name=='random' else np.zeros((hc,w),np.int8)
    if name=='dark':
        yy,xx=np.mgrid[0:h,0:w]
        for cx,cy in ((w//3,h//3),(w//2,h//2),(w*2//3,h*2//3)):
            m=((xx-cx)**2+(yy-cy)**2)<=30*30; A[m]=255
    D=np.empty_like(A); Dc=np.empty_like(C)
    for label,fn in (('old',lambda: [old.host_halation(A[y:].ctypes.data,C[(y//2):((min(h//2,h-y)+1)//2)].ctypes.data,D[y:].ctypes.data,Dc[(y//2):((min(h//2,h-y)+1)//2)].ctypes.data,w,min(h//2,h-y),w,1,2,0,1 if y else 0) for y in (0,h//2)]),('new',lambda: [new.host_halation(A[y:].ctypes.data,C[(y//2):((min(h//2,h-y)+1)//2)].ctypes.data,D[y:].ctypes.data,Dc[(y//2):((min(h//2,h-y)+1)//2)].ctypes.data,w,min(h//2,h-y),w,1,2,0,y,h,A.ctypes.data,C.ctypes.data) for y in (0,h//2)])):
        ts=[]
        for _ in range(2):
            t0=time.perf_counter(); fn(); ts.append(time.perf_counter()-t0)
        print(name,label,'min',round(min(ts),4))
