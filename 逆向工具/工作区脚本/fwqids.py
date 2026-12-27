import os,re
files=[r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin',
       r'D:\19426\桌面\gx85\decrypted_v13\postboot1.plaintext.bin',
       r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin',
       r'D:\19426\桌面\gx85\decrypted_v13\postboot5.plaintext.bin']
patterns=[bytes.fromhex('2a2d342b2e352c2f'), bytes.fromhex('2a2d342b2e352c2f'), bytes.fromhex('2a2b2c2d2e2f3435'), bytes.fromhex('2a2d342b2e35'),
          bytes.fromhex('2a2d342b2e352c2f00000000')]
for f in files:
    d=open(f,'rb').read(); print('====',os.path.basename(f))
    for pat in set(patterns):
        offs=[m.start() for m in re.finditer(re.escape(pat),d)]
        if offs: print(pat.hex(),len(offs),[hex(x) for x in offs[:10]])
    # search for any 8-byte window containing 0x2a and 0x2f with small bytes
    # print bytes around tag table in postboot2
for f in files[2:3]:
    d=open(f,'rb').read()
    for addr in [0x16770-0x100,0x16770-0x40,0x16770,0x16770+0x40]:
        pass
