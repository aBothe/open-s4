/*
 * msvc6.h - ABI glue for interoperating with code compiled by Visual C++ 6.0
 *
 * S4_Main.exe (2003, VC6 SP5) is C++. The rebuild is C++ as well, compiled by
 * clang for the MSVC ABI (i686-pc-windows-msvc), so classes, virtual function
 * tables, __thiscall member functions and name decoration follow the same rules
 * as the original. What still needs glue is listed here:
 *   - calling conventions of functions at fixed addresses or in the game's IAT
 *   - std::basic_string<char> / <unsigned short> from MSVCP60.DLL, driven through
 *     the game's IAT so the very same library code runs on the very same objects
 *   - the data structures behind MSVC C++ exceptions (throw info, type descriptors);
 *     the rebuild is compiled without C++ exceptions, see winmain.cpp and CConfigManager.cpp
 * No C++ standard library is used (its std::string is not VC6's).
 */
#ifndef S4R_MSVC6_H
#define S4R_MSVC6_H

#include <windows.h>
#include <stdarg.h>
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

/* i-th virtual function of an object of the original code (MSVC: vtable pointer at offset 0). */
#define VFUNC(obj, i) ((*(void ***)(obj))[i])

/* placement new (no <new> without the standard library) */
inline void *operator new(size_t, void *where) noexcept { return where; }
inline void  operator delete(void *, void *) noexcept {}

/* ---------------------------------------------------------------------------
 * std::basic_string<char> as laid out by MSVCP60.DLL (16 bytes)
 *
 * Kept trivially copyable on purpose: the original passes strings by value
 * (the callee destroys them), and a trivial struct is passed exactly like VC6
 * passes the object. Construction and destruction are explicit (Init / Free).
 * ------------------------------------------------------------------------- */
namespace msvc6 {
struct MsvcString {
    char     allocator; /* empty allocator object, padded */
    char    *ptr;
    unsigned len;
    unsigned res;

    void        Init(const char *text); /* std::string s(text);  (VC6 inlines _Tidy(false) + assign) */
    void        InitEmpty();            /* std::string s;        (_Tidy(false)) */
    void        Free();                 /* ~std::string()        (_Tidy(true)) */
    void        Assign(const char *text, unsigned n);
    void        Assign(const char *text);
    void        Assign(const MsvcString &other); /* assign(other, 0, npos) */
    const char *CStr() const;                    /* c_str(): "" when there is no buffer */
};

/* MSVCP60 imports used by S4_Main, called through S4_Main's IAT so the very same DLL code runs. */
#define MSVCP60_Tidy    ((void (CC_THISCALL *)(msvc6::MsvcString *, bool))IAT_PTR(0x005C153C))
#define MSVCP60_Assign  ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const char *, unsigned))IAT_PTR(0x005C156C))
#define MSVCP60_EqCStr  ((bool (CC_CDECL *)(const msvc6::MsvcString *, const char *))IAT_PTR(0x005C1430))
#define MSVCP60_NeCStr  ((bool (CC_CDECL *)(const msvc6::MsvcString *, const char *))IAT_PTR(0x005C1494))
#define MSVCP60_EqStr   ((bool (CC_CDECL *)(const msvc6::MsvcString *, const msvc6::MsvcString *))IAT_PTR(0x005C14C4))
#define MSVCP60_AssignStr ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const msvc6::MsvcString *, unsigned, unsigned))IAT_PTR(0x005C1594))
#define MSVCP60_CompareCStr ((int (CC_THISCALL *)(const msvc6::MsvcString *, unsigned, unsigned, const char *, unsigned))IAT_PTR(0x005C142C))
#define MSVCP60_CopyCtor ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const msvc6::MsvcString *))IAT_PTR(0x005C13B0))
#define MSVCP60_CtorAlloc ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const void *))IAT_PTR(0x005C1568))
#define MSVCP60_npos    (*(const unsigned *)IAT_PTR(0x005C1558))
#define MSVCP60_Lockit_ctor ((void *(CC_THISCALL *)(void *))IAT_PTR(0x005C1538))  /* std::_Lockit */
#define MSVCP60_Lockit_dtor ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1534))
#define MsvcString_Nullstr ((const char *)IAT_PTR(0x005C1478)) /* "" used when a std::string has no buffer */

inline void MsvcString::InitEmpty()
{
    allocator = 0;
    MSVCP60_Tidy(this, false);
}

inline void MsvcString::Init(const char *text)
{
    InitEmpty();
    Assign(text);
}

inline void MsvcString::Free() { MSVCP60_Tidy(this, true); }
inline void MsvcString::Assign(const char *text, unsigned n) { MSVCP60_Assign(this, text, n); }
inline void MsvcString::Assign(const char *text) { MSVCP60_Assign(this, text, (unsigned)strlen(text)); }
inline void MsvcString::Assign(const MsvcString &other) { MSVCP60_AssignStr(this, &other, 0, MSVCP60_npos); }
inline const char *MsvcString::CStr() const { return ptr ? ptr : MsvcString_Nullstr; }

/* std::basic_string<unsigned short> (VC6's std::wstring), same layout; the reference count is the byte before the buffer */
struct MsvcWString {
    char     allocator;
    wchar_t *ptr;
    unsigned len;
    unsigned res;

