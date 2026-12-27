import sys, os, time
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import *
from compare_new_m8 import apply_grain, rgb_from_fmt0
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
y,c=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG'))
t=time.time(); yh,ch,p,info=apply_halo_full(y,c,1300); print('16MP halo time',round(time.time()-t,2),'info',info)
D,Dc=apply_grain(yh,ch,2,1)
rgb=rgb_from_fmt0(D,Dc)
Image.fromarray(rgb).resize((1400,1051),Image.Resampling.LANCZOS).save(os.path.join(WS,'fullframe_800t_photo.jpg'),quality=88)
print('saved')
