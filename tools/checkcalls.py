# checkcalls.py <S4_Main.exe> [src dir]  - checks every function-pointer cast to an original address against the callee
# in the exe: the bytes it pops (ret N) against the declared convention and argument count, and whether it reads ecx
# although the cast is stdcall or cdecl (a missing object). Run from the repository folder. checkrets.py does not see this.
# Known harmless hits (the callee only passes ecx on to code that ignores it): 0x428440, 0x452FF0.
# 0x4D4290 takes a string by value (16 bytes). Not checked: VFUNC calls, argument types, edx of a fastcall callee.
import sys, pefile, re, glob
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe=pefile.PE(sys.argv[1]); img=pe.get_memory_mapped_image(); B=pe.OPTIONAL_HEADER.ImageBase
SRC=sys.argv[2] if len(sys.argv)>2 else 'main/src'
sec=pe.sections[0]; lo=B+sec.VirtualAddress; hi=lo+sec.Misc_VirtualSize
md=Cs(CS_ARCH_X86,CS_MODE_32); md.detail=True
def callee(a):
    """(ret bytes, reads ecx before writing it)"""
    if not lo<=a<hi: return None
    work=[a]; seen=set(); rets=set()
    while work:
        p=work.pop()
        while p not in seen and lo<=p<hi:
            seen.add(p)
            i=next(md.disasm(img[p-B:p-B+16],p),None)
            if i is None: break
            if i.mnemonic=='ret': rets.add(int(i.op_str,0) if i.op_str else 0); break
            if i.mnemonic=='jmp':
                if i.op_str.startswith('0x'):
                    t=int(i.op_str,16)
                    work.append(t)
                break
            if i.mnemonic.startswith('j') and i.op_str.startswith('0x'): work.append(int(i.op_str,16))
            if i.mnemonic=='int3': break
            p+=i.size
        if len(seen)>1500: break
    # ecx use: straight-line prefix
    p=a; uses=False
    for _ in range(40):
        i=next(md.disasm(img[p-B:p-B+16],p),None)
        if i is None: break
        r,w=i.regs_access()
        names_r={i.reg_name(x) for x in r}; names_w={i.reg_name(x) for x in w}
        if i.mnemonic in('xor','sub') and i.op_str in('ecx, ecx',): break
        if i.mnemonic=='or' and i.op_str in('ecx, 0xffffffff','ecx, -1'): break   # a write, not a use
        if i.mnemonic=='push' and i.op_str=='ecx': p+=i.size; continue   # often just a stack slot
        if names_r & {'ecx','cl','cx'}: uses=True; break
        if names_w & {'ecx','cl','cx'}: break
        if i.mnemonic in('call','ret','jmp'): 
            if i.mnemonic=='jmp' and i.op_str.startswith('0x'): p=int(i.op_str,16); continue
            break
        p+=i.size
    return (rets, uses)
files=[f for top in (SRC,'common') for f in glob.glob(top+'/**/*',recursive=True) if f.endswith(('.cpp','.hpp','.h'))]
texts={f:open(f,errors='ignore').read() for f in files}
consts={}
for t in texts.values():
    for n,v in re.findall(r'(?:#define\s+|constexpr\s+[\w:]+\s+)(\w+)\s*(?:=\s*)?(0x00[4-5][0-9A-Fa-f]{5})[uU]?\b',t): consts[n]=int(v,16)
typedefs={}
FN=r'()\(\s*(CC_\w+)?\s*\*\s*(\w*)\s*\)\s*\(((?:[^()]|\([^()]*\))*)\)'
for t in texts.values():
    for m in re.finditer(r'typedef\s[^;(]*'+FN[2:]+r'\s*;',t): typedefs[m.group(2)]=(m.group(1),m.group(3))
    for m in re.finditer(r'using\s+(\w+)\s*=\s*([^;(=]*?)\(\s*(CC_\w+)?\s*\*\s*\)\s*\(([^()]*)\)\s*;',t): typedefs[m.group(1)]=(m.group(3),m.group(4))
def nargs(s):
    s=re.sub(r'/\*.*?\*/','',s,flags=re.S).strip()
    if s in('','void'): return 0,False
    parts=[x.strip() for x in s.split(',')]
    n=0; odd=False
    for x in parts:
        if re.search(r'\b(u?int64_t|double|long long)\b',x) and '*' not in x: n+=2
        else:
            n+=1
            if '*' not in x and '&' not in x and not re.match(r'(const )?(unsigned |signed )?(int|u?int(8|16|32)?_t|uintptr_t|unsigned|char|short|long|bool|float|BYTE|WORD|DWORD|BOOL|HWND|UINT|size_t|wchar_t)\b',x): odd=True
    return n,odd
uses=[]
pat_cast=re.compile(r'\(\s*(CC_\w+)\s*\*\s*\)\s*\(((?:[^()]|\([^()]*\))*)\)'+r'\s*\)\s*\(?\s*(0x00[4-5][0-9A-Fa-f]{5}|[A-Za-z_]\w*)[uU]?\b')
pat_named=re.compile(r'(?:reinterpret_cast<\s*(\w+)\s*>\s*\(|\(\s*\(\s*(\w+)\s*\)\s*)\s*(0x00[4-5][0-9A-Fa-f]{5}|[A-Za-z_]\w*)[uU]?\b')
for f,t in texts.items():
    code=re.sub(r'//[^\n]*',lambda m:' '*len(m.group()),re.sub(r'/\*.*?\*/',lambda m:re.sub(r'[^\n]',' ',m.group()),t,flags=re.S))
    for m in pat_cast.finditer(code):
        a=m.group(3); a=int(a,16) if a.startswith('0x') else consts.get(a)
        if a: uses.append((a,m.group(1),m.group(2),f,code[:m.start()].count('\n')+1))
    for m in pat_named.finditer(code):
        ty=m.group(1) or m.group(2); a=m.group(3); a=int(a,16) if a.startswith('0x') else consts.get(a)
        if a and ty in typedefs: uses.append((a,typedefs[ty][0],typedefs[ty][1],f,code[:m.start()].count('\n')+1))
info={}; bad=[]; n=0
for a,cc,args,f,line in uses:
    if a not in info: info[a]=callee(a)
    c=info[a]
    if not c: continue
    n+=1
    rets,ecx=c; k,odd=nargs(args); cc=cc or 'CC_CDECL'
    kind='this' if 'THIS' in cc else 'fast' if 'FAST' in cc else 'std' if 'STD' in cc else 'cdecl'
    want={'this':max(k-1,0)*4,'fast':max(k-2,0)*4,'std':k*4,'cdecl':0}[kind]
    why=[]
    if rets and want not in rets: why.append(f'declared pops {want}, callee ret {sorted(rets)}'+(' (struct by value?)' if odd else ''))
    if ecx and kind in('std','cdecl'): why.append(f'callee reads ecx, declared {cc}')
    if why: bad.append((a,f.replace('\\','/')[len(SRC)+1:],line,cc,args.strip()[:60],'; '.join(why)))
print('casts checked',n,'addresses',len(info),'suspects',len(bad))
for b in sorted(bad): print(f'{b[0]:06x} {b[1]}:{b[2]} {b[3]}({b[4]}) -> {b[5]}')
