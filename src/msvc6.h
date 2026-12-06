/*
 * msvc6.h - ABI glue for interoperating with code compiled by Visual C++ 6.0
 *
 * S4_Main.exe (2003, VC6 SP5) is C++. The rebuilt functions are plain C, so
 * everything C++-specific the original code relied on is expressed here:
 *   - the calling conventions (__thiscall member functions, __stdcall members)
 *   - std::basic_string<char> from MSVCP60.DLL (driven through the game's IAT)
 *   - the data structures behind MSVC C++ exceptions (throw info, type descriptors)
 */
#ifndef S4R_MSVC6_H
#define S4R_MSVC6_H

#include <windows.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CC_THISCALL __attribute__((thiscall))
#define CC_FASTCALL __attribute__((fastcall))
#define CC_STDCALL  __attribute__((stdcall))
#define CC_CDECL    __attribute__((cdecl))

/* Value stored in the game's import address table slot at `addr`. */
#define IAT_PTR(addr) (*(void *const *)(uintptr_t)(addr))

/* Plain global variable of the game at a fixed address (S4_Main has no relocations). */
#define GAME_VAR(type, addr) (*(type *)(uintptr_t)(addr))

/* i-th virtual function of a C++ object (MSVC: vtable pointer at offset 0). */
#define VFUNC(obj, i) ((*(void ***)(obj))[i])

/* ---------------------------------------------------------------------------
 * std::basic_string<char> as laid out by MSVCP60.DLL (16 bytes)
 * ------------------------------------------------------------------------- */
typedef struct MsvcString {
    char     allocator; /* empty allocator object, padded */
    char    *ptr;
    unsigned len;
    unsigned res;
} MsvcString;

/* MSVCP60 imports used by S4_Main, called through S4_Main's IAT so the very same DLL code runs. */
#define MSVCP60_Tidy    ((void (CC_THISCALL *)(MsvcString *, bool))IAT_PTR(0x005C153C))
#define MSVCP60_Assign  ((MsvcString * (CC_THISCALL *)(MsvcString *, const char *, unsigned))IAT_PTR(0x005C156C))
#define MSVCP60_EqCStr  ((bool (CC_CDECL *)(const MsvcString *, const char *))IAT_PTR(0x005C1430))
#define MSVCP60_EqStr   ((bool (CC_CDECL *)(const MsvcString *, const MsvcString *))IAT_PTR(0x005C14C4))

#define MSVCP60_AssignStr ((MsvcString * (CC_THISCALL *)(MsvcString *, const MsvcString *, unsigned, unsigned))IAT_PTR(0x005C1594))
#define MSVCP60_CompareCStr ((int (CC_THISCALL *)(const MsvcString *, unsigned, unsigned, const char *, unsigned))IAT_PTR(0x005C142C))
#define MSVCP60_npos    (*(const unsigned *)IAT_PTR(0x005C1558))
#define MSVCP60_Lockit_ctor ((void *(CC_THISCALL *)(void *))IAT_PTR(0x005C1538))  /* std::_Lockit */
#define MSVCP60_Lockit_dtor ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1534))

/* std::basic_string<unsigned short> (VC6's std::wstring), same layout; the reference count is the byte before the buffer */
typedef struct MsvcWString {
    char     allocator;
    wchar_t *ptr;
    unsigned len;
    unsigned res;
} MsvcWString;
#define MSVCP60_WTidy      ((void (CC_THISCALL *)(MsvcWString *, bool))IAT_PTR(0x005C14DC))
#define MSVCP60_WAssign    ((MsvcWString * (CC_THISCALL *)(MsvcWString *, const wchar_t *, unsigned))IAT_PTR(0x005C14A0))
#define MSVCP60_WAssignStr ((MsvcWString * (CC_THISCALL *)(MsvcWString *, const MsvcWString *, unsigned, unsigned))IAT_PTR(0x005C150C))
#define MSVCP60_Wnpos      (*(const unsigned *)IAT_PTR(0x005C1508))

/* std::string s(text);  - what VC6 inlines as _Tidy(false) + _Grow + memcpy + _Eos */
static inline void MsvcString_Construct(MsvcString *s, const char *text)
{
    s->allocator = 0;
    MSVCP60_Tidy(s, false);
    unsigned n = 0;
    while (text[n]) n++;
    MSVCP60_Assign(s, text, n);
}

/* ~std::string() */
static inline void MsvcString_Destroy(MsvcString *s)
{
    MSVCP60_Tidy(s, true);
}

/* ---------------------------------------------------------------------------
 * MSVC C++ exception data (x86, absolute pointers)
 * ------------------------------------------------------------------------- */
#define MSVC_CPP_EXCEPTION_CODE 0xE06D7363u /* 'msc' | 0xE0000000 */
#define MSVC_EH_MAGIC_VC6       0x19930520u

typedef struct MsvcTypeDescriptor {
    const void *vftable;
    void       *spare;
    char        name[1]; /* decorated name, e.g. ".?AVbad_alloc@std@@" */
} MsvcTypeDescriptor;

typedef struct MsvcPMD {
    int mdisp; /* member displacement */
    int pdisp; /* vbtable displacement, -1 if no virtual base */
    int vdisp; /* displacement inside vbtable */
} MsvcPMD;

typedef struct MsvcCatchableType {
    unsigned                  properties;
    const MsvcTypeDescriptor *pType;
    MsvcPMD                   thisDisplacement;
    int                       sizeOrOffset;
    void                     *copyFunction;
} MsvcCatchableType;

typedef struct MsvcCatchableTypeArray {
    int                      nCatchableTypes;
    const MsvcCatchableType *arrayOfCatchableTypes[1];
} MsvcCatchableTypeArray;

typedef struct MsvcThrowInfo {
    unsigned                      attributes;
    void                         *pmfnUnwind;
    void                         *pForwardCompat;
    const MsvcCatchableTypeArray *pCatchableTypeArray;
} MsvcThrowInfo;

/* Pointer to the (sub)object of the thrown object that a catch clause sees. */
static inline void *Msvc_AdjustThis(void *obj, const MsvcPMD *pmd)
{
    char *p = (char *)obj;
    if (pmd->pdisp >= 0) {
        char *vbtable = *(char **)(p + pmd->pdisp);
        p += pmd->pdisp + *(int *)(vbtable + pmd->vdisp);
    }
    return p + pmd->mdisp;
}

#endif
