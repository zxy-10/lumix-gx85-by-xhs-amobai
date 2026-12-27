from PIL import Image
import os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_dbg_overlay'
for n in ('P1170095.JPG','P1170096.JPG'):
    im=Image.open(os.path.join(src,n)); print(n,im.size)
    im.convert('RGB').resize((1400,int(1400*im.height/im.width))).save(os.path.join(src,n[:-4]+'_small.jpg'),quality=88)
