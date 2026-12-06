import pefile,sys
pe=pefile.PE(sys.argv[1],fast_load=True); img=pe.get_memory_mapped_image(); B=0x400000
for w in sys.argv[2:]:
  w=w.encode(); i=img.find(w)
  while i>=0:
    s=img.rfind(b'\0',0,i)+1; e=img.find(b'\0',i); print(hex(s+B), img[s:e]); i=img.find(w,i+1)
