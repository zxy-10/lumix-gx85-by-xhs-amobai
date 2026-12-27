import ctypes, numpy as np, os
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b369.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; A=np.zeros((h,w),np.uint8); A[440:640,860:1060]=255; C=np.zeros((h,w),np.int8)
def run(A,C,fmt=0,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y:].ctypes.data,D[y:].ctypes.data,Dc[y:].ctypes.data,w,h//2,w,fmt,1,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,1,0,0,h)
    return D,Dc
D,Dc=run(A,C)
def dec(y,c):
    cb=np.repeat(c[:,0::2].astype(np.float32),2,1)[:h,:w]; cr=np.repeat(c[:,1::2].astype(np.float32),2,1)[:h,:w]; yy=y.astype(np.float32); return np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1)
src=dec(A,C); out=dec(D,Dc)
for dist in (5,20,40):
    dl=out[540,1060+dist]-src[540,1060+dist]; print('d',dist,'ratio',round(float(dl[1]/dl[0]),3),round(float(dl[2]/dl[0]),3),'delta',np.round(dl,1).tolist())
print('core',np.round(out[540,960],1).tolist(),'maxYdelta',int((D.astype(int)-A.astype(int)).max()))
# visual render fmt0 photo with b369
ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')).convert('YCbCr')); hh,ww=ycc.shape[:2]; Ap=np.ascontiguousarray(ycc[:,:,0].copy()); Cp=np.empty((hh,ww),np.int8); Cp[:,0::2]=(ycc[:,::2,1].astype(np.int16)-128).astype(np.int8); Cp[:,1::2]=(ycc[:,::2,2].astype(np.int16)-128).astype(np.int8); Dp=Ap.copy(); Dcp=Cp.copy()
for y in (0,hh//2): d.host_halation(Ap[y:].ctypes.data,Cp[y:].ctypes.data,Dp[y:].ctypes.data,Dcp[y:].ctypes.data,ww,hh//2,ww,0,1,0,y,hh)
cb=np.repeat(Dcp[:,0::2].astype(np.float32),2,1)[:hh,:ww]; cr=np.repeat(Dcp[:,1::2].astype(np.float32),2,1)[:hh,:ww]; yy=Dp.astype(np.float32); rgb=np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8); Image.fromarray(rgb).resize((1400,int(1400*hh/ww))).save(os.path.join(WS,'b369_photo.jpg'),quality=86)
