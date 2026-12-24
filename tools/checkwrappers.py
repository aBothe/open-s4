"""checkwrappers.py - for every row of main/src/WrapperId.hpp (a virtual call made direct): lists the base classes of the
body's class under which some other class has a different function at that slot. Run from the repo root.

A listed base is harmless only when no pointer at the call sites can hold one of the differing classes. CDecoObject::Save
was called directly although CTree, CStone, CPlant and others (siblings under IDecoObject) override the slot, which wrote
broken savegames."""
import pefile,struct,re
pe=pefile.PE('../../S4_Main.exe'); b=pe.OPTIONAL_HEADER.ImageBase
img=pe.get_memory_mapped_image()
d=lambda a: struct.unpack_from('<I',img,a-b)[0]
sec=lambda n: next(s for s in pe.sections if s.Name.startswith(n))
t=sec(b'.text'); r=sec(b'.rdata')
lo,hi=b+t.VirtualAddress,b+t.VirtualAddress+t.Misc_VirtualSize
rlo,rhi=b+r.VirtualAddress,b+r.VirtualAddress+r.Misc_VirtualSize
name=lambda td: img[td-b+8:img.index(b'\0',td-b+8)].decode()
vts={}
for vt in range(rlo+4,rhi-4,4):
    col=d(vt-4)
    if not rlo<=col<rhi-20 or d(col)!=0 or not lo<=d(vt)<hi: continue
    try:
        chd=d(col+16); n=d(chd+8); arr=d(chd+12)
        bases=[]
        for i in range(n):
            bcd=d(arr+4*i); bases.append((name(d(bcd)),d(bcd+8)))  # name, mdisp
        vts[vt]=(name(d(col+12)),d(col+4),bases)
    except Exception: pass
def slots(vt):
    out=[];a=vt
    while a<rhi and lo<=d(a)<hi and (a==vt or a not in vts): out.append(d(a)); a+=4
    return out
S={vt:slots(vt) for vt in vts}
for wid,addr,nm in re.findall(r'X\((\w+),\s*(0x[0-9A-Fa-f]+),\s*"([^"]+)"\)',open('main/src/WrapperId.hpp').read()):
    addr=int(addr,16); hits=[(vt,i) for vt,s in S.items() for i,f in enumerate(s) if f==addr]
    if not hits: print('NOVT ',nm,hex(addr)); continue
    out={}
    for vt,i in hits:
        cls,off,bs=vts[vt]
        if off: continue
        for bn,md in bs:
            if md!=0: continue
            own=[v for v,(c,o,_) in vts.items() if c==bn and o==0]
            if not own or len(S[own[0]])<=i: continue
            fam=[(vts[v][0][4:-2],S[v][i]) for v in vts if vts[v][1]==0 and len(S[v])>i and any(x==bn and m==0 for x,m in vts[v][2])]
            diff=sorted({c for c,f in fam if f!=addr})
            if diff: out[(bn[4:-2],i)]=(len(diff),len(fam),diff[:6])
    if out: print(nm,hex(addr),[vts[v][0][4:-2] for v,_ in hits][:3]); [print('    via',k,v) for k,v in out.items()]
