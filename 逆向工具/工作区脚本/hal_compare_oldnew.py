import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
old=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll'))
old.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; old.host_halation.restype=None
new=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll'))
new.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; new.host_halation.restype=None
w,h=1920,1080; A=np.full((h,w),16,np.uint8); hc=h//2; C=np.zeros((hc,w),np.int8)
yy,xx=np.mgrid[0:h,0:w]
for cx,cy in ((480,270),(960,540),(1440,660),(960,720)):
    m=((xx-cx)**2+(yy-cy)**2)<=15*15; A[m]=255
D0=A.copy(); C0=C.copy(); Do=A.copy(); Co=C.copy(); Dn=A.copy(); Cn=C.copy()
old.host_halation(A.ctypes.data,C.ctypes.data,Do.ctypes.data,Co.ctypes.data,w,h,w,1,2,0,0)
new.host_halation(A.ctypes.data,C.ctypes.data,Dn.ctypes.data,Cn.ctypes.data,w,h,w,1,2,0,0,h,A.ctypes.data,C.ctypes.data)
dold=Do.astype(int)-A.astype(int); dnew=Dn.astype(int)-A.astype(int)
print('old maxY',dold.max(),'new maxY',dnew.max(),'mean old',round(dold.mean(),3),'new',round(dnew.mean(),3))
for dx in (20,25,30,40,60,80,100,120,160):
    print(dx,'oldY',int(dold[540,960+dx]),'newY',int(dnew[540,960+dx]),'oldCb/Cr',int(Co[270,960+(dx&~1)]),int(Co[270,960+(dx&~1)+1]),'new',int(Cn[270,960+(dx&~1)]),int(Cn[270,960+(dx&~1)+1]))
def ycc(y,cbytes):
    cb=cbytes[:,0::2].astype(float); cr=cbytes[:,1::2].astype(float); cb=np.repeat(np.repeat(cb,2,0),2,1)[:h,:w]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:h,:w]; yy=y.astype(float); return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
Image.fromarray(ycc(Do,Co)).save(os.path.join(WS,'hal_old_single.png')); Image.fromarray(ycc(Dn,Cn)).save(os.path.join(WS,'hal_new_single.png'))
