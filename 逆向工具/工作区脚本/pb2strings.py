import re
pb=open(r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin','rb').read()
base=0xd20000
for off in range(0x318080,0x318400,16):
    b=pb[off:off+16]
    asc=''.join(chr(x) if 32<=x<127 else '.' for x in b)
    print(f'{base+off:08x}  {b.hex(" "):<47}  {asc}')
