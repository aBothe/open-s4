/* util/DwordVector.hpp - a vector of dwords as the game's MSVC 6 code uses it (no game class: a helper, see s4.h) */
#ifndef S4R_DWORDVECTOR_HPP
#define S4R_DWORDVECTOR_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

/* DwordVector.cpp */

namespace util {

/* std::vector<uint32_t> (the lists of the animal manager): the VC6 layout of msvc6::Vector<T>, first at +4, last at +8,
   end (the capacity) at +0xC. Its InsertN is the generic fill insert (0x410860, see S4R_DwordVector_InsertN). */
using DwordVector = msvc6::Vector<uint32_t>;

/* 0x417E80 (cdecl, three arguments): copies the dwords of [first, last) to dest and returns the end of the copy */
uint32_t *CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest);

/* 0x40DF00 (cdecl, one argument: the vector; ret): the largest dword of the vector (unsigned), 0 when it is empty */
uint32_t MaxDword(const DwordVector *vec);

/* 0x410AB0 (cdecl, two arguments: the vector, a pointer to the first dword; ret 0; returns the vector): the one-element
   constructor, in DwordVectorConstructWithValue.cpp */
DwordVector *ConstructDwordVectorWithValue(DwordVector *vector, const uint32_t *value);

}

static_assert(sizeof(util::DwordVector) == 0x10, "util::DwordVector size");

/* the hook entries */
void CC_THISCALL S4R_DwordVector_InsertN(util::DwordVector *self, uint32_t *pos, uint32_t count, const uint32_t *value);
void CC_THISCALL S4R_DwordVector_InsertN_42F6E0(util::DwordVector *self, uint32_t *pos, uint32_t count, const uint32_t *value); /* 0x42F6E0 (thiscall, ret 0xC): the same fill insert for another dword vector (the caller of 0x500AA0) */
util::DwordVector *CC_THISCALL S4R_DwordVector_Construct_5015F0(util::DwordVector *self, const uint8_t *allocByte); /* 0x5015F0 (thiscall, ret 4; returns self): the empty-vector constructor, any msvc6::Vector<T> (the code does not depend on T) */
uint32_t *CC_CDECL S4R_CopyDwords(const uint32_t *first, const uint32_t *last, uint32_t *dest);
uint32_t CC_CDECL S4R_DwordVector_MaxDword(const util::DwordVector *vec); /* 0x40DF00 (cdecl, ret): util::MaxDword */
util::DwordVector *CC_CDECL S4R_DwordVector_ConstructWithValue_410AB0(util::DwordVector *vector, const uint32_t *value); /* 0x410AB0 (cdecl, two arguments; ret 0; returns the vector) */

#endif
