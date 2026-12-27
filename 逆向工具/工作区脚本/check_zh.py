p=r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH.BIN'; b=open(p,'rb').read()
for s in ('低/细','标准/中','高/粗','电影卷光晕','颗粒强度','胶片默认'):
    print(s, s.encode('utf-8') in b)
print('size',len(b))
