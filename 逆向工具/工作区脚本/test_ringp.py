import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32); return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for cfg in ('P1','P2','P3','P4'):
    d=ctypes.CDLL(os.path.join(WS,f'opt/ringp_{cfg}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    def run(A,C,w,h):
        D=A.copy(); Dc=C.copy(); hb=h//2
        for y in (0,hb):
            bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
        return D,Dc
    w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int); A=np.full((h,w),16,np.uint8); A[rad<=8]=255; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); prof=[]
    for r in range(0,80,4):
        m=(rad>=r)&(rad<r+4); prof.append((r,round(float(dy[m].mean()),1)))
    print(cfg,'point prof',prof)
    for n in ('P1170090.JPG','P1170091.JPG'):
        ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8); D,Dc=run(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(' ',n,'max',int(dy.max()),'frac',round(float((dy>2).mean()),3)); Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*hh/ww))).save(os.path.join(WS,f'ringp_{cfg}_{n[5:8]}.jpg'),quality=86)
