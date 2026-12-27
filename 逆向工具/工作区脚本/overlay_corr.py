from PIL import Image
import numpy as np, os, glob
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; BS=12; GAP=3; N=20
def thumb_from_scene(path):
    a=np.asarray(Image.open(path).convert('YCbCr')); h,w=a.shape[:2]; y=a[:,:,0]
    t=np.zeros((N,N),np.float32)
    for iy in range(N):
        for ix in range(N):
            yy=min((iy*h)//N,h-1); xx=min((ix*w)//N,w-1); t[iy,ix]=y[yy,xx]
    return t
def overlay_thumb(path, side, band):
    a=np.asarray(Image.open(path).convert('YCbCr')); h,w=a.shape[:2]; y=a[:,:,0]
    span=N*BS+(N-1)*GAP; top=band=='top'
    y0=24 if top else (h-24-span-16-BS)
    t=np.zeros((N,N),np.float32)
    for iy in range(N):
        for ix in range(N):
            bx=(24 if side=='full' else 344)+ix*(BS+GAP); by=y0+iy*(BS+GAP)
            t[iy,ix]=y[by+4:by+8,bx+4:bx+8].mean()
    return t
dbgdir=os.path.join(WS,'card_jpg_dbg_overlay'); alljpg=sorted(glob.glob(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_*\*.JPG'))+sorted(glob.glob(r'D:\19426\桌面\NOVA_CN-main\out\*.jpg'))
scenes={}
for p in alljpg:
    scenes[os.path.basename(p)]=thumb_from_scene(p)
def corr(a,b):
    a=a.ravel()-a.mean(); b=b.ravel()-b.mean(); d=np.linalg.norm(a)*np.linalg.norm(b); return float(a@b/d) if d else 0
for n in ('P1170095.JPG','P1170096.JPG'):
    for band in ('top','bottom'):
        for side in ('full','A'):
            t=overlay_thumb(os.path.join(dbgdir,n),side,band)
            best=sorted(((corr(t,s),k) for k,s in scenes.items()),reverse=True)[:5]
            print(n,band,side,'mean',round(float(t.mean()),1),'best scenes',[(k,round(c,2)) for c,k in best])
