import os, re, hashlib
d=r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX'
for fn in ('CACHE.DAT','FILEINFO.TBL','GROUPINF.D00','GROUPINF.B00'):
    p=os.path.join(d,fn); b=open(p,'rb').read()
    print('====',fn,len(b),hashlib.sha1(b).hexdigest())
    for key in (b'P1170072',b'P1170073',b'P1170071',b'117_PANA'):
        idx=[m.start() for m in re.finditer(re.escape(key),b)]
        print(' ',key,idx[:10])
    print(' head:',b[:128].hex(' '))
