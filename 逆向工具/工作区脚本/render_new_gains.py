import sys, os, time
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from compare_new_m8 import *
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
y,c=ycc_from_jpeg(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG'))
for gain in (300,400,500,600):
    yy,cc,p=apply_halo_new(y,c,gain)
    D,Dc=apply_grain(yy,cc,2,1)
    rgb=rgb_from_fmt0(D,Dc)
    Image.fromarray(rgb).resize((1400,1051)).save(os.path.join(WS,f'new_gain{gain}.jpg'),quality=86)
print('done')
