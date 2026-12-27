import zipfile, os
for z in (r'F:\QQ\NOVA_CN-GX85-固件包_1215.zip', r'F:\QQ\NOVA_CN-source1215.zip'):
    print('====',os.path.basename(z), os.path.getsize(z))
    try:
        with zipfile.ZipFile(z) as f:
            infos=f.infolist(); print('entries',len(infos))
            for i in infos[:40]: print(' ',i.file_size, i.filename)
            if len(infos)>40: print(' ...',len(infos)-40,'more')
    except Exception as e: print('ERR',e)
