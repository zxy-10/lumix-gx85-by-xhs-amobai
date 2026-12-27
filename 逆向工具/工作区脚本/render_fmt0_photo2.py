import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b368.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')).convert('YCbCr')); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C=np.empty((h,w),np.int8); C[:,0::2]=(ycc[:,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycc[:,::2,2].astype(np.int16)-128).astype(np.int8); D=A.copy(); Dc=C.copy()
for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y:].ctypes.data,D[y:].ctypes.data,Dc[y:].ctypes.data,w,h//2,w,0,1,0,y,h)
cb=np.repeat(Dc[:,0::2].astype(np.float32),2,1)[:h,:w]; cr=np.repeat(Dc[:,1::2].astype(np.float32),2,1)[:h,:w]; yy=D.astype(np.float32); rgb=np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
Image.fromarray(rgb).resize((1400,int(1400*h/w))).save(os.path.join(WS,'softcam_fmt0_photo2.jpg'),quality=86)
print('ok')