    void           InitEmpty();
    void           Free();
    void           Assign(const wchar_t *text, unsigned n);
    void           Assign(const MsvcWString &other);
    const wchar_t *CStr() const;
};
#define MSVCP60_WTidy      ((void (CC_THISCALL *)(msvc6::MsvcWString *, bool))IAT_PTR(0x005C14DC))
#define MSVCP60_WAssign    ((msvc6::MsvcWString * (CC_THISCALL *)(msvc6::MsvcWString *, const wchar_t *, unsigned))IAT_PTR(0x005C14A0))
#define MSVCP60_WAssignStr ((msvc6::MsvcWString * (CC_THISCALL *)(msvc6::MsvcWString *, const msvc6::MsvcWString *, unsigned, unsigned))IAT_PTR(0x005C150C))
#define MSVCP60_WGrow      ((bool (CC_THISCALL *)(msvc6::MsvcWString *, unsigned, bool))IAT_PTR(0x005C1414))  /* _Grow(n, keep) */
#define MSVCP60_Grow       ((bool (CC_THISCALL *)(msvc6::MsvcString *, unsigned, bool))IAT_PTR(0x005C154C))   /* _Grow(n, keep) */
#define MSVCP60_WErase     ((msvc6::MsvcWString * (CC_THISCALL *)(msvc6::MsvcWString *, unsigned, unsigned))IAT_PTR(0x005C14C8))
#define MSVCP60_Wnpos      (*(const unsigned *)IAT_PTR(0x005C1508))
#define MsvcWString_Nullstr ((const wchar_t *)IAT_PTR(0x005C14D8))

inline void MsvcWString::InitEmpty()
{
    allocator = 0;
    MSVCP60_WTidy(this, false);
}
inline void MsvcWString::Free() { MSVCP60_WTidy(this, true); }
inline void MsvcWString::Assign(const wchar_t *text, unsigned n) { MSVCP60_WAssign(this, text, n); }
inline void MsvcWString::Assign(const MsvcWString &other) { MSVCP60_WAssignStr(this, &other, 0, MSVCP60_Wnpos); }
inline const wchar_t *MsvcWString::CStr() const { return ptr ? ptr : MsvcWString_Nullstr; }
}

/* ---------------------------------------------------------------------------
 * MSVC C++ exception data (x86, absolute pointers)
 * ------------------------------------------------------------------------- */
#define MSVC_CPP_EXCEPTION_CODE 0xE06D7363u /* 'msc' | 0xE0000000 */
#define MSVC_EH_MAGIC_VC6       0x19930520u

namespace msvc6 {
struct MsvcTypeDescriptor {
    const void *vftable;
    void       *spare;
    char        name[1]; /* decorated name, e.g. ".?AVbad_alloc@std@@" */
};

struct MsvcPMD {
    int mdisp; /* member displacement */
    int pdisp; /* vbtable displacement, -1 if no virtual base */
    int vdisp; /* displacement inside vbtable */
};

struct MsvcCatchableType {
    unsigned                  properties;
    const MsvcTypeDescriptor *pType;
    MsvcPMD                   thisDisplacement;
    int                       sizeOrOffset;
    void                     *copyFunction;
};

struct MsvcCatchableTypeArray {
    int                      nCatchableTypes;
    const MsvcCatchableType *arrayOfCatchableTypes[1];
};

struct MsvcThrowInfo {
    unsigned                      attributes;
    void                         *pmfnUnwind;
    void                         *pForwardCompat;
    const MsvcCatchableTypeArray *pCatchableTypeArray;
};

/* Pointer to the (sub)object of the thrown object that a catch clause sees. */
inline void *Msvc_AdjustThis(void *obj, const MsvcPMD *pmd)
{
    char *p = (char *)obj;
    if (pmd->pdisp >= 0) {
        char *vbtable = *(char **)(p + pmd->pdisp);
        p += pmd->pdisp + *(int *)(vbtable + pmd->vdisp);
    }
    return p + pmd->mdisp;
}
}

/* ---------------------------------------------------------------------------
 * catch (...) without C++ exceptions: an x86 SEH registration record whose
 * handler (S4R_CatchAllHandler, CConfigManager.cpp) unwinds the nested frames with
 * RtlUnwind and resumes after __builtin_setjmp. VC6's catch(...) catches
 * structured exceptions too, and so does this.
 *
 *   CatchAllFrame frame;
 *   if (CATCH_ALL_TRY(frame)) { ...code...; CatchAll_End(frame); }
 *   else { ...catch body... }
 * ------------------------------------------------------------------------- */
namespace msvc6 {
struct CatchAllFrame {
    CatchAllFrame *next;
    void          *handler;
    void          *jmpBuf[5];
};
}

extern "C" EXCEPTION_DISPOSITION CC_CDECL S4R_CatchAllHandler(EXCEPTION_RECORD *rec, void *frame, CONTEXT *ctx,
                                                              void *dispatcher);

