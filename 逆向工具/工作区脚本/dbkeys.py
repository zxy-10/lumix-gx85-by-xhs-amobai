import re
for fn in ('CONTENTS.D00','CONTENTS.B00'):
    d=open(r'G:\PRIVATE\PANA_GRP\PAVC\LUMIX\\'+fn,'rb').read()
    keys=set(m.group(0).decode() for m in re.finditer(rb'\d{3}_PANA[A-Z0-9_]{8}',d))
    print(fn,len(d),'records',len(keys))
    for k in sorted(keys)[:40]: print(' ',k)
