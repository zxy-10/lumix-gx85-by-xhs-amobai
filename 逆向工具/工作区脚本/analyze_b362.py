from PIL import Image
import os, numpy as np
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    im=Image.open(os.path.join(src,n)); ycc=np.asarray(im.convert('YCbCr')); y=ycc[:,:,0]
    print(n,'maxY',int(y.max()),'p99.9',int(np.percentile(y,99.9)),'>=236',int((y>=236).sum()),'>=230',int((y>=230).sum()),'>=220',int((y>=220).sum()),'size',im.size)
    # save center crop around brightest region
    idx=np.unravel_index(np.argmax(y),y.shape); cy,cx=idx
    box=(max(0,cx-600),max(0,cy-600),min(im.width,cx+600),min(im.height,cy+600))
    im.crop(box).save(os.path.join(src,n[:-4]+'_brightcrop.jpg'),quality=92)
    # also full bottom-half crop of light area for seams (for 91/92)
    if n!='P1170090.JPG':
        im.crop((1100,500,3300,2400)).resize((1100,950)).save(os.path.join(src,n[:-4]+'_ledcrop.jpg'),quality=90)
