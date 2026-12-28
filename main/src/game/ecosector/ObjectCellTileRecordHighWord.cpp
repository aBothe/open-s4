/* game/ecosector/ObjectCellTileRecordHighWord.cpp - 0x49DE20 (cdecl, one stack argument: the object; ret; returns the high
 * word of the tile record of the object's cell, or 0). The name is a guess. The original, in order:
 *   1. object == 0, or the low nibble of its byte at +0x14 is set: return 0.
 *   2. cellIndex = the object's cell index (ObjectBase::CellIndex, 0x472930, thiscall, no arguments, ret 0).
 *   3. flags = the dword at +0x14; kind = vtable slot 0x48 (index 18) of the object at +0x64, called with that object.
 *   4. (flags & 0x2000080) != 0x2000000, or kind == 0x12, or flags & 0x8000: return 0.
 *   5. word = the word at (*0x9A4124)[cellIndex] (the owner table); the high word of the dword at 0x9040FC + 20 * word.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ecosector/ObjectCellTileRecordHighWord.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::ecosector {

namespace {

const uintptr_t kCellIndexFunction = EXE_ADDRESS(0x00472930u);
const uintptr_t kOwnerTableAddress = EXE_ADDRESS(0x009A4124u);
const uintptr_t kTileRecordBase = EXE_ADDRESS(0x009040FCu);
constexpr uint32_t kTileRecordBytes = 20u;

/* reads a dword at a byte offset of an object whose layout is not proven (the offsets are the original's) */
uint32_t DwordAt(const void *base, uintptr_t offset)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(base) + offset);
}

} // namespace

/* 0x49DE20 (cdecl, one stack argument: the object; ret; returns eax = the high word of the tile record of the cell, or 0) */
uint32_t CC_CDECL S4R_ObjectCellTileRecordHighWord_49DE20(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return 0;
    if ((static_cast<const uint8_t *>(static_cast<const void *>(object))[0x14] & 0x0F) != 0)
        return 0;

    using CellIndexFn = uint32_t(CC_THISCALL *)(void *);
    const uint32_t cellIndex = reinterpret_cast<CellIndexFn>(kCellIndexFunction)(static_cast<void *>(object));

    /* the object at +0x64 and the flags at +0x14, read after the cell index call as the original does */
    void *const subObject = *reinterpret_cast<void *const *>(static_cast<uint8_t *>(static_cast<void *>(object)) + 0x64);
    const uint32_t flags = DwordAt(object, 0x14);
    using KindFn = uint32_t(CC_THISCALL *)(void *);
    const uint32_t kind = reinterpret_cast<KindFn>(VFUNC(subObject, 0x48 / 4))(subObject);

    if ((flags & 0x2000080u) != 0x2000000u)
        return 0;
    if (kind == 0x12u)
        return 0;
    if ((flags & 0x8000u) != 0)
        return 0;

    /* the cell index is not checked against the table size, as in the original */
    const uint16_t *const ownerWords = *reinterpret_cast<const uint16_t *const *>(kOwnerTableAddress);
    const uint32_t tileWord = ownerWords[cellIndex];
    const uint32_t record = DwordAt(reinterpret_cast<const void *>(kTileRecordBase), tileWord * kTileRecordBytes);
    return record >> 16;
}

} // namespace game::ecosector
