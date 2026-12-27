import numpy as np
from PIL import Image
# grid: 128 wide, GH=72 for 1920x1080; raw single cell at center
GW,GH=128,72; raw=np.zeros((GH,GW),np.float32); gx,gy=64,36; raw[gy,gx]=255
# radial kernel offsets
K={(0,0):30,(1,0):80,(0,1):80,(-1,0):80,(0,-1):80,(1,1):200,(1,-1):200,(-1,1):200,(-1,-1):200,(2,0):150,(-2,0):150,(0,2):150,(0,-2):150,(2,1):70,(2,-1):70,(-2,1):70,(-2,-1):70,(1,2):70,(1,-2):70,(-1,2):70,(-1,-2):70,(2,2):15,(2,-2):15,(-2,2):15,(-2,-2):15,(3,0):4,(-3,0):4,(0,3):4,(0,-3):4}
out=np.zeros_like(raw)
for (dy,dx),w in K.items():
    y0=gy+dy; x0=gx+dx
    if 0<=y0<GH and 0<=x0<GW: out[y0,x0]=min(255,w)
# bilinear upsample to 1920x1080 via PIL (approx); use coordinate mapping matching grid centers?
img=Image.fromarray(out.astype(np.uint8)).resize((1920,1080),Image.Resampling.BILINEAR)
a=np.asarray(img).astype(np.float32)
# radial profile around (960,540)
yy,xx=np.mgrid[0:1080,0:1920]; rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
prof=[]
for r in range(0,100,4):
    m=(rad>=r)&(rad<r+4); prof.append((r,round(float(a[m].mean()),1)))
print('profile',prof)
Image.fromarray(np.clip(a*1.2,0,255).astype(np.uint8)).crop((880,460,1040,620)).resize((480,480),Image.Resampling.NEAREST).save(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\shape_radial_py.png')
