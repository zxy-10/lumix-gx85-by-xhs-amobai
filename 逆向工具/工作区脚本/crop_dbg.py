from PIL import Image
import os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_dbg_overlay'
for n in ('P1170095.JPG','P1170096.JPG'):
    im=Image.open(os.path.join(src,n))
    im.crop((0,0,760,480)).save(os.path.join(src,n[:-4]+'_top_overlay.png'))
    im.crop((0,3040,760,3448)).save(os.path.join(src,n[:-4]+'_bot_overlay.png'))
    print(n,'crops saved')
