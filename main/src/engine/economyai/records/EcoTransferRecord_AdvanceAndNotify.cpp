/*
 * EcoTransferRecord_AdvanceAndNotify.cpp - EcoTransferRecord::AdvanceAndNotifyOwner (0x19808DE0, vtable slot 3 of 0x19816250).
 * The owner object's layout is not known: the listing reads its word at +0x20 (set to the identifier when 0, cleared again by
 * the tail when it still holds the identifier), and the pointer at +0x24, whose +0x18 is the interface object. The interface
 * is called through its vtable: slot 2 with (object, value, low word, high word) for each pending pair, slot 3 with
 * (object, value). Both are stdcall with the object as the first stack argument (the COM-style slots of the DLL).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoTransferRecord.hpp"

namespace engine::economyai {

namespace {

/* the phase that makes the slot notify the owner (the listing compares phase with 2) */
constexpr int32_t kPhaseNotifying = 2;
/* the value the slot returns in eax on every path (the listing's mov eax,1 / mov al,1) */
constexpr int32_t kSlotResult = 1;
/* the state the tail (phase not notifying, or phase 2 after the call is not 2) leaves */
constexpr int32_t kStateAfterTail = 1;

/* interface slot 2 (stdcall: object, value, low word, high word) and slot 3 (stdcall: object, value) */
using PairNotifyFn = void(CC_STDCALL *)(void *object, int32_t value, int32_t lowWord, int32_t highWord);
using ValueSlotFn = int32_t(CC_STDCALL *)(void *object, int32_t value);

/* the owner's word at +0x20, which receives the identifier while it is 0 */
int32_t &OwnerWordAt20(void *owner)
{
    return *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(owner) + 0x20);
}

/* the interface object of the owner: the pointer at +0x24 of the owner, then its +0x18 */
void *OwnerInterface(void *owner)
{
    void *innerObject = *reinterpret_cast<void **>(static_cast<uint8_t *>(owner) + 0x24);
    return *reinterpret_cast<void **>(static_cast<uint8_t *>(innerObject) + 0x18);
}

} /* namespace */

/* 0x19808DE0 (thiscall, no arguments; ret 0; returns 1 in eax):
 *   if owner.word20 == 0: owner.word20 = identifier
 *   if phase == 2:
 *     if unknown34 == 0 and completedByte == 0: for each pending pair (the count is (B - A) / 4, re-read at each step):
 *       interface.slot2(interface, value, low word, high word)
 *     phase = interface.slot3(interface, value); unknown34 += 1
 *     if phase == 2: return 1
 *   if owner.word20 == identifier: owner.word20 = 0
 *   state = 1; return 1 */
int32_t EcoTransferRecord::AdvanceAndNotifyOwner()
{
    if (OwnerWordAt20(ownerObject) == 0)
        OwnerWordAt20(ownerObject) = identifier;

    if (phase == kPhaseNotifying) {
        if (unknown34 == 0 && completedByte == 0) {
            for (int32_t pairIndex = 0; pendingBlockA != nullptr; ++pairIndex) {
                /* sar on the signed difference, then an unsigned compare (jae) with the index */
                const int32_t pendingDifference = static_cast<int32_t>(
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pendingBlockB)) -
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pendingBlockA)));
                const uint32_t pendingCount = static_cast<uint32_t>(pendingDifference >> 2);
                if (static_cast<uint32_t>(pairIndex) >= pendingCount)
                    break;
                const uint32_t pendingWord = static_cast<uint32_t>(static_cast<int32_t *>(pendingBlockA)[pairIndex]);
                void *interfaceObject = OwnerInterface(ownerObject);
                reinterpret_cast<PairNotifyFn>(VFUNC(interfaceObject, 2))(interfaceObject, value,
                                                                           static_cast<int32_t>(pendingWord & 0xFFFFu),
                                                                           static_cast<int32_t>(pendingWord) >> 16);
            }
        }
        void *interfaceObject = OwnerInterface(ownerObject);
        phase = reinterpret_cast<ValueSlotFn>(VFUNC(interfaceObject, 3))(interfaceObject, value);
        ++unknown34;
        if (phase == kPhaseNotifying)
            return kSlotResult;
    }

    if (OwnerWordAt20(ownerObject) == identifier)
        OwnerWordAt20(ownerObject) = 0;
    state = kStateAfterTail;
    return kSlotResult;
}

/* 0x19808DE0 thunk: thiscall, no arguments; ret 0 */
int32_t CC_THISCALL S4R_EcoTransferRecord_AdvanceAndNotifyOwner(EcoTransferRecord *self)
{
    const int32_t result = self->AdvanceAndNotifyOwner();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
