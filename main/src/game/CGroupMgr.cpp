/* game/CGroupMgr.cpp - the indexing slots 3 and 4 of CGroupMgr (0x474650, 0x474680), see game/CGroupMgr.hpp */
#include "s4.h"
#include "game/CGroupMgr.hpp"

/* the entries are 204 bytes (0xCC) apart from +0x68 */
int32_t CGroupMgr::ValueAt68(uint32_t a, uint32_t b)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + 0x68 + EntryIndex(a, b) * 0xCC);
}

uint8_t *CGroupMgr::AddressAt6C(uint32_t a, uint32_t b)
{
    return reinterpret_cast<uint8_t *>(this) + 0x6C + EntryIndex(a, b) * 0xCC;
}

int32_t CC_THISCALL S4R_CGroupMgr_ValueAt68(CGroupMgr *self, uint32_t a, uint32_t b)
{
    int32_t value = self->ValueAt68(a, b);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t *CC_THISCALL S4R_CGroupMgr_AddressAt6C(CGroupMgr *self, uint32_t a, uint32_t b)
{
    uint8_t *address = self->AddressAt6C(a, b);
    S4R_NO_TAIL_JUMP();
    return address;
}

/* the flags are one byte each at +4 (99 of them); the entries follow from +0x68 */
void CGroupMgr::DrainEntry(uint32_t a, uint32_t b)
{
    uint8_t *entry = reinterpret_cast<uint8_t *>(this) + 0x68 + EntryIndex(a, b) * 0xCC;
    int32_t *count = reinterpret_cast<int32_t *>(entry);
    while (*count > 0) {
        int32_t old = *count;
        uint16_t word = *reinterpret_cast<uint16_t *>(entry + 2 + 2 * old);
        typedef void(CC_THISCALL * Fn)(CGroupMgr *, uint32_t, uint32_t, uint32_t);
        reinterpret_cast<Fn>(VFUNC(this, 6))(this, a, b, word);
        if (*count >= old)
            --*count;
        if (*count <= 0)
            break;
    }
}

void CGroupMgr::ClearEntries()
{
    uint8_t *base = reinterpret_cast<uint8_t *>(this);
    for (uint32_t k = 0; k < 0x63; ++k)
        base[4 + k] = 0;
    for (uint32_t k = 0; k < 99; ++k)
        *reinterpret_cast<int32_t *>(base + 0x68 + k * 0xCC) = 0;
}

int32_t CGroupMgr::FlagBit0(uint32_t a, uint32_t b)
{
    return reinterpret_cast<uint8_t *>(this)[4 + EntryIndex(a, b)] & 1;
}

void CC_THISCALL S4R_CGroupMgr_ClearEntries(CGroupMgr *self)
{
    self->ClearEntries();
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CGroupMgr_FlagBit0(CGroupMgr *self, uint32_t a, uint32_t b)
{
    int32_t bit = self->FlagBit0(a, b);
    S4R_NO_TAIL_JUMP();
    return bit;
}

void CC_THISCALL S4R_CGroupMgr_DrainEntry(CGroupMgr *self, uint32_t a, uint32_t b)
{
    self->DrainEntry(a, b);
    S4R_NO_TAIL_JUMP();
}
