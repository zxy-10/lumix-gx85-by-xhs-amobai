import os
from PIL import Image
src=r'G:\DCIM\117_PANA'
dst=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_samples'
names=['P1170059.JPG','P1170062.JPG','P1170064.JPG','P1170067.JPG','P1170070.JPG','P1170071.JPG']
for n in names:
    p=os.path.join(src,n)
    if not os.path.exists(p): print('missing',n); continue
    im=Image.open(p); print(n, im.size, im.mode, os.path.getsize(p))
    # full res downsized to width 1200
    im2=im.copy(); im2.thumbnail((1400,1400)); im2.convert('RGB').save(os.path.join(dst,n[:-4]+'_small.jpg'),quality=88)
    # bottom-right crop (date stamp) 50% area -> resize 800px wide
    w,h=im.size; box=(int(w*0.5),int(h*0.8),w,h)
    im.crop(box).resize((1000,int(1000*(box[3]-box[1])/(box[2]-box[0])))).convert('RGB').save(os.path.join(dst,n[:-4]+'_br.jpg'),quality=90)
