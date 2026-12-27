import os,re,struct
root=r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX'
for fn in ('CONTENTS.D00','CONTENTS.B00'):
    p=os.path.join(root,fn)
    d=open(p,'rb').read()
    print('====',fn,len(d))
    for key in (b'P1170055',b'P1170056',b'P1170054',b'P1170053',b'P1170006',b'P1170009'):
        i=d.find(key)
        if i>=0:
            s=max(0,i-4)
            print(key, 'at',hex(i))
            for off in range(i, min(len(d), i+80), 16):
                c=d[off:off+16]
                print(' ',hex(off),c.hex(' '), ''.join(chr(x) if 32<=x<127 else '.' for x in c))
            print()
    # find all ascii filenames pattern P\d{3}\d{4} maybe
    names=[]
    for m in re.finditer(rb'P\d{3}\d{4}\.MP4', d):
        names.append((m.start(),m.group().decode()))
    print('name occurrences',len(names), names[-10:])
