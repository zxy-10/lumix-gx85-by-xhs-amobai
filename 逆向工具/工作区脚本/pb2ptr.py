import struct
base=0xd20000
pb=open(r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin','rb').read()
lo,hi=0x1038000,0x1038600
hits=[]
for i in range(0,len(pb)-4,4):
    v=struct.unpack_from('<I',pb,i)[0]
    if lo<=v<hi:
        hits.append((base+i,v))
print('aligned pointer hits',len(hits))
for a,v in hits[:80]: print(hex(a),'->',hex(v), repr(pb[v-base:v-base+48].split(b'\0')[0]))
