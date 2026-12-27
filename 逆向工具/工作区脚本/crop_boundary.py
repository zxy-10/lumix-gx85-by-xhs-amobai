from PIL import Image
import os
im=Image.open(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test\P1170090.JPG')
# band boundary y=1724; crop wide strip around it
im.crop((600,1550,4200,1900)).resize((1200,116)).save(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\p90_boundary_crop.jpg',quality=92)
im.crop((1800,1400,3200,2100)).save(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\p90_boundary_crop2.jpg',quality=92)
