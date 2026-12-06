import sys, struct, pefile
pe = pefile.PE(sys.argv[1], fast_load=True)
img = pe.get_memory_mapped_image(); base = pe.OPTIONAL_HEADER.ImageBase
d = lambda va: struct.unpack_from("<I", img, va - base)[0]
def cstr(va):
    r = va - base; return img[r:img.index(b"\0", r)].decode("latin1")
stub = int(sys.argv[2], 16)
assert img[stub-base] == 0xB8, hex(img[stub-base])
fi = d(stub + 1)
magic, maxState, pUnwind, nTry, pTry = struct.unpack_from("<5I", img, fi - base)
print(f"FuncInfo {fi:#x} magic={magic:#x} maxState={maxState} nTry={nTry}")
for s in range(maxState):
    toState, action = struct.unpack_from("<iI", img, pUnwind - base + 8*s)
    print(f"  unwind state {s}: toState={toState} action={action:#x}")
for t in range(nTry):
    lo, hi, chi, nC, pH = struct.unpack_from("<iiiiI", img, pTry - base + 20*t)
    print(f"  try {t}: states {lo}..{hi} catchHigh={chi} nCatches={nC}")
    for c in range(nC):
        adj, pType, disp, h = struct.unpack_from("<IIiI", img, pH - base + 16*c)
        name = cstr(pType + 8) if pType else "..."
        print(f"    catch adj={adj:#x} type={pType:#x} {name!r} dispCatchObj={disp} handler={h:#x}")
