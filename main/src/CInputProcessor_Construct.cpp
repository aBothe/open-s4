/*
 * CInputProcessor_Construct.cpp - CInputProcessor::Construct (0x4A97E0; thiscall, no stack argument, ret 0, returns this).
 *
 * The original, in order:
 *   1. vtable 0x5D7608 (the final vtable: the block's own destructor reads it), then the handler block of 0x5DC bytes at +4.
 *   2. the byte at +0x54 (the allocator byte of boxIds) is written from a stack slot that the function never sets; the port
 *      writes 0 (the same policy as the other constructors that read an uninitialised stack byte).
 *   3. +0x34 (boxFinishPending) = 0; boxIds (+0x58, +0x5C, +0x60) = 0; the cursor marker block at 0x794C20 is zeroed (0xB8
 *      dwords, rep stosd).
 *   4. vtable 0x5D75FC; SetBlockVtables (0x4AA680) on this.
 *   5. selectedIds (0x794C08 is this + 0x70 for the global object at 0x794B98) is reserved for 0x80 words, boxIds for 0x100.
 *      A reserve reallocates when the capacity is below the request (or the vector is null): the elements are copied, the
 *      old block is freed, the end is the new block + the request.
 *   6. +8 (stateMachine) = 0, then ResetEventTables (0x4AA550) on this.
 * EH frame (0x5B6343): an unwind frees boxIds (0x41E3C0 on +0x54) and, once the handler block is made, frees the block and
 * sets the vtable 0x5D7608 (0x4A9980). Both guards are dismissed at the end.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_heap.h"
#include "UnwindGuard.hpp"
#include "CInputProcessor.hpp"

namespace game {

namespace {

const uintptr_t kFinalVtableAddress = EXE_ADDRESS(0x005D7608u);
const uintptr_t kInitialVtableAddress = EXE_ADDRESS(0x005D75FCu);
constexpr uint32_t kHandlerBlockBytes = 0x5DCu;
constexpr uint32_t kSelectedIdsCapacityWords = 0x80u;
constexpr uint32_t kBoxIdsCapacityWords = 0x100u;
constexpr uint32_t kCursorMarkerDwords = 0xB8u;

/* the reserve of a vector of uint16 (the msvc6 vector code of 0x4A97E0): when the vector is null or its capacity is below
 * the request, a block of the request is made, the elements are copied, the old block is freed, and the end is the new block
 * plus the request. */
void ReserveWords(msvc6::Vector<uint16_t> &vector, uint32_t capacityWords)
{
    if (vector.first != nullptr && static_cast<uint32_t>(vector.end - vector.first) >= capacityWords)
        return;
    uint16_t *const oldFirst = vector.first;
    uint16_t *const oldLast = vector.last;
    const uint32_t oldCount = oldFirst != nullptr ? static_cast<uint32_t>(oldLast - oldFirst) : 0u;
    uint16_t *const block = static_cast<uint16_t *>(game_new(capacityWords * 2u));
    if (block != nullptr) {
        for (uint32_t index = 0; index < oldCount; ++index)
            block[index] = oldFirst[index];
    }
    if (oldFirst != nullptr)
        game_delete(oldFirst);
    /* the original adds the byte offsets to the block even when it is null (after a failed allocation the end is 0x100
     * and the last is the old count in bytes); integer arithmetic keeps that without a null-pointer add */
    const uintptr_t blockAddress = reinterpret_cast<uintptr_t>(block);
    vector.first = block;
    vector.last = reinterpret_cast<uint16_t *>(blockAddress + oldCount * 2u);
    vector.end = reinterpret_cast<uint16_t *>(blockAddress + capacityWords * 2u);
}

} /* namespace */

/* 0x4A97E0 */
CInputProcessor *CInputProcessor::Construct()
{
    vtable = reinterpret_cast<const void *>(kFinalVtableAddress);
    handlers = static_cast<uint8_t *>(game_new(kHandlerBlockBytes));
    msvc6::UnwindGuard freeHandlers([this] {
        vtable = reinterpret_cast<const void *>(kFinalVtableAddress);
        game_delete(handlers);
    });

    boxFinishPending = 0;
    boxIds.alloc = 0;
    boxIds.first = nullptr;
    boxIds.last = nullptr;
    boxIds.end = nullptr;
    __builtin_memset(CursorMarker(), 0, kCursorMarkerDwords * sizeof(int32_t));

    vtable = reinterpret_cast<const void *>(kInitialVtableAddress);
    msvc6::UnwindGuard freeBoxIds([this] {
        if (boxIds.first != nullptr)
            game_delete(boxIds.first);
        boxIds.first = nullptr;
        boxIds.last = nullptr;
        boxIds.end = nullptr;
    });
    SetBlockVtables();

    ReserveWords(selectedIds, kSelectedIdsCapacityWords);
    ReserveWords(boxIds, kBoxIdsCapacityWords);

    stateMachine = nullptr;
    S4R_ResetEventTables4AA550(reinterpret_cast<uint8_t *>(this));
    freeBoxIds.Dismiss();
    freeHandlers.Dismiss();
    return this;
}

} /* namespace game */

/* 0x4A97E0 (thiscall, no stack argument; ret 0; returns self) */
game::CInputProcessor *CC_THISCALL S4R_CInputProcessor_Construct(game::CInputProcessor *self)
{
    return self->Construct();
}
