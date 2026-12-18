/**
 * @file KeyPairList.cpp
 * @brief A table of 12-byte key-pair records (key, value, extra) at the owner's +0x2A0 and +0x2A4
 * @details
 *   The owner class is not named yet. The original's element count is (end - begin) / 12, and it is 0 when begin is null;
 *   the loops of the original stop at that count, so they read only the records that exist.
 *   KeyPairContains (0x43CF50, thiscall, key and value; ret 8; bool).
 *   KeyPairRemove (0x43D230, thiscall, key and value; ret 8; bool): removes the first record with the key by copying the
 *   last record over it and shrinking the table. The shift loop of the original after the copy never runs.
 *   KeyPairAdd (0x43CFC0, thiscall, key, value and flag; ret 0xC; bool): false when the pair is already there; otherwise
 *   it appends {key, value, flag} with msvc6::Vector<KeyPair> at +0x29C (grow: size + max(size, 1), as VC6 _Insert_n).
 *   Deviation: the original stores the flag's low byte only and leaves the upper three bytes of the third word as stack
 *   residue; this rebuild stores the flag zero-extended.
 *   game::simulation::RemoveKindPair (0x43C6B0, thiscall, id and kind; ret 8): kinds 1, 2 and 3 call KeyPairRemove
 *   (0x43D230) with (id, kind) and the owner as this; kind 2 also zeroes the dword at +0x284, the byte at +0x288 and the
 *   dword at +0x28C. The original 0x43FF80, 0x4408F0 and 0x441140 are inlined here (they only pass the kind). The owner is
 *   the building's +0x58 object, passed as this by CCart::ReleaseAndNotifyBuilding.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, KeyPairAdd skipped vs on; RemoveKindPair hook on vs
 *   off); random-map runs through. The grow path runs only on the first insert and on doublings, so the gates may not
 *   reach it; verified by reading the disassembly. The kind path may not run in romans1.
 */
#include "s4.h"
#include "msvc6_vector.h"
#include "game/KeyPairList.hpp"

namespace {

struct KeyPair
{
    uint32_t key;
    uint32_t value;
    uint32_t extra;
};

KeyPair *Begin(void *self)
{
    return *reinterpret_cast<KeyPair **>(static_cast<uint8_t *>(self) + 0x2A0);
}

KeyPair *End(void *self)
{
    return *reinterpret_cast<KeyPair **>(static_cast<uint8_t *>(self) + 0x2A4);
}

}

namespace game::simulation {

/* 0x43CF50 (thiscall, the key and the value; ret 8; bool) */
bool KeyPairContains(void *self, unsigned key, unsigned value)
{
    KeyPair *begin = Begin(self);
    if (begin == nullptr)
        return false;
    KeyPair *end = End(self);
    for (KeyPair *p = begin; p != end; ++p)
    {
        if (p->key == key && p->value == value)
            return true;
    }
    return false;
}

/* 0x43D230 (thiscall, the key and the value; ret 8; bool). The original's shift loop after the copy never runs (its end
   test compares the same pointer with itself), so only the last-record copy and the shrink are reproduced. */
bool KeyPairRemove(void *self, unsigned key, unsigned value)
{
    if (!KeyPairContains(self, key, value))
        return false;

    KeyPair *begin = Begin(self);
    KeyPair *end = End(self);
    KeyPair *target = begin;
    for (KeyPair *p = begin; p != end; ++p)
    {
        if (p->key == key)
        {
            target = p;
            break;
        }
    }
    KeyPair *last = end - 1;
    *target = *last;
    *reinterpret_cast<KeyPair **>(static_cast<uint8_t *>(self) + 0x2A4) = last;
    return true;
}

/* 0x43CFC0 (thiscall, the key, the value and the flag; ret 0xC; bool). When the pair is not in the table yet, a record
   {key, value, flag} is appended to the vector at +0x29C (the VC6 push_back, msvc6::Vector<KeyPair>: first +0x2A0, last +0x2A4,
   end +0x2A8). The original stores the flag's low byte only and leaves the upper bytes of the third word as stack residue; this
   rebuild stores the flag zero-extended (the readers of that word read a byte). */
bool KeyPairAdd(void *self, unsigned key, unsigned value, unsigned flag)
{
    if (KeyPairContains(self, key, value))
        return false;

    auto *vec = reinterpret_cast<msvc6::Vector<KeyPair> *>(static_cast<uint8_t *>(self) + 0x29C);
    KeyPair rec{key, value, flag & 0xFF};
    vec->PushBack(rec);
    return true;
}

/* 0x43C6B0 (thiscall, the id and the kind; ret 8). The original's 0x43FF80, 0x4408F0 and 0x441140 are inlined: each calls
   0x43D230 (KeyPairRemove) with ecx = this. Kind 2 also zeroes the three words after the table (+0x284, +0x288 byte, +0x28C). */
void RemoveKindPair(void *self, uint32_t id, uint32_t kind)
{
    if (kind < 1 || kind > 3)
        return;
    KeyPairRemove(self, id, kind);
    if (kind == 2) {
        uint8_t *o = static_cast<uint8_t *>(self);
        *reinterpret_cast<uint32_t *>(o + 0x284) = 0;
        *(o + 0x288) = 0;
        *reinterpret_cast<uint32_t *>(o + 0x28C) = 0;
    }
}

}

CC_THISCALL bool S4R_KeyPairList_Contains(void *self, unsigned key, unsigned value)
{
    return game::simulation::KeyPairContains(self, key, value);
}

CC_THISCALL bool S4R_KeyPairList_Add(void *self, unsigned key, unsigned value, unsigned flag)
{
    return game::simulation::KeyPairAdd(self, key, value, flag);
}

CC_THISCALL void S4R_KeyPairList_RemoveKind(void *self, uint32_t id, uint32_t kind)
{
    game::simulation::RemoveKindPair(self, id, kind);
}

CC_THISCALL bool S4R_KeyPairList_Remove(void *self, unsigned key, unsigned value)
{
    return game::simulation::KeyPairRemove(self, key, value);
}
