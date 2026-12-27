from PIL import Image
import os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    im=Image.open(os.path.join(src,n)); print(n,im.size)
    im.convert('RGB').resize((1400,int(1400*im.height/im.width))).save(os.path.join(src,n[:-4]+'_small.jpg'),quality=88)
