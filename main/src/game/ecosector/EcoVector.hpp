/* game/ecosector/EcoVector.hpp - EcoVector: the vector header of an eco sector's record lists (begin, end and storage end; the
   tag byte at +0 is the kind of the list, the record size is set by its user). The layout is the one the sector's constructor
   and destructor use (CEcoSector_Ctor.cpp, CEcoSector_Dtor.cpp). */
#ifndef S4R_GAME_ECOSECTOR_ECOVECTOR_HPP
#define S4R_GAME_ECOSECTOR_ECOVECTOR_HPP

#include "msvc6.h"

namespace game::ecosector {

struct EcoVector {
    uint8_t  tag;      /* +0: the kind byte (set by the constructor) */
    uint8_t  pad1[3];
    uint32_t begin;    /* +4 */
    uint32_t end;      /* +8 */
    uint32_t capacity; /* +0xC: the storage end */

    /* 0x476FA0 (thiscall, no arguments; ret 0): the element count of a vector of 0x30-byte records. 0 when begin is null;
       otherwise (end - begin) as a signed dword divided by 48 (the original's magic multiply, rounded toward zero). */
    int32_t Count48() const
    {
        if (begin == 0)
            return 0;
        return static_cast<int32_t>(end - begin) / 48;
    }

    /* 0x4FC190 (thiscall, no arguments; ret 0): the element count of a vector of 8-byte items. 0 when begin is null (the original
       returns 0 then); otherwise (end - begin) as a signed dword shifted right by 3. */
    int32_t Count8() const
    {
        if (begin == 0)
            return 0;
        return static_cast<int32_t>(end - begin) >> 3;
    }

    /* 0x423B60 (thiscall, three stack arguments: pos, count, the address of the byte to insert; ret 0xC): vector<byte>::insert(pos, count,
       value). Elements are one byte. The storage is grown as size + max(size, count), the new block comes from game_new and the old one
       goes to game_delete. The eax left at the ret is not reproduced: no caller reads it. */
    void InsertBytes(uint32_t pos, uint32_t count, const void *value);

    /* 0x476D10 (thiscall, no arguments; ret 0): the destructor of a vector of EcoSectorQueue records (0x30 bytes, each a
       msvc6::DequeRecord<uint16_t> at +0). Every record is drained from its front (see msvc6_deque.h), then the storage is freed
       (operator delete) and begin, end and capacity are zeroed. Called for the eco sector's list at +0x188 by ~CEcoSector. */
    void DestroyQueueRecords();

};
static_assert(sizeof(EcoVector) == 0x10, "EcoVector is 0x10 bytes");

} /* namespace game::ecosector */

int32_t CC_THISCALL S4R_EcoVector_Count48(const game::ecosector::EcoVector *self); /* 0x476FA0 */
int32_t CC_THISCALL S4R_EcoVector_Count8(const game::ecosector::EcoVector *self); /* 0x4FC190 */
void CC_THISCALL S4R_EcoVector_InsertBytes(game::ecosector::EcoVector *self, uint32_t pos, uint32_t count, const void *value); /* 0x423B60 (ret 0xC) */
void CC_THISCALL S4R_EcoVector_DestroyQueueRecords(game::ecosector::EcoVector *self); /* 0x476D10 (ret 0) */

#endif
