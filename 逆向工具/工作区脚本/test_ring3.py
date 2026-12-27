import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
libs={}
for cfg in ('A','B','C','D'):
    d=ctypes.CDLL(os.path.join(WS,f'opt/ring3_{cfg}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; libs[cfg]=d
def run(d,A,C,w,h,fmt=1,level=2):
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2); d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    return D,Dc
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
# threshold response for R40 disk, variant B/C
print('--- threshold R40')
for val in (175,186,195,210,230,255):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=val
    line=[]
    for cfg in ('B','C'):
        D,_=run(libs[cfg],A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,140,4)); center=float(dy[rad<38].mean()); line.append((cfg,round(peak,2),round(center,2)))
    print('val',val,line)
# R40 val220 center/ring for variants A/B
for cfg in ('A','B'):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=220; D,_=run(libs[cfg],A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,140,4)); center=float(dy[rad<38].mean()); print('R40 val220',cfg,'peak',round(peak,2),'center',round(center,2),'ratio',round(peak/center,1) if center>0 else 'inf')
# photos for B/C
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
    print('---',n)
    for cfg in ('B','C'):
        D,Dc=run(libs[cfg],A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(cfg,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
        Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*hh/ww))).save(os.path.join(WS,f'ring3_{cfg}_{n[5:8]}.jpg'),quality=86)
# RGB ratio for B at ring point
A=np.full((h,w),16,np.uint8); A[rad<=12]=255; D,Dc=run(libs['B'],A,C,w,h); dy=D.astype(int)-A.astype(int); y0=540; x=960+24; hy=int(dy[y0,x]); p=x//2; cb=int(Dc[y0//2,2*p]); cr=int(Dc[y0//2,2*p+1]); Y=16+hy; R=Y+1.402*cr; G=Y-0.344136*cb-0.714136*cr; B=Y+1.772*cb; print('B ring pixel hy',hy,'dRGB',round(R-16,1),round(G-16,1),round(B-16,1),'ratio',round((G-16)/(R-16),2),round((B-16)/(R-16),2))
