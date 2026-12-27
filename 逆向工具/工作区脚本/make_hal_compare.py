import ctypes, os, numpy as np
from PIL import Image, ImageDraw, ImageFont
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
old=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); old.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; old.host_halation.restype=None
new=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll')); new.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; new.host_halation.restype=None
w,h=1920,1080; hb=h//2; A=np.full((h,w),16,np.uint8); C=np.zeros((hb,w),np.int8); yy,xx=np.mgrid[0:h,0:w]
for cx,cy,r in ((960,500,12),(960,585,12),(1300,620,10)):
    m=((xx-cx)**2+(yy-cy)**2)<=r*r; A[m]=255
Do=A.copy(); Co=C.copy(); Dn=A.copy(); Cn=C.copy()
# old: two worker bands
for y in (0,hb):
    bh=hb; cy=y//2; old.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Do[y:].ctypes.data,Co[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,1 if y else 0)
for y in (0,hb):
    bh=hb; cy=y//2; new.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Dn[y:].ctypes.data,Cn[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
def ycc(y,cbytes):
    cb=cbytes[:,0::2].astype(float); cr=cbytes[:,1::2].astype(float); cb=np.repeat(np.repeat(cb,2,0),2,1)[:h,:w]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:h,:w]; yy=y.astype(float); return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
ro=ycc(Do,Co); rn=ycc(Dn,Cn)
# crop around boundary and light just below it
x0,x1,y0,y1=760,1160,400,700
co=Image.fromarray(ro[y0:y1,x0:x1]).resize((800,600),Image.Resampling.NEAREST); cn=Image.fromarray(rn[y0:y1,x0:x1]).resize((800,600),Image.Resampling.NEAREST)
canvas=Image.new('RGB',(1620,650),(16,16,16)); canvas.paste(co,(0,50)); canvas.paste(cn,(820,50))
d=ImageDraw.Draw(canvas)
try: f=ImageFont.truetype(r'C:\Windows\Fonts\msyh.ttc',22)
except Exception: f=ImageFont.load_default()
d.text((10,10),'b360 / 旧：band 边界处光晕被切断（下带高光不能向上溢出）',fill=(255,220,180),font=f)
d.text((830,10),'b361 / 新：读取整幅源做全局网格，上下光晕对称，无横断面',fill=(255,220,180),font=f)
# mark boundary y=540 in both panels
for px in (0,820):
    d.line([(px,50+(540-y0)*2),(px+800,50+(540-y0)*2)],fill=(255,0,0),width=1)
canvas.save(os.path.join(WS,'hal_seam_before_after.png'))
print('saved',os.path.join(WS,'hal_seam_before_after.png'))
