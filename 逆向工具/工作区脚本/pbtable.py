d=open(r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin','rb').read()
for start,end in [(0x16640,0x167b0),(0x16660,0x167a8),(0x16700,0x167a0)]:
    print('====',hex(start),hex(end))
    chunk=d[start:end]
    for off in range(0,len(chunk),16):
        c=chunk[off:off+16]
        asc=''.join(chr(x) if 32<=x<127 else '.' for x in c)
        print(f'{start+off:08x}  {c.hex(" "):<47}  {asc}')
    break
# also find occurrences of QHD/Q23 and dump 16 bytes before
for tag in (b'MAA',b'M60',b'QFH',b'Q23',b'QHD',b'QSD',b'AM'):
    i=d.find(tag,0x16000,0x18000)
    if i>=0:
        s=i-16
        print('tag',tag,hex(i),d[s:i+20].hex(' '))
