/**
 * @file CRandomMaps.cpp
 * @brief CRandomMaps: vtable slots 1, 2, 3, 4, 8, 14, 15 and 16 (0x4F1DC0, 0x4F1EE0, 0x4F1DA0, 0x4F2220, 0x4F26B0,
 *        0x4F2F30, 0x4F2F40, 0x4F1D80).
 */

/*
 * CRandomMaps.cpp - the vtable slots of CRandomMaps (vtable 0x5E8EF8). The field names are guesses. Slot 6 (0x4F2370) and
 * slot 7 (0x4F2240) are not rebuilt.
 */
#include "s4.h"
#include "CRandomMaps.hpp"

#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

namespace {

/* The vtable slot `slot` of the object at `obj`, as a code address (the object's first dword is its vtable). */
void *VirtualSlot(const void *obj, uint32_t slot)
{
    const uintptr_t vtableAddress = *reinterpret_cast<const uintptr_t *>(obj);
    return reinterpret_cast<void *const *>(vtableAddress)[slot];
}

/* The char pointer at +4 of a string-like object (its +8 dword is the length). */
const char *StringPointerAt4(const void *s)
{
    return *reinterpret_cast<const char *const *>(reinterpret_cast<const uint8_t *>(s) + 4);
}

} // namespace

/* 0x4F1D80 (thiscall, one argument: the flags; ret 4; vtable slot 16): the 0x4F1DB0 stub sets the vtable and jumps to the
 * cleanup at 0x4F1DC0 (slot 1); then the object is deleted when bit 0 of the flags is set. Returns this. */
CRandomMaps *CRandomMaps::ScalarDeletingDtor(uint32_t flags)
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005E8EF8u));
    ReleaseOwned();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

/* 0x4F1DC0 (thiscall, no arguments; ret 0; vtable slot 1) */
void CRandomMaps::ReleaseOwned()
{
    flag04 = 0;
    if (dword08 != 0) {
        void *const host = reinterpret_cast<void *>(static_cast<uintptr_t>(dword08));
        /* the host's vtable slot 9 (0x24) with flag 1: the host's scalar deleting destructor (0x4F1730) */
        ((void (CC_THISCALL *)(void *, uint32_t))VirtualSlot(host, 9))(host, 1);
        dword08 = 0;
    }
    if (dword0C != 0) {
        OPERATOR_DELETE(reinterpret_cast<void *>(static_cast<uintptr_t>(dword0C)));
        dword0C = 0;
    }
    if (dword10 != 0) {
        void *const obj = reinterpret_cast<void *>(static_cast<uintptr_t>(dword10));
        /* the object's vtable slot 0 with flag 1: its destructor */
        ((void (CC_THISCALL *)(void *, uint32_t))VirtualSlot(obj, 0))(obj, 1);
        dword10 = 0;
    }
}

/* 0x4F1EE0 (thiscall, no arguments; ret 0; vtable slot 2): the host at +0x08 is passed to MapGenerator.dll (stdcall, the
 * import slot 0x5C17D8); then the host's method 0x4F1C60 runs with the dword at +0x10 (its result is not read). */
bool CRandomMaps::RunGenerator()
{
    if (flag04 == 0)
        return false;
    void *const host = reinterpret_cast<void *>(static_cast<uintptr_t>(dword08));
    ((void (CC_STDCALL *)(void *))IAT_PTR(0x005C17D8))(host);
    ((void (CC_THISCALL *)(void *, uint32_t))0x004F1C60u)(host, dword10);
    return true;
}

/* 0x4F2220 (thiscall, two arguments: a, s; ret 8; vtable slot 4): the char pointer at s+4 (the empty string when it is 0)
 * is passed to vtable slot 5 (0x14) of this, together with a. Returns the result of that call. */
uint32_t CRandomMaps::ForwardToSlot5(void *a, const void *s)
{
    const char *p = StringPointerAt4(s);
    if (p == nullptr)
        p = GAME_VAR(const char *, 0x005C1478);
    return ((uint32_t (CC_THISCALL *)(void *, void *, const char *))VirtualSlot(this, 5))(this, a, p);
}

/* 0x4F26B0 (thiscall, two arguments: s, b; ret 8; vtable slot 8): the length at s+8 decides the pointer. 0 gives a null
 * pointer; otherwise the char pointer at s+4, or the empty string when that pointer is 0. Vtable slot 9 (0x24) of this is
 * called with (pointer, b) and its result is returned. */
uint32_t CRandomMaps::Slot8(const void *s, uint32_t b)
{
    const uint32_t length = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(s) + 8);
    const char *p = nullptr;
    if (length != 0) {
        p = StringPointerAt4(s);
        if (p == nullptr)
            p = GAME_VAR(const char *, 0x005C1478);
    }
    return ((uint32_t (CC_THISCALL *)(void *, const char *, uint32_t))VirtualSlot(this, 9))(this, p, b);
}

/* 0x4F2F30 (thiscall, no arguments; ret 0; vtable slot 14) */
uint32_t CRandomMaps::ReturnDword0CIfFlag04()
{
    if (flag04 == 0)
        return 0;
    return dword0C;
}

/* 0x4F2F40 (thiscall, no arguments; ret 0; vtable slot 15). The +0xC4 is a plain offset added to the value of +0x08. */
uint32_t CRandomMaps::ReturnDword08Plus0xC4IfFlag04()
{
    if (flag04 == 0 || dword08 == 0)
        return 0;
    return dword08 + 0xC4;
}

/* 0x4F1DA0 (thiscall, no stack argument; vtable slot 3) */
uint32_t CRandomMaps::ReturnDword10()
{
    return dword10;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword0CIfFlag04(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword0CIfFlag04();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword08Plus0xC4IfFlag04();
    S4R_NO_TAIL_JUMP();
    return result;
}

CRandomMaps *CC_THISCALL S4R_CRandomMaps_ScalarDeletingDtor(CRandomMaps *self, uint32_t flags)
{
    CRandomMaps *const result = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CRandomMaps_ReleaseOwned(CRandomMaps *self)
{
    self->ReleaseOwned();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CRandomMaps_RunGenerator(CRandomMaps *self)
{
    const bool result = self->RunGenerator();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ForwardToSlot5(CRandomMaps *self, void *a, const void *s)
{
    const uint32_t result = self->ForwardToSlot5(a, s);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_Slot8(CRandomMaps *self, const void *s, uint32_t b)
{
    const uint32_t result = self->Slot8(s, b);
    S4R_NO_TAIL_JUMP();
    return result;
}
