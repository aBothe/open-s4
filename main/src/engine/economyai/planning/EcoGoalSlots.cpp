/*
 * EcoGoalSlots.cpp - the object with vtable 0x19816110 of EconomyAI.dll (see EcoGoalSlots.hpp). The thunks at the bottom keep
 * the calling convention and the ret N of each original entry. Step, Update and SelectRequest are in EcoGoalSlots_Step.cpp.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"

namespace engine::economyai {

namespace {

constexpr uintptr_t kGoalSlotsVtableAddress = 0x19816110u;
constexpr int32_t kGoalSlotsRecordKind = 3;

/* the keys of the eleven records, in order */
const int32_t kRecordKeys[11] = {7, 0x20, 0x0E, 4, 0x12, 0x19, 0x1F, 0x1C, 0x1D, 0x1B, 8};

} /* namespace */

/* 0x19802F30 (thiscall, no arguments; ret 0; returns this). The exception frame, the store of the intermediate base table
 * 0x19816128 and the array constructor iterator (its element constructor and destructor do nothing) are not reproduced. */
EcoGoalSlots *EcoGoalSlots::Construct()
{
    listNode.Construct();
    listNode.vtable = reinterpret_cast<void *>(kGoalSlotsVtableAddress);
    kind = kGoalSlotsRecordKind;
    gateValue = 0;
    subKind = 2;
    requestState = 2;
    requestBuildingId = 0;
    requestColumn = 0;
    acceptedBuildingCount = 0;
    for (uint32_t index = 0; index < 11; ++index)
        records[index].Initialize(kRecordKeys[index]);
    targetBuildingId = 0;
    for (int32_t &slot : fiveSlots)
        slot = 0;
    for (int32_t &slot : tenSlots)
        slot = 0;
    return this;
}

/* 0x19803220 (thiscall, one argument, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19803240; test byte [esp+8],1; je; push esi; call 0x19814822 (delete); mov eax,esi; ret 4 */
void *EcoGoalSlots::DeletingDestructor(uint32_t flags)
{
    DestructorBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19803240 (thiscall, ret 0): the array of records is destroyed by a loop that calls the element destructor 0x19804030
 * (a plain ret) eleven times. Those calls have no effect, so the body only stores the base vtable. */
void EcoGoalSlots::DestructorBody()
{
    listNode.vtable = reinterpret_cast<void *>(EcoListNode::kVtableAddress);
}

/* 0x19803530 (thiscall, ret 0): mov al,1; ret */
bool EcoGoalSlots::IsEnabled()
{
    return true;
}

/* 0x19803540 (thiscall, ret 0): push esi; mov esi,ecx; push 0; call 0x19803670; mov eax,[esi+0x58]; test; setne al; ret */
bool EcoGoalSlots::RefreshAndCheckGate()
{
    Update(0);
    return gateValue != 0;
}

/* 0x19803560 (thiscall, one argument, ret 4):
 *   xor eax,eax; lea edx,[ecx+0x110]; loop over five dwords: the first zero entry takes the argument and eax is its index;
 *   when none is zero, eax is 5 and nothing is stored. */
int32_t EcoGoalSlots::StoreInFirstFreeFiveSlot(int32_t value)
{
    int32_t index = 0;
    while (index < 5 && fiveSlots[index] != 0)
        ++index;
    if (index < 5)
        fiveSlots[index] = value;
    return index;
}

/* 0x19803590 (thiscall, two arguments, ret 8): a found entry is cleared when the second argument's low byte is not 0;
 * al is 1 when the value was found, else 0. */
bool EcoGoalSlots::RemoveFromFiveSlots(int32_t value, uint8_t clearSlot)
{
    for (int32_t index = 0; index < 5; ++index) {
        if (fiveSlots[index] == value) {
            if (clearSlot != 0)
                fiveSlots[index] = 0;
            return true;
        }
    }
    return false;
}

/* 0x198035D0 (thiscall, one argument, ret 4): first zero entry of tenSlots takes the value; false when all ten are set */
bool EcoGoalSlots::StoreInFirstFreeTenSlot(int32_t value)
{
    for (int32_t index = 0; index < 10; ++index) {
        if (tenSlots[index] == 0) {
            tenSlots[index] = value;
            return true;
        }
    }
    return false;
}

/* 0x19803600 (thiscall, one argument, ret 4): true when value equals an entry of tenSlots */
bool EcoGoalSlots::ContainsInTenSlots(int32_t value)
{
    for (int32_t index = 0; index < 10; ++index) {
        if (tenSlots[index] == value)
            return true;
    }
    return false;
}

/* 0x19803630 (thiscall, one argument, ret 4): the matching entry of tenSlots is set to 0; true when found */
bool EcoGoalSlots::RemoveFromTenSlots(int32_t value)
{
    for (int32_t index = 0; index < 10; ++index) {
        if (tenSlots[index] == value) {
            tenSlots[index] = 0;
            return true;
        }
    }
    return false;
}

/* 0x19803C80 (thiscall, ret 0): xor al,al; ret */
bool EcoGoalSlots::ReturnsFalse()
{
    return false;
}

/* 0x19803C90 (thiscall, one argument, ret 4): the record keys are at +0x60, sixteen bytes apart; eleven records */
int32_t EcoGoalSlots::FindRecordIndex(int32_t key)
{
    for (int32_t index = 0; index < 11; ++index) {
        if (records[index].key == key)
            return index;
    }
    return 11;
}

/* ---- thunks: original calling convention and ret N ---- */

EcoGoalSlots *CC_THISCALL S4R_EcoGoalSlots_Construct(EcoGoalSlots *self)
{
    EcoGoalSlots *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_EcoGoalSlots_DeletingDestructor(EcoGoalSlots *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoGoalSlots_DestructorBody(EcoGoalSlots *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_EcoGoalSlots_IsEnabled(EcoGoalSlots *self)
{
    bool result = self->IsEnabled();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_RefreshAndCheckGate(EcoGoalSlots *self)
{
    bool result = self->RefreshAndCheckGate();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoGoalSlots_StoreInFirstFreeFiveSlot(EcoGoalSlots *self, int32_t value)
{
    int32_t result = self->StoreInFirstFreeFiveSlot(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_RemoveFromFiveSlots(EcoGoalSlots *self, int32_t value, uint8_t clearSlot)
{
    bool result = self->RemoveFromFiveSlots(value, clearSlot);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_StoreInFirstFreeTenSlot(EcoGoalSlots *self, int32_t value)
{
    bool result = self->StoreInFirstFreeTenSlot(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_ContainsInTenSlots(EcoGoalSlots *self, int32_t value)
{
    bool result = self->ContainsInTenSlots(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_RemoveFromTenSlots(EcoGoalSlots *self, int32_t value)
{
    bool result = self->RemoveFromTenSlots(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_ReturnsFalse(EcoGoalSlots *self)
{
    bool result = self->ReturnsFalse();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoGoalSlots_FindRecordIndex(EcoGoalSlots *self, int32_t key)
{
    int32_t result = self->FindRecordIndex(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
