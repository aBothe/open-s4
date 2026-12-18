/* msvc6_ehvec.cpp - the MSVC 6 eh vector destructor iterator (0x5B0286) and eh vector constructor iterator (0x5B03B6), with their
 * stdcall thunks. The SEH frames of the originals are not ported, and the unwind destruction at 0x5B0306 is dropped with them
 * (see msvc6_ehvec.h). The two iterators are free functions in namespace msvc6; there is no class. */
#include "msvc6_ehvec.h"

namespace msvc6 {

/* 0x5B0286: the element pointer starts at base + count * elementSize; each step moves it back by one element and calls the
   destructor with the element as this. The count is decremented before each test, so no call is made when count <= 0. */
void EhVectorDestructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *destructor)(void *))
{
    uint8_t *element = static_cast<uint8_t *>(base) + static_cast<uint32_t>(count) * elementSize;
    int32_t remaining = count;
    while (--remaining >= 0) {
        element -= elementSize;
        destructor(element);
    }
}

/* 0x5B03B6: the element pointer starts at base; each step calls the constructor with the element as this, then moves forward by
   one element. The destructor is not called here (the unwind path is not ported). */
void EhVectorConstructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *constructor)(void *),
                                 void (CC_THISCALL *destructor)(void *))
{
    (void)destructor;
    uint8_t *element = static_cast<uint8_t *>(base);
    for (int32_t i = 0; i < count; ++i) {
        constructor(element);
        element += elementSize;
    }
}

} /* namespace msvc6 */

void CC_STDCALL S4R_EhVectorDestructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *destructor)(void *))
{
    msvc6::EhVectorDestructorIterator(base, elementSize, count, destructor);
}

void CC_STDCALL S4R_EhVectorConstructorIterator(void *base, uint32_t elementSize, int32_t count, void (CC_THISCALL *constructor)(void *),
                                                void (CC_THISCALL *destructor)(void *))
{
    msvc6::EhVectorConstructorIterator(base, elementSize, count, constructor, destructor);
}
