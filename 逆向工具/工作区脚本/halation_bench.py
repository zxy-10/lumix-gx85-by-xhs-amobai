import ctypes, os, time, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
old=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll'))
old.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; old.host_halation.restype=None
new=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll'))
new.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; new.host_halation.restype=None
w,h=4592,3448; hc=(h+1)//2; rng=np.random.default_rng(5)
A=(rng.random((h,w))*255).astype(np.uint8); C=(rng.random((hc,w))*255-128).astype(np.int8); D=np.empty_like(A); Dc=np.empty_like(C)
def old_run():
    y=0
    while y<h:
        bh=min(h//2,h-y); cy=y//2; ch=(bh+1)//2
        old.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,1,2,0,1 if y else 0)
        y+=bh
def new_run():
    y=0
    while y<h:
        bh=min(h//2,h-y); cy=y//2; ch=(bh+1)//2
        new.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
        y+=bh
for name,fn in (('old',old_run),('new',new_run)):
    ts=[]
    for _ in range(2):
        t0=time.perf_counter(); fn(); ts.append(time.perf_counter()-t0)
    print(name,'min',round(min(ts),4),'mean',round(sum(ts)/len(ts),4))
