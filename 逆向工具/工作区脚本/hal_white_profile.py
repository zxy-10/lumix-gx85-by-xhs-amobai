import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
lib=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll'))
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; lib.host_halation.restype=None
w,h=1920,1080; A=np.full((h,w),16,np.uint8); hc=h//2; C=np.zeros((hc,w),np.int8)
yy,xx=np.mgrid[0:h,0:w]; m=((xx-960)**2+(yy-540)**2)<=18*18; A[m]=255
D=A.copy(); Dc=C.copy()
lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,2,0,0,h,A.ctypes.data,C.ctypes.data)
def rgb(y,cb,cr):
    r=y+1.402*cr; g=y-0.344136*cb-0.714136*cr; b=y+1.772*cb; return [round(max(0,min(255,v))) for v in (r,g,b)]
print('dx Yadd Cb Cr RGB')
for dx in (20,25,30,40,60,80,100,120,160,200):
    y=int(D[540,960+dx]); cb=int(Dc[270,960+dx]); cr=int(Dc[270,960+dx+1])
    print(dx,y-16,cb,cr,rgb(y,cb,cr))
