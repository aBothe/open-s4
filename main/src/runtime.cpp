/**
 * @file runtime.cpp
 * @brief -
 * @details
 *   the few run-time pieces the MSVC C++ ABI expects from a C++ runtime
 */

/*
 * runtime.cpp - the few run-time pieces the MSVC C++ ABI expects from a C++ runtime
 *
 * The rebuild is compiled for the MSVC ABI but linked against MinGW's C startup
 * code, and without a C++ standard library. What the compiler needs is here:
 *   - operator new / delete: the game's own (0x5B0242 / 0x5AFEF6, MSVCRT through
 *     the game's IAT), so objects can be freed by either side;
 *   - _purecall: the game's (0x5B037A), for pure virtual slots of abstract classes;
 *   - __chkstk: called for stack frames over 4 KB to touch each new stack page;
 *   - _fltused, and the catch (T&) emulation S4R_CatchTypeHandler (msvc6.h).
 */
#include "s4.h"
#include "msvc6_crt.h"

using msvc6::CatchTypeFrame;
using msvc6::MsvcCatchableType;
using msvc6::MsvcCatchableTypeArray;
using msvc6::MsvcThrowInfo;

void *operator new(size_t size) { return game_new(size); }
void *operator new[](size_t size) { return game_new(size); }
void  operator delete(void *p) noexcept { game_delete(p); }
void  operator delete[](void *p) noexcept { game_delete(p); }
void  operator delete(void *p, size_t) noexcept { game_delete(p); }
void  operator delete[](void *p, size_t) noexcept { game_delete(p); }

extern "C" int CC_CDECL _purecall() { return game_purecall(); }

/* the MSVC ABI marks objects that use floating point with a reference to _fltused (CSoundManager.cpp) */
extern "C" int _fltused = 0;

/* __chkstk: eax = frame size. Probe every page from the current stack pointer down, then move
 * esp down by eax and return (the return address is taken from the old stack top). */
__asm__(".text\n"
        ".globl __chkstk\n"
        "__chkstk:\n"
        "  pushl %ecx\n"
        "  leal  8(%esp), %ecx\n"
        "1:\n"
        "  cmpl  $0x1000, %eax\n"
        "  jb    2f\n"
        "  subl  $0x1000, %ecx\n"
        "  testl %ecx, (%ecx)\n"
        "  subl  $0x1000, %eax\n"
        "  jmp   1b\n"
        "2:\n"
        "  subl  %eax, %ecx\n"
        "  testl %ecx, (%ecx)\n"
        "  movl  %esp, %eax\n"
        "  movl  %ecx, %esp\n"
        "  movl  (%eax), %ecx\n"
        "  pushl 4(%eax)\n"
        "  ret\n");

/* catch (T&) emulation used by CATCH_TYPE_TRY (msvc6.h): what __CxxFrameHandler does for a single
 * catch clause of a class type, matched by the decorated name of one of the thrown object's
 * catchable types. */
extern "C" EXCEPTION_DISPOSITION CC_CDECL S4R_CatchTypeHandler(EXCEPTION_RECORD *rec, void *frame, CONTEXT *ctx, void *dispatcher)
{
    (void)ctx;
    (void)dispatcher;
    if (rec->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND))
        return ExceptionContinueSearch;
    if (rec->ExceptionCode != MSVC_CPP_EXCEPTION_CODE || rec->NumberParameters < 3 ||
        rec->ExceptionInformation[0] != MSVC_EH_MAGIC_VC6)
        return ExceptionContinueSearch;
    void                *object    = (void *)rec->ExceptionInformation[1];
    const MsvcThrowInfo *throwInfo = (const MsvcThrowInfo *)rec->ExceptionInformation[2];
    if (throwInfo == NULL || object == NULL) /* "throw;" rethrow */
        return ExceptionContinueSearch;
    CatchTypeFrame               *f     = (CatchTypeFrame *)frame;
    const MsvcCatchableTypeArray *types = throwInfo->pCatchableTypeArray;
    const MsvcCatchableType      *match = NULL;
    for (int t = 0; t < types->nCatchableTypes && !match; t++)
        if (strcmp(types->arrayOfCatchableTypes[t]->pType->name, f->typeName) == 0)
            match = types->arrayOfCatchableTypes[t];
    if (!match)
        return ExceptionContinueSearch;
    {   /* what a catch body may read of the object, kept before the object is destroyed */
        unsigned n = (unsigned)match->sizeOrOffset < sizeof f->thrown ? (unsigned)match->sizeOrOffset : (unsigned)sizeof f->thrown;
        memcpy(f->thrown, Msvc_AdjustThis(object, &match->thisDisplacement), n);
    }

    Seh_UnwindTo(frame, rec); /* destructors of everything between the throw and this frame */
    /* the thrown object still lives below this handler's stack: destroy it now (the catch bodies
       read f->thrown instead) */
    if (throwInfo->pmfnUnwind)
        ((void (CC_THISCALL *)(void *))throwInfo->pmfnUnwind)(object);
    __builtin_longjmp(f->jmpBuf, 1);
}
__asm__(".safeseh _S4R_CatchTypeHandler");

/* C++ exception support (build.cmd: -fexceptions). type_info's vtable: the compiler's catch records refer to it; the handler
 * (__CxxFrameHandler3 of MSVCRT) matches types by their names only. */
__asm__(".section .rdata,\"dr\"\n"
        ".globl \"??_7type_info@@6B@\"\n"
        "\"??_7type_info@@6B@\":\n"
        "  .long 0\n"
        ".text\n");

/* called when an exception leaves a noexcept function or a destructor */
extern "C" void __std_terminate() { __builtin_trap(); }
