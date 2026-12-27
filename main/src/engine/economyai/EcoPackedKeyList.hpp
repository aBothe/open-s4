/*
 * EcoPackedKeyList.hpp - an object of EconomyAI.dll with the vtable 0x19816158 (base table 0x198160D0) that holds a dword list
 * (begin, end, capacity end) of packed keys. The class name is a guess from the list operations. Its constructor (0x19804440)
 * is not rebuilt: its only flag read is taken from a local in the listing, which is not understood yet.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPACKEDKEYLIST_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPACKEDKEYLIST_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoPackedKeyList {
public:
    /* 0x198044C0 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x198044E0 (thiscall, ret 0): destructor body. Frees the list block, clears begin, end and capacity end, stores the base
     * vtable. (The loop that copies the entries between end and begin in the listing runs zero times.) */
    void DestructorBody();
    /* 0x198046A0 (thiscall, two arguments: the low and the high 16 bits of the key; ret 8; returns bool): true when the list
     * holds the key (highPart << 16) + lowPart */
    bool ContainsPackedKey(int32_t lowPart, int32_t highPart);
    /* 0x19804670 (thiscall, ret 0; returns false): vtable slot 3; the name is a guess (constant result) */
    bool ReturnsFalseSlotThree();
    /* 0x19804680 (thiscall, ret 0; returns true): vtable slot 4; the name is a guess (constant result) */
    bool ReturnsTrueSlotFour();
    /* 0x19804690 (thiscall, ret 0; returns true): vtable slot 5; the name is a guess (constant result) */
    bool ReturnsTrueSlotFive();

    void *vtable;                               /* +0x00: 0x19816158 */
    uint8_t unmappedBeforeBegin[0x38 - sizeof(void *)];
    int32_t *begin;                             /* +0x38 */
    int32_t *end;                               /* +0x3C */
    int32_t *capacityEnd;                       /* +0x40 */
};

static_assert(offsetof(EcoPackedKeyList, vtable) == 0x00, "EcoPackedKeyList::vtable");
static_assert(offsetof(EcoPackedKeyList, begin) == 0x38, "EcoPackedKeyList::begin");
static_assert(offsetof(EcoPackedKeyList, end) == 0x3C, "EcoPackedKeyList::end");
static_assert(offsetof(EcoPackedKeyList, capacityEnd) == 0x40, "EcoPackedKeyList::capacityEnd");

/* hook thunks of EcoPackedKeyList (original calling convention, ret N as the listing) */
void *CC_THISCALL S4R_EcoPackedKeyList_DeletingDestructor(EcoPackedKeyList *self, uint32_t flags);
void CC_THISCALL S4R_EcoPackedKeyList_DestructorBody(EcoPackedKeyList *self);
bool CC_THISCALL S4R_EcoPackedKeyList_ContainsPackedKey(EcoPackedKeyList *self, int32_t lowPart, int32_t highPart);
bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsFalseSlotThree(EcoPackedKeyList *self);
bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsTrueSlotFour(EcoPackedKeyList *self);
bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsTrueSlotFive(EcoPackedKeyList *self);

} /* namespace engine::economyai */

#endif
