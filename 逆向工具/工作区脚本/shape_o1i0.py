import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-540)**2<=8*8]=255; rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
for name,dll in (('o1i0','opt/ring2_o1i0_noscr.dll'),('o2i0','opt/ring2_o2i0_noscr.dll'),('o0i1','opt/ring2_o0i1_noscr.dll')):
    d=ctypes.CDLL(os.path.join(WS,dll)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    dy=D.astype(int)-A.astype(int); prof=[]; pk=0;pkr=0
    for r in range(0,80,4):
        m=(rad>=r)&(rad<r+4); v=float(dy[m].mean()); prof.append((r,round(v,1)))
        if v>pk: pk=v;pkr=r
    print(name,'peak',pkr,round(pk,1),'prof',prof[:16])
    Image.fromarray(np.clip(dy[460:620,880:1040]*8,0,255).astype(np.uint8)).resize((320,320),Image.Resampling.NEAREST).save(os.path.join(WS,f'shape_{name}.png'))
