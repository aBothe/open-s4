/**
 * @file Sweep9_Helpers.cpp
 * @brief The helpers and hook thunks of the sweep K=9 that no class owns (see Sweep9_Helpers.hpp).
 */
#include "s4.h"
#include "game/unnamed/Sweep9_Helpers.hpp"
#include "util/FillDwords.hpp"
#include "game/ai/AIObjectTable.hpp"

namespace game::unnamed {

/* 0x4F7680 / 0x4F76A0 (thiscall; plain ret). The original is
 *     push ecx ; mov al, [esp+3] ; mov [ecx], al ; xor eax, eax ; mov [ecx+4], eax ; mov [ecx+8], eax ; mov [ecx+0xC], eax ; pop ecx ; ret
 * [esp+3] after the push is the top byte of the pushed ecx, which is the record's own address. No argument is read: the byte is an
 * uninitialised local in the source, and the original's value is kept here. eax is left at 0 (a caller does not read it). */
void ResetSixteenByteRecord(void *record)
{
    uint8_t *const bytes = static_cast<uint8_t *>(record);
    bytes[0] = static_cast<uint8_t>(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record)) >> 24);
    *reinterpret_cast<uint32_t *>(bytes + 0x4) = 0;
    *reinterpret_cast<uint32_t *>(bytes + 0x8) = 0;
    *reinterpret_cast<uint32_t *>(bytes + 0xC) = 0;
}

/* 0x4FE1A0, 0x501610 (offset 4) and 0x507B70 (offset 0xC) (thiscall; plain ret): push [ecx+offset]; call 0x5AFEF6 (cdecl delete);
 * add esp, 4; then the dword at offset and the two after it are set to 0. */
void ReleaseDwordBlock(void *record, uint32_t offset)
{
    uint8_t *const bytes = static_cast<uint8_t *>(record);
    void *const block = *reinterpret_cast<void **>(bytes + offset);
    msvc6::OperatorDelete(block);
    *reinterpret_cast<uint32_t *>(bytes + offset) = 0;
    *reinterpret_cast<uint32_t *>(bytes + offset + 0x4) = 0;
    *reinterpret_cast<uint32_t *>(bytes + offset + 0x8) = 0;
}

/* 0x503E20 (stdcall; ret 4): the flags dword at +0x38 is tested for 0x1000; the pair (+0x3C, +0x40) is passed to 0x508330 when set,
 * the pair (0, 0) otherwise. The first argument of 0x508330 is the one pushed last. */
uint32_t ObjectFlagPairCall(const void *object)
{
    const uint8_t *const bytes = static_cast<const uint8_t *>(object);
    const uint32_t flags = *reinterpret_cast<const uint32_t *>(bytes + 0x38);
    uint32_t first = 0;
    uint32_t second = 0;
    if ((flags & 0x1000u) != 0) {
        first = *reinterpret_cast<const uint32_t *>(bytes + 0x3C);
        second = *reinterpret_cast<const uint32_t *>(bytes + 0x40);
    }
    return reinterpret_cast<uint32_t(CC_CDECL *)(uint32_t, uint32_t)>(reinterpret_cast<void *>(&S4R_AIObjectTable_Flag24Or25AndSerial))(first, second) /* 0x508330 */;
}

/* 0x5057E0 (thiscall, two stack arguments; ret 8): the original is
 *     mov eax, ecx ; mov ecx, [esp+8] (b) ; mov edx, [eax+0x24] ; push ecx ; mov ecx, [esp+8] (a) ; push ecx ;
 *     mov ecx, [eax+0x34] ; add ecx, edx ; call [eax+0x30] ; ret 8
 * The callee gets ecx = the sub-object and the arguments a and b on the stack, and pops them itself (stdcall or thiscall), so the
 * ret 8 here removes this function's own two arguments. The callee's eax is returned as it is. */
uint32_t ForwardThroughStoredPointer(void *self, uint32_t a, uint32_t b)
{
    uint8_t *const bytes = static_cast<uint8_t *>(self);
    const uint32_t offset24 = *reinterpret_cast<const uint32_t *>(bytes + 0x24);
    const uint32_t subObject = *reinterpret_cast<const uint32_t *>(bytes + 0x34) + offset24;
    void *const handler = *reinterpret_cast<void *const *>(bytes + 0x30);
    return ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t))handler)(reinterpret_cast<void *>(subObject), a, b);
}

} /* namespace game::unnamed */

/* 0x4F67D0: thunk to util::FillDwordsFromPointer (the same loop as 0x496EE0; stdcall, three stack arguments; ret 0xC) */
void CC_STDCALL S4R_FillDwords_4F67D0(uint32_t destination, uint32_t count, const uint32_t *valuePointer)
{
    util::FillDwordsFromPointer(destination, count, valuePointer);
    S4R_NO_TAIL_JUMP();
}

/* 0x4F7680: thunk to game::unnamed::ResetSixteenByteRecord (thiscall; ret 0) */
uint32_t CC_THISCALL S4R_ResetSixteenByteRecord_4F7680(void *record)
{
    game::unnamed::ResetSixteenByteRecord(record);
    S4R_NO_TAIL_JUMP();
    return 0; /* the original leaves 0 in eax */
}

/* 0x4F76A0: thunk to game::unnamed::ResetSixteenByteRecord (thiscall; ret 0), the identical copy of 0x4F7680 */
uint32_t CC_THISCALL S4R_ResetSixteenByteRecord_4F76A0(void *record)
{
    game::unnamed::ResetSixteenByteRecord(record);
    S4R_NO_TAIL_JUMP();
    return 0; /* the original leaves 0 in eax */
}

/* 0x4FE1A0: thunk to game::unnamed::ReleaseDwordBlock at offset 4 (thiscall; ret 0) */
uint32_t CC_THISCALL S4R_ReleaseDwordBlockAt4_4FE1A0(void *record)
{
    game::unnamed::ReleaseDwordBlock(record, 0x4u);
    S4R_NO_TAIL_JUMP();
    return 0; /* the original leaves 0 in eax */
}

/* 0x501610: thunk to game::unnamed::ReleaseDwordBlock at offset 4 (thiscall; ret 0) */
uint32_t CC_THISCALL S4R_ReleaseDwordBlockAt4_501610(void *record)
{
    game::unnamed::ReleaseDwordBlock(record, 0x4u);
    S4R_NO_TAIL_JUMP();
    return 0; /* the original leaves 0 in eax */
}

/* 0x507B70: thunk to game::unnamed::ReleaseDwordBlock at offset 0xC (thiscall; ret 0) */
uint32_t CC_THISCALL S4R_ReleaseDwordBlockAtC_507B70(void *record)
{
    game::unnamed::ReleaseDwordBlock(record, 0xCu);
    S4R_NO_TAIL_JUMP();
    return 0; /* the original leaves 0 in eax */
}

/* 0x5057E0: thunk to game::unnamed::ForwardThroughStoredPointer (thiscall, two stack arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_ForwardThroughStoredPointer_5057E0(void *self, uint32_t a, uint32_t b)
{
    const uint32_t result = game::unnamed::ForwardThroughStoredPointer(self, a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x503E20: thunk to game::unnamed::ObjectFlagPairCall (stdcall, one stack argument; ret 4; returns eax) */
uint32_t CC_STDCALL S4R_ObjectFlagPairCall_503E20(const void *object)
{
    const uint32_t result = game::unnamed::ObjectFlagPairCall(object);
    S4R_NO_TAIL_JUMP();
    return result;
}
