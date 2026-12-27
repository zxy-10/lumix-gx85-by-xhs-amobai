import numpy as np
from PIL import Image
GW,GH=128,72; raw=np.zeros((GH,GW),np.float32); raw[36,64]=255
# coarse 2x2 average (same as b_out construction) -> upsample nearest-ish to fine grid
coarse=np.zeros_like(raw)
for y in range(0,GH,2):
    for x in range(0,GW,2):
        s=raw[y:y+2,x:x+2].sum()/(raw[y:y+2,x:x+2].size or 1)
        coarse[y:y+2,x:x+2]=s
ring=coarse-0.9*raw  # approx KO/KI
ring=np.clip(ring,0,None)
def blur3(a):
    b=a.copy()
    # separable [1,2,1]/4
    h=np.zeros_like(a); h[:,1:-1]=(a[:,:-2]+2*a[:,1:-1]+a[:,2:])/4; h[:,0]=a[:,0]; h[:,-1]=a[:,-1]
    v=np.zeros_like(a); v[1:-1,:]=(h[:-2,:]+2*h[1:-1,:]+h[2:,:])/4; v[0,:]=h[0,:]; v[-1,:]=h[-1,:]
    return v
for passes in (0,1,2):
    r=ring.copy()
    for _ in range(passes): r=blur3(r)
    r=r/r.max()*255
    img=Image.fromarray(r.astype(np.uint8)).resize((1920,1080),Image.Resampling.BILINEAR); a=np.asarray(img).astype(np.float32)
    yy,xx=np.mgrid[0:1080,0:1920]; rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
    prof=[(rr,round(float(a[(rad>=rr)&(rad<rr+4)].mean()),1)) for rr in range(0,80,4)]
    print('passes',passes,'prof',prof)
    Image.fromarray(np.clip(a*1.2,0,255).astype(np.uint8)).crop((880,460,1040,620)).resize((320,320),Image.Resampling.NEAREST).save(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\shape_postblur_%d.png'%passes)
