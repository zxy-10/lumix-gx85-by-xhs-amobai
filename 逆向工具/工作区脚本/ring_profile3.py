import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
libs={cfg:ctypes.CDLL(os.path.join(WS,f'opt/ring3_{cfg}.dll')) for cfg in ('A','B')}
for d in libs.values(): d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(d,A,C,w,h):
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
for R,val in ((12,255),(40,220),(80,220),(150,220)):
    A=np.full((h,w),16,np.uint8); A[rad<=R]=val
    print('=== R',R,'val',val)
    for cfg,d in libs.items():
        D,_=run(d,A,C,w,h); dy=D.astype(int)-A.astype(int)
        prof=[]
        for r in range(0,min(260,R+180),8):
            m=(rad>=r)&(rad<r+8); prof.append((r,round(float(dy[m].mean()),2)))
        print(cfg,prof)
