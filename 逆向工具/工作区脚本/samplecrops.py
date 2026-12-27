from PIL import Image
import os
src=r'G:\DCIM\117_PANA'; dst=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_samples'
for n in ('P1170059.JPG','P1170062.JPG','P1170064.JPG','P1170067.JPG','P1170071.JPG'):
    im=Image.open(os.path.join(src,n)).convert('RGB'); w,h=im.size
    # crop around white text on dark screen, center-right region
    box=(int(w*0.50),int(h*0.30),int(w*0.72),int(h*0.48))
    im.crop(box).save(os.path.join(dst,n[:-4]+'_textcrop.png'))
    # crop dark flat area (screen black) to inspect grain
    box2=(int(w*0.15),int(h*0.05),int(w*0.35),int(h*0.20))
    im.crop(box2).save(os.path.join(dst,n[:-4]+'_darkcrop.png'))
    print(n,'done')
