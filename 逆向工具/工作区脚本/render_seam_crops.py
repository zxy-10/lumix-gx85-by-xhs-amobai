import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
from PIL import Image, ImageDraw, ImageFont
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; hb=H//2
font=ImageFont.truetype(r'C:\Windows\Fonts\msyh.ttc',18)
imgs=[]
for libname,text in (('libg9g_b371.dll','before'),('libg9g_testseam.dll','after')):
    d=ctypes.CDLL(os.path.join(WS,libname)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    D=A.copy(); Dc=C.copy()
    for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
    # crop around band boundary; x 1500..3000, y hb-200..hb+200
    arr=D[hb-200:hb+200,1500:3000]
    im=Image.fromarray(arr).convert('RGB').resize((1500,400))
    # mark boundary at y=200
    dr=ImageDraw.Draw(im); dr.line([(0,200),(1500,200)],fill=(0,255,0),width=1); dr.text((10,8),text,font=font,fill=(255,0,0))
    imgs.append(im)
out=Image.new('RGB',(1500,800)); out.paste(imgs[0],(0,0)); out.paste(imgs[1],(0,400)); out.save(os.path.join(WS,'seam_before_after.jpg'),quality=92)
print('saved')
