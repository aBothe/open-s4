/* msvc6_ehvec.h - the MSVC 6 runtime's array iterators (the "eh vector" constructor and destructor iterators):
 *   0x5B0286 (stdcall, ret 0x10) calls a destructor on each element of an array, last element first;
 *   0x5B03B6 (stdcall, ret 0x14) calls a constructor on each element, first element first.
 * Each per-element function is a thiscall taking the element address. Their SEH frames are dropped here: when an element
 * function throws, the originals destroy the elements already built (0x5B0306). The game's exceptions are not emulated
 * through these iterators (see msvc6_exception.h), so the port keeps only the normal path. The runtime helpers belong to no
 * class, so they are free functions in namespace msvc6. */
#ifndef S4R_MSVC6_EHVEC_H
#define S4R_MSVC6_EHVEC_H

#include "msvc6.h"

namespace msvc6 {

/* 0x5B0286: for i = count - 1 down to 0, destructor(base + i * elementSize). Nothing is called for count <= 0. */
void EhVectorDestructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *destructor)(void *));

/* 0x5B03B6: for i = 0 up to count - 1, constructor(base + i * elementSize). The destructor is kept for the unwind path, which
   is not ported; it is not called. */
void EhVectorConstructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *constructor)(void *),
                                 void (CC_THISCALL *destructor)(void *));

} /* namespace msvc6 */

/* the hook entries (stdcall, the arguments of the originals) */
void CC_STDCALL S4R_EhVectorDestructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *destructor)(void *));
void CC_STDCALL S4R_EhVectorConstructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *constructor)(void *),
                                                void (CC_THISCALL *destructor)(void *));

#endif
