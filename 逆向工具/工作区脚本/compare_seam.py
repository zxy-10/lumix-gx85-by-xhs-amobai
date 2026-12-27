from PIL import Image
import numpy as np, os
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
for f in ('mirror_clean_091.jpg','mirror_clean_090.jpg','b363_091.jpg','b363_090.jpg'):
    a=np.asarray(Image.open(os.path.join(WS,f)).convert('YCbCr')).astype(np.float32); h,w=a.shape[:2]
    # original full-res? these are 1400 wide resized previews; boundary in preview at y=h/2
    hb=h//2
    # red gradient rows
    red=a[:,:,2]; prof=red.mean(axis=1)
    d=np.abs(np.diff(prof))
    top=np.argsort(d)[-8:][::-1]
    print(f,'size',w,h,'top row profile jumps',[(int(i),round(float(d[i]),2)) for i in top],'mid',round(float(d[hb-1]),2),'med',round(float(np.median(d)),2))
