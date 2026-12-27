import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'opt','ring2_o0i0_noscr.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h):
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
for R in (12,40,80,150):
    for val in (220,255):
        A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-540)**2<=R*R]=val
        D,_=run(A,A*0+C,w,h) if False else run(A,C,w,h); dy=D.astype(int)-A.astype(int)
        center=float(dy[rad<R-2].mean()) if R>4 else 0
        ringmax=0; ringr=0
        for r in range(R, R+160,4):
            m=(rad>=r)&(rad<r+4); v=float(dy[m].mean())
            if v>ringmax: ringmax=v; ringr=r
        # center peak anywhere inside
        cpeak=float(dy[rad<R].max()) if R>0 else 0
        print('R',R,'val',val,'center mean',round(center,2),'center max',round(cpeak,2),'ring peak',round(ringmax,2),'at r',ringr,'ratio ring/center',round(ringmax/center,1) if center>0 else 'inf')
