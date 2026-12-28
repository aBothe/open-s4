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

#include "engine/ExeImage.hpp"

#include "engine/ExeImage.hpp"

/* S4R_NO_TAIL_JUMP(): an empty asm statement with a memory clobber. The compiler cannot turn a call before it into a tail jump, so a
   rebuilt function that ends in a call keeps its own ret N (the stack check, tools\checkrets.py, compares it with the original). */
#define S4R_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")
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
 * std::basic_string (char and wchar_t): msvc6_string.h
 * ------------------------------------------------------------------------- */
#include "msvc6_runtime.hpp"
#include "msvc6_string.h"

namespace msvc6 {
/* MSVCP60 imports used by S4_Main, called through S4_Main's IAT so the very same DLL code runs. */
#define MSVCP60_Lockit_ctor msvcp_lockit_ctor  /* std::_Lockit */
#define MSVCP60_Lockit_dtor msvcp_lockit_dtor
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

/* the empty list of the MSVC6 std::list head: a 0x20-byte node (the caller allocates it) whose prev (+0) and next (+4) both
   point to itself. The constructors of the settler roles and the census use it; the list head is the node returned here. */
inline void *InitListSentinel(void *node)
{
    *(void **)node = node;
    *(void **)((char *)node + 4) = node;
    return node;
}


#include "msvc6_exception.h"
#include "msvc6_msvcp.h"

#endif
