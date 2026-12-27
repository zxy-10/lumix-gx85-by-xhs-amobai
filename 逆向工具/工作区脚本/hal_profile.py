import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None
w,h=1920,1080; A=np.full((h,w),16,np.uint8); C=np.zeros((h,w,2),np.int8)
yy,xx=np.mgrid[0:h,0:w]; m=((xx-960)**2+(yy-540)**2)<=18*18; A[m]=255
D=A.copy(); Dc=C.copy()
lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,0,2,0,0)
def rgb(y,cb,cr):
    r=y+1.402*cr; g=y-0.344136*cb-0.714136*cr; b=y+1.772*cb
    return [round(max(0,min(255,v))) for v in (r,g,b)]
print('dy dx  Yadd Cbadd Cradd  RGB')
for dx in (0,5,10,15,20,25,30,40,60,80,120,160,200,260,320):
    y=int(D[540,960+dx]); cb=int(Dc[540,960+dx,0]); cr=int(Dc[540,960+dx,1]);
    print(f'{0:4d} {dx:4d} {y-16:5d} {cb:5d} {cr:5d}  {rgb(y,cb,cr)}')
print('vertical at x=960:')
for dy in (0,5,10,15,20,25,30,40,60,80,120,160,200,260,320):
    y=int(D[540+dy,960]); cb=int(Dc[540+dy,960,0]); cr=int(Dc[540+dy,960,1]);
    print(f'{dy:4d} {0:4d} {y-16:5d} {cb:5d} {cr:5d}  {rgb(y,cb,cr)}')
