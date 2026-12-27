import urllib.request, urllib.parse, json, os
ROOT=r'D:\19426\桌面\NOVA-实时预览-b367'
data=open(ROOT+r'\samples\P1170091.JPG','rb').read(); r=urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8765/api/upload',data=data,method='POST')); j=json.load(r); print('upload',j)
for gain,grain,fn in ((950,0,'final_gain950.jpg'),(0,0,'final_gain0.jpg'),(400,0,'final_gain400.jpg'),(950,1,'final_grain1.jpg')):
    p={'id':j['id'],'gain':gain,'grain':grain,'size':0,'chroma':1,'bw':0,'full':0}; url='http://127.0.0.1:8765/api/render?'+urllib.parse.urlencode(p); r=urllib.request.urlopen(url); d=r.read(); print(fn,'ms',r.headers.get('X-Render-Ms'),'bytes',len(d)); open(os.path.join(r'D:\19426\MyDocuments\deepseek-harness\default-workspace',fn),'wb').write(d)
