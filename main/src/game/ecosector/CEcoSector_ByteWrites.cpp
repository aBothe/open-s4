/**
 * @file CEcoSector_ByteWrites.cpp
 * @brief CEcoSector: byte writes into the sector's byte tables
 * @details
 *   Hooks: `AddToBytes358` (0x49DBB0), `AddAmountByKey398` (0x49DC50), `AddAmountByKey374` (0x49DD80),
 *   `SetByte384` (0x49DCF0), `StoreDwordV3A8` (0x49DD10). Both AddAmountByKey functions run the same code
 *   (AddAmountByKeyPair) on two vector pairs; the clamp (AddClampedByte) is shared by the three adders.
 *   The signed byte of AddToBytes358 and the unsigned bytes of the other adders use the same clamp, read as int8_t or uint8_t.
 *   Callers outside this folder (raw addresses, not changed here): CNetInputProcessor.cpp calls 0x49DBB0, 0x49DC50,
 *   0x49DD80, 0x49DCF0 and 0x49DD10.
 *   Not hooked: 0x49E760, 0x49E770, 0x49E780 and 0x423B50 (`ret 8`, see EcoRangeDestroy.hpp).
 */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/EcoRangeDestroy.hpp"

namespace game::ecosector {
namespace {

/* One entry of the table at 0x627FF8 used by AddToBytes358: the key and the slot (a byte offset from +0x358). The list
   ends with the key 0 (its slot is -1). */
struct KeySlot {
    uint32_t key;  /* +0 */
    int32_t  slot; /* +4 */
};
static_assert(sizeof(KeySlot) == 8, "KeySlot size");

/* The clamp of 0x49DBB0, 0x49DC50 and 0x49DD80 (the byte is read sign-extended by 0x49DBB0 and zero-extended by the others):
   an amount of 0 gives 0; an amount of 100 gives 100; a positive amount gives 100 when byte + amount is above 100, else
   byte + amount (wrapped to a byte); a negative amount gives 0 when byte + amount is below 0, else byte + amount. */
template <typename ByteT>
void AddClampedByte(ByteT *p, int32_t amount)
{
    if (amount == 0) {
        *p = 0;
        return;
    }
    if (amount == 100) {
        *p = 100;
        return;
    }
    const int32_t sum = static_cast<int32_t>(*p) + amount;
    if (amount > 0) {
        if (sum > 100) {
            *p = 100;
            return;
        }
    } else if (sum < 0) {
        *p = 0;
        return;
    }
    *p = static_cast<ByteT>(*p + amount);
}

/* 0x49DC50 and 0x49DD80 (the same code on two vector pairs): the first index of keys whose byte equals the key (the size of
   keys when none). A zero key byte there changes nothing. Otherwise the amounts' byte at that index takes the amount.
   A null keys.begin faults, as in the original. */
void AddAmountByKeyPair(const EcoVector &keys, EcoVector &amounts, uint32_t key, int32_t amount)
{
    const uint8_t *keyBytes = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(keys.begin));
    uint32_t index = 0;
    if (keys.begin != 0) {
        const uint32_t size = keys.end - keys.begin;
        while (index < size && static_cast<uint32_t>(keyBytes[index]) != key)
            ++index;
    }
    if (keyBytes[index] == 0)
        return;
    uint8_t *p = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(amounts.begin)) + index;
    AddClampedByte(p, amount);
}

} /* namespace */

/* 0x49DBB0 (thiscall, key and amount; ret 8). The table at 0x627FF8 is scanned for the key, stopping at the zero key. */
void CEcoSector::AddToBytes358(uint32_t key, int32_t amount)
{
    if (key == 0x43) {
        /* 0x43 is one past the last slot: only a zero amount does something, it clears the ten bytes of bytes358 */
        if (amount == 0) {
            for (int i = 0; i < 10; ++i)
                bytes358[i] = 0;
        }
        return;
    }
    const KeySlot *table = reinterpret_cast<const KeySlot *>(0x00627FF8u);
    uint32_t i = 0;
    while (table[i].key != 0 && table[i].key != key)
        ++i;
    if (table[i].key == 0xFFFFFFFFu)
        return;
    /* a key missing from the table ends on the terminator: slot -1, which writes at +0x357 (bug of the original, kept) */
    int8_t *p = bytes358 + table[i].slot;
    AddClampedByte(p, amount);
}

