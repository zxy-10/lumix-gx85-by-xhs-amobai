import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
libs={}
for cfg in ('o2i1_noscr','o1i1_noscr','o1i0_noscr','o2i0_noscr','o2i1_scr'):
    d=ctypes.CDLL(os.path.join(WS,f'opt/ring2_{cfg}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; libs[cfg]=d
def run(d,A,C,w,h,fmt=1,bands=True,level=2):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2); d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
for cfg,d in libs.items():
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-540)**2<=12*12]=255
    D,Dc=run(d,A,C,w,h); dy=D.astype(int)-A.astype(int)
    prof=[]
    for r in range(0,160,4):
        m=(rad>=r)&(rad<r+4); prof.append((r,round(float(dy[m].mean()),2)))
    center=float(dy[(rad<12)].mean()); peak=max(prof,key=lambda t:t[1]);
    # center ratio using mean Yadd inside disk
    print(cfg,'max',int(dy.max()),'center',round(center,2),'peak',peak,'ratio ring/center',round(peak[1]/center,1) if center>0 else 'inf','profile',prof[:16])
# real photos
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for n in ('P1170090.JPG','P1170091.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
    print('---',n)
    for cfg,d in libs.items():
        D,Dc=run(d,A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(cfg,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
        if cfg in ('o1i1_noscr','o1i0_noscr','o2i1_scr'):
            Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*hh/ww))).save(os.path.join(WS,f'ring_{cfg}_{n[5:8]}.jpg'),quality=86)
