from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
im=Image.open(os.path.join(src,'P1170090.JPG')).convert('RGB'); a=np.asarray(im).astype(np.float32); r,g,b=a[:,:,0],a[:,:,1],a[:,:,2]
score=np.clip((r-0.5*(g+b)),0,80)/80.0
out=(np.stack([score*255,score*120,score*40],-1)).astype(np.uint8)
Image.fromarray(out).resize((1200,901)).save(os.path.join(src,'P1170090_redheat.jpg'),quality=88)
# row profile in center-right where screen is
prof=np.mean(r[:,1200:4000]-b[:,1200:4000],axis=1)
print('rows around mid:',[(y,round(float(prof[y]),1)) for y in range(1680,1770,10)])
