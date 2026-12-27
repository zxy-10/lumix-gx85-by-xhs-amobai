import os
for fn in ('program.plaintext.bin','postboot1.plaintext.bin','postboot2.plaintext.bin','postboot5.plaintext.bin'):
    p=os.path.join(r'D:\19426\桌面\gx85\decrypted_v13',fn)
    b=open(p,'rb').read()
    pat=bytes.fromhex('fff73efb')  # bl 0xe31d2 at 0xe3b52?
    hits=[]; i=0
    while True:
        i=b.find(pat,i)
        if i<0: break
        hits.append(i); i+=1
    print(fn,len(b),'pat hits',[hex(x) for x in hits[:10]],'count',len(hits))
    if len(b)>0xe3b60:
        print(' at e3b52:',b[0xe3b52:0xe3b5a].hex())
