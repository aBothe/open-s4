/* util/DwordVectorConstructWithValue.cpp - 0x410AB0: the constructor of a dword vector with one element (cdecl, two arguments).
 * Callers: 0x46B620 (OwnerTables::Construct, the first size) and 0x40DFC0 (the same pattern). The listing, in order: the allocator
 * byte is the low byte of the vector's address; first = operator new(4); first is stored, then, when it is not null, the dword the
 * second argument points to is stored in it; last = end = first + 4 (also when the allocation failed). Returns the vector. */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/DwordVector.hpp"

namespace util {

/* 0x410AB0 (cdecl, two arguments: the vector, a pointer to the first dword; ret 0; returns the vector) */
DwordVector *ConstructDwordVectorWithValue(DwordVector *vector, const uint32_t *value)
{
    vector->alloc = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(vector));
    uint32_t *const element = static_cast<uint32_t *>(game_new(4));
    vector->first = element;
    if (element != nullptr)
        *element = *value;
    vector->last = reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(element) + 4u);
    vector->end = vector->last;
    return vector;
}

} /* namespace util */

/* 0x410AB0 (cdecl, two arguments; ret 0; returns the vector) */
util::DwordVector *CC_CDECL S4R_DwordVector_ConstructWithValue_410AB0(util::DwordVector *vector, const uint32_t *value)
{
    util::ConstructDwordVectorWithValue(vector, value);
    S4R_NO_TAIL_JUMP();
    return vector;
}