/* 0x49DC50 (thiscall, key and amount; ret 8) */
void CEcoSector::AddAmountByKey398(uint32_t key, int32_t amount)
{
    AddAmountByKeyPair(v398, v388, key, amount);
}

/* 0x49DD80 (thiscall, key and amount; ret 8) */
void CEcoSector::AddAmountByKey374(uint32_t key, int32_t amount)
{
    AddAmountByKeyPair(v374, v364, key, amount);
}

/* 0x49DCF0 (thiscall, one byte argument; ret 4): the byte is compared with 1 (cmp byte), and the result is 0x64 or 0 */
void CEcoSector::SetByte384(uint8_t flag)
{
    byte384 = (flag == 1) ? 0x64 : 0;
}

/* 0x49DD10 (thiscall, one dword argument; ret 4). The first three stores are not checked against an empty vector, as in
   the original (a null begin faults there). Byte 3 is stored only for a four-byte vector. */
void CEcoSector::StoreDwordV3A8(uint32_t value)
{
    uint8_t *p = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(v3A8.begin));
    p[0] = static_cast<uint8_t>(value);
    p[1] = static_cast<uint8_t>(value >> 8);
    p[2] = static_cast<uint8_t>(value >> 16);
    if (v3A8.begin != 0 && v3A8.end - v3A8.begin == 4)
        p[3] = static_cast<uint8_t>(value >> 24);
}

/* 0x49DD60 (thiscall, one stack argument: the index; ret 4): the byte at begin + index of v3A8. A null begin is not checked (the
   original reads the byte at index from address 0 + index then). */
uint8_t CEcoSector::ByteV3A8(uint32_t index) const
{
    return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(v3A8.begin) + index);
}

} /* namespace game::ecosector */

using game::ecosector::CEcoSector;

void CC_THISCALL S4R_CEcoSector_AddToBytes358(CEcoSector *self, uint32_t key, int32_t amount)
{
    self->AddToBytes358(key, amount);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoSector_AddAmountByKey398(CEcoSector *self, uint32_t key, int32_t amount)
{
    self->AddAmountByKey398(key, amount);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoSector_AddAmountByKey374(CEcoSector *self, uint32_t key, int32_t amount)
{
    self->AddAmountByKey374(key, amount);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoSector_SetByte384(CEcoSector *self, uint8_t flag)
{
    self->SetByte384(flag);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEcoSector_StoreDwordV3A8(CEcoSector *self, uint32_t value)
{
    self->StoreDwordV3A8(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x49DD60 (thiscall, ret 4): the hook of CEcoSector::ByteV3A8; the byte is returned zero-extended in eax */
uint32_t CC_THISCALL S4R_CEcoSector_ByteV3A8(CEcoSector *self, uint32_t index)
{
    const uint32_t r = self->ByteV3A8(index);
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace game::ecosector {

/*
 * Original code (0x49DB90, thiscall, no arguments; ret 0; eax = 0 at the ret):
 *   the claim counters are zeroed: byte +0x14, byte +0x15, byte +0x16, word +0x18, word +0x1A, byte +0x1C and byte +0x1D.
 *   The pad byte +0x17 and the rest of the object are not touched.
 */
void CEcoSector::ClearClaimCounters()
{
    byte14 = 0;
    byte15 = 0;
    byte16 = 0;
    word18 = 0;
    word1A = 0;
    byte1C = 0;
    byte1D = 0;
}

} /* namespace game::ecosector */

/* 0x49DB90 (thiscall, ret 0): the hook of CEcoSector::ClearClaimCounters; eax is 0 at the ret, as in the original */
uint32_t CC_THISCALL S4R_CEcoSector_ClearClaimCounters(CEcoSector *self)
{
    self->ClearClaimCounters();
    S4R_NO_TAIL_JUMP();
    return 0u;
}
