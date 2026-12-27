from PIL import Image
import os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b361_halation_bug'
for n in ('P1170084.JPG','P1170085.JPG','P1170086.JPG','P1170087.JPG','P1170089.JPG'):
    p=os.path.join(src,n)
    if not os.path.exists(p): print('missing',n); continue
    im=Image.open(p); im.convert('RGB').resize((1200,int(1200*im.height/im.width))).save(os.path.join(src,n[:-4]+'_small.jpg'),quality=86)
    print(n,im.size)
