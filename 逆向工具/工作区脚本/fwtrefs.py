import struct,os,re
img13=r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin'
d=open(img13,'rb').read()
targets=[0xd36770,0xd36724,0xd3676c,0xd36774,0xd36778,0xd36780,0xd36784]
files=[r'D:\19426\桌面\gx85\decrypted_v13\program.plaintext.bin',img13,
       r'D:\19426\桌面\gx85\decrypted_v13\postboot1.plaintext.bin',
       r'D:\19426\桌面\gx85\decrypted_v13\postboot5.plaintext.bin']
for t in targets:
    pat=struct.pack('<I',t)
    for f in files:
        x=open(f,'rb').read()
        offs=[m.start() for m in re.finditer(re.escape(pat),x)]
        if offs: print(hex(t),os.path.basename(f),[hex(o) for o in offs[:10]])
# also print table around 0x16700..0x16790 as 4-byte strings
for off in range(0x166e0,0x16790,4):
    print(f'{off:#x}', d[off:off+4])
