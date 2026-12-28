/*
 * EcoPackedKeyList.cpp - the object with vtable 0x19816158 of EconomyAI.dll (see EcoPackedKeyList.hpp). The thunks at the bottom
 * keep the calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"

namespace engine::economyai {

namespace {

/* the base table of the object, stored at the end of the destructor body */
constexpr uintptr_t kBaseVtableAddress = 0x198160D0u;

} /* namespace */

/* 0x198044C0 (thiscall, one argument, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x198044E0; test byte [esp+8],1; je; push esi; call 0x19814822 (delete); mov eax,esi; ret 4 */
void *EcoPackedKeyList::DeletingDestructor(uint32_t flags)
{
    DestructorBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198044E0 (thiscall, ret 0):
 *   mov [esi],0x19816158; edx = end; ecx = begin; the copy loop from end to begin is entered only when end != begin, and
 *   edx == end here, so it never runs; end = begin; call 0x19814822 (delete) with begin; begin, end, capacity end = 0;
 *   mov [esi],0x198160D0; ret */
void EcoPackedKeyList::DestructorBody()
{
    end = begin;
    EconomyDelete(begin);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    vtable = reinterpret_cast<void *>(kBaseVtableAddress);
}

/* 0x198046A0 (thiscall, two arguments, ret 8):
 *   key = (second argument << 16) + first argument (32-bit); when begin is null: false. Otherwise the count is (end - begin) / 4;
 *   the loop index is compared unsigned with the count (jae), and the first entry equal to the key gives true. */
bool EcoPackedKeyList::ContainsPackedKey(int32_t lowPart, int32_t highPart)
{
    const uint32_t key = (static_cast<uint32_t>(highPart) << 16) + static_cast<uint32_t>(lowPart);
    if (begin == nullptr)
        return false;
    const uint32_t count = static_cast<uint32_t>(end - begin);
    for (uint32_t index = 0; index < count; ++index) {
        if (static_cast<uint32_t>(begin[index]) == key)
            return true;
    }
    return false;
}

/* 0x19804670 (thiscall, ret 0): xor al,al; ret */
bool EcoPackedKeyList::ReturnsFalseSlotThree()
{
    return false;
}

/* 0x19804680 (thiscall, ret 0): mov al,1; ret */
bool EcoPackedKeyList::ReturnsTrueSlotFour()
{
    return true;
}

/* 0x19804690 (thiscall, ret 0): mov al,1; ret */
bool EcoPackedKeyList::ReturnsTrueSlotFive()
{
    return true;
}

/* ---- thunks: original calling convention and ret N ---- */

void *CC_THISCALL S4R_EcoPackedKeyList_DeletingDestructor(EcoPackedKeyList *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoPackedKeyList_DestructorBody(EcoPackedKeyList *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_EcoPackedKeyList_ContainsPackedKey(EcoPackedKeyList *self, int32_t lowPart, int32_t highPart)
{
    bool result = self->ContainsPackedKey(lowPart, highPart);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsFalseSlotThree(EcoPackedKeyList *self)
{
    bool result = self->ReturnsFalseSlotThree();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsTrueSlotFour(EcoPackedKeyList *self)
{
    bool result = self->ReturnsTrueSlotFour();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsTrueSlotFive(EcoPackedKeyList *self)
{
    bool result = self->ReturnsTrueSlotFive();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
