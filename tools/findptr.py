# findptr.py exe value...  - find dwords equal to value in the image, print surrounding dwords
import pefile,sys,struct
pe=pefile.PE(sys.argv[1],fast_load=True); img=pe.get_memory_mapped_image(); B=0x400000
for v in sys.argv[2:]:
  pat=struct.pack('<I',int(v,16)); i=img.find(pat)
  while i>=0:
    a=i&~3; print(v,'at',hex(i+B),[hex(struct.unpack_from('<I',img,a-16+4*k)[0]) for k in range(12)]); i=img.find(pat,i+1)
