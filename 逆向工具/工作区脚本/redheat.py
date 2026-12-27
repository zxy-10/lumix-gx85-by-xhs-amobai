from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170091.JPG','P1170092.JPG'):
    im=Image.open(os.path.join(src,n)).convert('RGB'); a=np.asarray(im).astype(np.float32); r,g,b=a[:,:,0],a[:,:,1],a[:,:,2]
    # warm halo score: red excess over green/blue; mask bright-ish areas to see glow
    score=np.clip((r - 0.5*(g+b)),0,80)/80.0
    out=(np.stack([score*255,score*120,score*40],-1)).astype(np.uint8)
    Image.fromarray(out).resize((1200,901)).save(os.path.join(src,n[:-4]+'_redheat.jpg'),quality=88)
    # row profile of mean R-B in central region around LED x 1700..3000; print around mid and lower
    prof=np.mean(r[:,1700:3000]-b[:,1700:3000],axis=1)
    print(n,'redness rows top/bottom; mid 1700..1750:',[(y,round(float(prof[y]),1)) for y in range(1700,1751,10)])
    print(' overall red excess percentiles',np.percentile(r-b,[50,90,99,99.9]))
