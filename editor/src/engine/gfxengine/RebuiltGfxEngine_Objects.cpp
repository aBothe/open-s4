/*
 * RebuiltGfxEngine_Objects.cpp - the landscape object list of GfxEngine.dll: PutLandscapeObject, rebuilt from the
 * listing of 0x18C070A0 (docs\InitEngine-chain.asm.txt has the same functions' neighbours; this file was checked
 * against tools\disasm.py output of GfxEngine.dll).
 *
 *   PutLandscapeObject  0x18C070A0  stdcall, ret 0x10 (this, id, b, c), returns bool (always true)
 *
 * Fields used (RebuiltGfxEngine.hpp): unk0C (+0x0C, the kind: -1 idle, 0..0x11 a wave slot, 0x3E8 the borderstone)
 * and objectCount (+0x10, the number of entries still to put for the current kind). The header declares +0x10 as
 * unk10[4]; the DECL of this file renames it to objectCount (int32_t).
 *
 * Globals:
 *   slot k (k = 0..0x11): index dword 0x18C66558 + 4k, value byte 0x18C66544 + k; the slots are matched in order
 *   borderstone (0x3E8):  index dword 0x18C665A4, value byte 0x18C665A0
 *   kind table 0x18C664F8 + 4k (the c argument of the last put of each slot)
 *   entry table 0x18C65ECC + 4*(value_k + 20k - count) (the b argument of each put of a slot)
 *   borderstone table 0x18C66470 + 4*(value - count) (the b argument), last c 0x18C66540, last b 0x18C6646C
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/EngineSettings.hpp"

namespace engine::gfxengine {

namespace {

/* the kinds: the slots 0..0x11 are the wave slots, 0x3E8 is the borderstone */
constexpr int32_t kSlotCount = 0x12;
constexpr int32_t kBorderstoneKind = 0x3E8;
constexpr int32_t kIdleKind = -1;
/* the entries of one slot are 20 apart in the entry table (5 dwords x 4 bytes per slot step) */
constexpr int32_t kEntriesPerKind = 20;

/* the index that selects slot k (dword at 0x18C66558 + 4k) */
inline uint32_t SlotIndex(int32_t k) { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectRecords) + 0x68C) + 4 * k); }
/* the value of slot k (byte at 0x18C66544 + k) */
inline uint8_t SlotValue(int32_t k) { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_objectRecords) + 0x678) + k); }
/* the last c argument of the borderstone list (0x18C66540) and the last b argument (0x18C6646C) */
inline uint32_t &BorderstoneLastC() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectRecords) + 0x674)); }
inline uint32_t &BorderstoneLastB() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectRecords) + 0x5A0)); }
/* the borderstone entry table: the b argument of each put (0x18C66470 + 4 * i) */
inline uint32_t &BorderstoneEntry(int32_t i) { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectRecords) + 0x5A4) + 4 * i); }
/* the kind table: the c argument of the last put of each slot (0x18C664F8 + 4 * kind) */
inline uint32_t &KindC(int32_t kind) { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectRecords) + 0x62C) + 4 * kind); }
/* the entry table of the wave slots: the b argument of each put (0x18C65ECC + 4 * entry) */
inline uint32_t &EntryB(int32_t entry) { return GAME_VAR(uint32_t, GFX_ADDR(S4R_objectRecords) + 4 * entry); }

} /* namespace */

/* 0x18C070A0: PutLandscapeObject (stdcall, ret 0x10). The object is idle (kind -1) until its id matches one of the
 * slot indices (the wave slots in order, then the borderstone); the match takes the kind and the count (the slot's
 * value). The put then stores the c argument of the kind and the b argument at the entry of the count, decrements the
 * count and goes idle when it reaches zero. A kind other than idle always ends in a put. Every path returns true.
 * bug of the original kept: a slot value of 0 makes the count run below zero, so the kind stays set. */
bool RebuiltGfxEngine::PutLandscapeObject(uint32_t id, uint32_t b, uint32_t c)
{
    if (unk0C == kIdleKind) {
        /* match the id: the wave slots first (0x18C070C0..0x18C07203 in the listing), then the borderstone */
        int32_t matched = kIdleKind;
        for (int32_t k = 0; k < kSlotCount; ++k) {
            if (id == SlotIndex(k)) {
                matched = k;
                break;
            }
        }
        if (matched == kIdleKind && id == EngineSettings::BorderstoneIndex())
            matched = kBorderstoneKind;

        if (matched != kIdleKind) {
            unk0C = matched;
            objectCount = (matched == kBorderstoneKind) ? EngineSettings::BorderstoneValue() : SlotValue(matched);
        }
    }

    if (unk0C == kBorderstoneKind) {
        /* the borderstone list (0x18C072E8 in the listing) */
        int32_t value = EngineSettings::BorderstoneValue();
        BorderstoneLastC() = c;
        BorderstoneEntry(value - objectCount) = b;
        --objectCount;
        BorderstoneLastB() = b;
        if (objectCount == 0)
            unk0C = kIdleKind;
        return true;
    }

    if (unk0C < 0) /* idle: nothing matched, nothing to put (jl at 0x18C07336) */
        return true;

    /* a wave slot (0x18C07338 in the listing): the c argument is kept per kind, the b argument per entry */
    int32_t kind = unk0C;
    KindC(kind) = c;
    int32_t entry = SlotValue(kind) + kEntriesPerKind * kind - objectCount;
    EntryB(entry) = b;
    --objectCount;
    if (objectCount == 0)
        unk0C = kIdleKind;
    return true;
}

} /* namespace engine::gfxengine */