inline void *Seh_Head()
{
    void *head;
    __asm__ volatile("movl %%fs:0, %0" : "=r"(head));
    return head;
}

inline void Seh_SetHead(void *head) { __asm__ volatile("movl %0, %%fs:0" : : "r"(head) : "memory"); }

/* RtlUnwind to `frame` (runs the handlers of all nested frames), called the way the CRT's
 * _global_unwind2 does: RtlUnwind may clobber every register, so save the callee-saved ones. */
inline void Seh_UnwindTo(void *frame, EXCEPTION_RECORD *rec)
{
    __asm__ volatile("pushl %%ebx\n\t"
                     "pushl %%esi\n\t"
                     "pushl %%edi\n\t"
                     "pushl %%ebp\n\t"
                     "pushl $0\n\t"
                     "pushl %1\n\t"
                     "pushl $1f\n\t"
                     "pushl %0\n\t"
                     "call  _RtlUnwind@16\n"
                     "1:\n\t"
                     "popl  %%ebp\n\t"
                     "popl  %%edi\n\t"
                     "popl  %%esi\n\t"
                     "popl  %%ebx\n\t"
                     :
                     : "r"(frame), "r"(rec)
                     : "eax", "ecx", "edx", "memory");
}

/* true on the first pass (frame registered), false when an exception was caught (frame removed) */
#define CATCH_ALL_TRY(frame)                                                      \
    (__builtin_setjmp((void **)(frame).jmpBuf) ? (Seh_SetHead((frame).next), false) \
                                               : ((frame).handler = (void *)S4R_CatchAllHandler, \
                                                  (frame).next = (CatchAllFrame *)Seh_Head(), Seh_SetHead((void *)&(frame)), true))
inline void CatchAll_End(volatile msvc6::CatchAllFrame &frame) { Seh_SetHead(frame.next); }

/* ---------------------------------------------------------------------------
 * catch (T&) for one class type T, by its decorated name (".?AVCBBFileException@@"):
 * the handler (S4R_CatchTypeHandler, runtime.cpp) only takes MSVC C++ exceptions
 * whose catchable types include T, unwinds the nested frames, destroys the thrown
 * object (as the CRT does after the catch body) and resumes after __builtin_setjmp. A catch body
 * that reads the object uses frame.thrown, a copy of its first bytes made before it is destroyed
 * (the real object lies below the stack the body runs on). Anything else passes on to the outer
 * handlers.
 *
 *   CatchTypeFrame frame;
 *   if (CATCH_TYPE_TRY(frame, ".?AVCBBFileException@@")) { ...; CatchType_End(frame); }
 *   else { ...catch body... }
 * ------------------------------------------------------------------------- */
namespace msvc6 {
struct CatchTypeFrame {
    CatchTypeFrame *next;
    void           *handler;
    void           *jmpBuf[5];
    const char     *typeName;
    unsigned char   thrown[0x120]; /* the first bytes of the caught object (set by the handler) */
};
}

extern "C" EXCEPTION_DISPOSITION CC_CDECL S4R_CatchTypeHandler(EXCEPTION_RECORD *rec, void *frame, CONTEXT *ctx,
                                                               void *dispatcher);

#define CATCH_TYPE_TRY(frame, name)                                                            \
    ((frame).typeName = (name),                                                                \
     __builtin_setjmp((void **)(frame).jmpBuf) ? (Seh_SetHead((frame).next), false)            \
                                               : ((frame).handler = (void *)S4R_CatchTypeHandler, \
                                                  (frame).next = (CatchTypeFrame *)Seh_Head(),  \
                                                  Seh_SetHead((void *)&(frame)), true))
inline void CatchType_End(volatile msvc6::CatchTypeFrame &frame) { Seh_SetHead(frame.next); }

/* ------------------------------------------------------------------------- *
 * A node of VC6's std::_Tree (std::map / std::set): 0x24 bytes. The nil node
 * of a tree is shared per element type and reference counted under _Lockit
 * (CConfigManager.cpp does the same for its map). The value at +0x10 is the
 * pair of the element; the colour at +0x20 is 1 (black) for the nil node.
 * ------------------------------------------------------------------------- */
namespace msvc6 {
struct TreeNode {
    TreeNode *left;        /* +0x00 */
    TreeNode *parent;      /* +0x04 */
    TreeNode *right;       /* +0x08 */
    unsigned char pad0C[4];    /* +0x0C */
    unsigned char value[0x10]; /* +0x10: the element (not used by the constructors) */
    int       color;       /* +0x20: 1 black, 0 red */
};
static_assert(offsetof(TreeNode, left) == 0x00, "TreeNode::left");
static_assert(offsetof(TreeNode, parent) == 0x04, "TreeNode::parent");
static_assert(offsetof(TreeNode, right) == 0x08, "TreeNode::right");
static_assert(offsetof(TreeNode, value) == 0x10, "TreeNode::value");
static_assert(offsetof(TreeNode, color) == 0x20, "TreeNode::color");
static_assert(sizeof(TreeNode) == 0x24, "TreeNode is 0x24 bytes");
}

#endif
