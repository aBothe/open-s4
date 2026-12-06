import sys, pefile
pe = pefile.PE(sys.argv[1], fast_load=True)
img = pe.get_memory_mapped_image(); base = pe.OPTIONAL_HEADER.ImageBase
def cstr(va):
    r = va - base; e = img.index(b"\0", r); b = img[r:e]
    return b.decode("latin1").encode("unicode_escape").decode().replace('"', '\\"')
for a in sys.argv[2:]:
    print(a, '"' + cstr(int(a, 16)) + '"')
