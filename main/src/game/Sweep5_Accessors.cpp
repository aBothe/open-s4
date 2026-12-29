/**
 * @file Sweep5_Accessors.cpp
 * @brief Small accessors of S4_Main.exe that no class owns in the listing (sweep K=5).
 * @details
 *   Free functions with neutral names: their owners are not known from the code. Each one reads or computes from fixed
 *   game tables or globals, has no callee, and keeps the original's return value in eax.
 */

#include "game/ai/taskforce/CAITaskForceGlobals.hpp"
#include "game/map/MapSector.hpp"
#include "resources/CTextManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/Sweep5_Accessors.hpp"
#include "CGuiEventHandler.hpp"

namespace {

/* the pointer table of the entries by index (0x738A4C, the object table) */
const uint8_t *const &ObjectTableEntryAt(uint32_t index) { return reinterpret_cast<const uint8_t *const *>(game::simulation::CObjectList::Instance().entries)[index]; }
/* the dword table (0x807080) indexed by player and kind: the caller computes b + 14 * a (names by use, not known) */
const uint32_t &PlayerKindDwordTableAt(uint32_t index) { return game::ai::taskforce::CAITaskForceGlobals::Instance().table[index]; }
/* the counter of S4R_CounterIncrementCapped_572BF0 (0xA31260; the name is not known) */
int32_t &CappedCounter() { static int32_t counter; return counter; } /* 0xA31260 */
/* the dword that gates the flag of S4R_SetFlagWhenA32A3CNonZero_56DA40 (0xA32A3C), and the flag it sets (0x66197C) */
const uint32_t &GateDword() { return reinterpret_cast<const uint32_t &>(::resources::CTextManager::Current()); }
int32_t &FlagDword() { return CGuiEventHandler::TooltipShakeCounter(); }
/* the 16-bit block table (0x7DB3A8) indexed by 21 * (c * 64 + b) + (a >> 4) (the caller's index) */
const uint16_t &BlockWordTableAt(int32_t index) { return reinterpret_cast<const uint16_t *>(::game::map::MapSector::Table())[index]; }

#include "game/GoodNames.inc"
#include "game/ObjectNames.inc"
#include "game/SettlerTypeNames.inc"

/* the address of the name at the index. An index from `count` on gives the address of the string "<INVALID>" (0x005F4350)
   instead. */
uint32_t NameOrInvalid(const char *const *table, uint32_t index, uint32_t count)
{
    if (index >= count)
        return reinterpret_cast<uintptr_t>("<INVALID>");
    return reinterpret_cast<uintptr_t>(table[index]);
}

} /* namespace */

/* 0x4F3140 (cdecl, one argument: the index; ret; returns eax): record table 0x005E9CEC, 0x2B records */
uint32_t CC_CDECL S4R_RecordTableFirstDword_4F3140(uint32_t index)
{
    return NameOrInvalid(kGoodNames, index, 0x2B);
}

/* 0x4F3160 (cdecl, one argument: the index; ret; returns eax): record table 0x005F28FC, 0x123 records */
uint32_t CC_CDECL S4R_RecordTableFirstDword_4F3160(uint32_t index)
{
    return NameOrInvalid(kObjectNames, index, 0x123);
}

/* 0x4F3180 (cdecl, one argument: the index; ret; returns eax): record table 0x005E9E44, 0x43 records */
uint32_t CC_CDECL S4R_RecordTableFirstDword_4F3180(uint32_t index)
{
    return NameOrInvalid(kSettlerTypeNames, index, 0x43);
}

/* 0x4F6770 (thiscall, no argument; ret; returns eax): the element count of a block whose pointer pair is at this + 4
   and this + 8: (end - begin) >> 2 (arithmetic shift), or 0 when begin is null. */
uint32_t CC_THISCALL S4R_ElementCountOfPointerRange_4F6770(uint32_t *self)
{
    uint32_t begin = self[1];
    if (begin == 0)
        return 0;
    return static_cast<uint32_t>(static_cast<int32_t>(self[2] - begin) >> 2);
}

/* 0x5082A0 (cdecl, one argument: the entry index; ret; returns eax): a pointer table at 0x00738A4C, the entry's byte
   at offset 0x0A, zero-extended. No null check, as in the original. */
uint32_t CC_CDECL S4R_EntryByteAtOffset0A_5082A0(uint32_t index)
{
    const uint8_t *entry = ObjectTableEntryAt(index);
    return entry[0x0A];
}

/* 0x5154C0 (cdecl, two arguments: a, b; ret; returns eax): dword table at 0x00807080 indexed by b + 14 * a
   (the original computes 7 * a, then doubles it through lea). */
uint32_t CC_CDECL S4R_DwordTableAtBPlus14A_5154C0(uint32_t a, uint32_t b)
{
    return PlayerKindDwordTableAt(b + a * 14);
}

/* 0x573470 (thiscall, one stack argument: the index; ret 4; returns eax): the dword at 0x10 of the record
   base + index * 32, where base is the dword at this + 8. */
uint32_t CC_THISCALL S4R_DwordAtRecordOffset10_573470(uint8_t *self, uint32_t index)
{
    uint32_t base = *reinterpret_cast<const uint32_t *>(self + 8);
    return *reinterpret_cast<const uint32_t *>(base + (index << 5) + 0x10);
}

/* 0x572BF0 (cdecl, no argument; ret; returns eax): a counter at 0x00A31260 incremented on each call. The stored value
   is the new count; it is returned while below 0xFF, and -1 from 0xFF on (the store happens in both cases). */
int32_t CC_CDECL S4R_CounterIncrementCapped_572BF0()
{
    int32_t &counter = CappedCounter();
    int32_t value = counter + 1;
    counter = value;
    return value < 0xFF ? value : -1;
}

/* 0x56DA40 (cdecl, no argument; ret): if the dword at 0x00A32A3C is non-zero, set the dword at 0x0066197C to 1. */
void CC_CDECL S4R_SetFlagWhenA32A3CNonZero_56DA40()
{
    if (GateDword() != 0)
        FlagDword() = 1;
}

/* 0x4FD3A0 (cdecl, two arguments: target, source; ret): when target is not null, copy the two dwords at source to
   target[0] and target[1]. */
void CC_CDECL S4R_CopyPairIfTargetNonNull_4FD3A0(uint32_t *target, const uint32_t *source)
{
    if (target == 0)
        return;
    target[0] = source[0];
    target[1] = source[1];
}

/* 0x4FBB20 (stdcall, three arguments: a (signed), b, c; ret 0xC; returns the word zero-extended in eax): the 16-bit table at
   0x007DB3A8 indexed by 21 * (c * 64 + b) + (a >> 4), with an arithmetic shift on a. */
uint32_t CC_STDCALL S4R_WordTableAt21Times_4FBB20(int32_t a, uint32_t b, uint32_t c)
{
    int32_t index = static_cast<int32_t>(21u * ((c << 6) + b)) + (a >> 4);
    return BlockWordTableAt(index);
}
