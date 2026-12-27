from PIL import Image
import os
src=r'G:\DCIM\117_PANA'
for n in ('P1170059.JPG','P1170062.JPG','P1170064.JPG','P1170067.JPG','P1170070.JPG','P1170071.JPG'):
    im=Image.open(os.path.join(src,n)).convert('RGB'); w,h=im.size
    # count amber-ish pixels in bottom right corner 35%x20%
    c=im.crop((int(w*0.65),int(h*0.80),w,h)); pix=c.getdata()
    amber=sum(1 for r,g,b in pix if r>180 and g>120 and b<90 and r-b>80)
    print(n,'amber pixels bottom-right',amber)
