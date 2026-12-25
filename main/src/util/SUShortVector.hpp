/* util/SUShortVector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SUSHORTVECTOR_HPP
#define S4R_SUSHORTVECTOR_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

/* std::vector<unsigned short> of the eco sectors: the VC6 layout and the growth of msvc6::Vector<T> (PushBack and
   InsertN are the generic ones) */
namespace util {
using SUShortVector = msvc6::Vector<uint16_t>;
}

/* 0x41E3F0 (thiscall, pos, count and value as stack arguments, ret 0xC): the fill insert, see SUShortVector.cpp */
void CC_THISCALL S4R_SUShortVector_InsertN(util::SUShortVector *self, uint16_t *pos, uint32_t count, const uint16_t *value);

/* 0x4348D0 (thiscall, no arguments; ret 0): the element count, the same as msvc6::Vector::Size() (0 when first is null) */
uint32_t CC_THISCALL S4R_SUShortVector_Size(util::SUShortVector *self);
/* 0x4348F0 (thiscall, two stack arguments: dest and src; ret 8): msvc6::Vector::CopyDown, the same as 0x4632A0 and 0x4635C0 */
uint16_t *CC_THISCALL S4R_SUShortVector_CopyDown(util::SUShortVector *self, uint16_t *dest, uint16_t *src);
/* 0x434930 (thiscall, two stack arguments: first and last; ret 8): a bare ret 8 on disk, so destroying a uint16 range does nothing */
void CC_THISCALL S4R_SUShortVector_DestroyRange(util::SUShortVector *self, uint16_t *first, uint16_t *last);
/* 0x442240 (thiscall, pos and the value's address as stack arguments; ret 8; eax is the new element's position): the insert of one word */
uint16_t *CC_THISCALL S4R_SUShortVector_Insert(util::SUShortVector *self, uint16_t *pos, const uint16_t *value);
/* 0x442810 (cdecl, two stack arguments: dest and src; plain ret; eax is dest): copies one word from src to dest unless dest is null */
uint16_t *CC_CDECL S4R_SUShortVector_CopyWord(uint16_t *dest, const uint16_t *src);
/* 0x41E3C0 (thiscall, no arguments; plain ret): the vector destructor of the 16-byte vectors (the eco sector ids): operator delete of
   the block at first (+4, not checked for null, as the original), then first, last and end are null */
void CC_THISCALL S4R_SUShortVector_Free(util::SUShortVector *self);

#endif
