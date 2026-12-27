import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'opt','gw160.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,2,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
A=np.full((h,w),16,np.uint8); A[rad<=8]=255; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); prof=[]; pk=0;pkr=0
for r in range(0,80,4):
    m=(rad>=r)&(rad<r+4); v=float(dy[m].mean()); prof.append((r,round(v,1)))
    if v>pk: pk=v;pkr=r
print('point peak',pkr,round(pk,1),'profile',prof)
Image.fromarray(np.clip(dy[460:620,880:1040]*6,0,255).astype(np.uint8)).resize((320,320),Image.Resampling.NEAREST).save(os.path.join(WS,'shape_gw160.png'))
for val in (190,230,255):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=val; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,160,4)); center=float(dy[rad<38].mean()); print('R40 val',val,'ring',round(peak,2),'center',round(center,2))
for val in (200,230,255):
    for name,cy in (('above',470),('straddle',540),('below',610)):
        A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=val; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); print('val',val,name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
