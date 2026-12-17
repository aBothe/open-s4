/**
 * @file CSimpleNet.cpp
 * @brief game::net::CSimpleNet: the destructor body and the deleter.
 */

/*
 * CSimpleNet.cpp - the body (0x57F210) stores the vtable 0x6044AC, then for each receiver (count at +0xE0, pointers from
 * +0xE4) traces "Simplenet: Shutting down receiver socket %u" and calls the slots 0xA32478(socket, 2) and 0xA32470(socket).
 * It does the same for the pointer at +0x164. Then it drains the list at +0xB8 (sentinel +0xBC, count +0xC0) and the list at
 * +4 (sentinel +8, count +0xC), calls the slot 0xA32450, releases the shared block at +0xD4, and frees both sentinels.
 *
 * The original's EH frame (fs:[0] push and restore) only matters when an exception passes through; a destructor here does
 * not throw, so the frame is not reproduced. The slots 0xA32450, 0xA32470 and 0xA32478 are in .data and are filled at run
 * time, so they are called through IAT_PTR rather than named.
 *
 * The original has two more pop-and-erase loops, one on each list, placed after 0xA32450 and the shared-block release
 * (0x57F334 and 0x57F387). Each list was already drained of its nodes before that call, and nothing between the drain and
 * the loop inserts into a list, so both loops find an empty list and do nothing. The rebuild therefore runs each drain once,
 * in FreeList, which is the same effect.
 */
#include "s4.h"
#include "game/net/CSimpleNet.hpp"

namespace game::net {

/* the vtable stored by the body (RTTI CSimpleNet) */
#define VTBL_CSimpleNet ((const void *)0x006044AC)
/* BB_Support's trace function (level, format, ...) */
#define SIMPLENET_TRACE ((void (CC_CDECL *)(int, const char *, ...))IAT_PTR(0x005C1064))
/* the runtime-filled slots: 0xA32478(s, 2) and 0xA32470(s) are called once per receiver, 0xA32450() once */
#define SIMPLENET_SLOT_A32478 ((void (CC_STDCALL *)(void *, int))IAT_PTR(0x00A32478))
#define SIMPLENET_SLOT_A32470 ((void (CC_STDCALL *)(void *))IAT_PTR(0x00A32470))
#define SIMPLENET_SLOT_A32450 ((void (CC_STDCALL *)(void))IAT_PTR(0x00A32450))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))
/* the field at byte offset off of a CSimpleNet, with type T */
#define SN_FIELD(T, off) (*reinterpret_cast<T *>(reinterpret_cast<uint8_t *>(this) + (off)))

void CSimpleNet::EraseNode(void *list, void *nodev)
{
    uint8_t *node = static_cast<uint8_t *>(nodev);
    void *next = *reinterpret_cast<void **>(node);
    void *prev = *reinterpret_cast<void **>(node + 4);
    /* unlink: prev->next = next; next->prev = prev */
    *reinterpret_cast<void **>(prev) = next;
    *reinterpret_cast<void **>(static_cast<uint8_t *>(next) + 4) = prev;
    OPERATOR_DELETE(node);
    (*reinterpret_cast<int *>(static_cast<uint8_t *>(list) + 8))--;
}

void CSimpleNet::DrainList(void *list)
{
    void *sentinel = *reinterpret_cast<void **>(static_cast<uint8_t *>(list) + 4);
    void *node = *reinterpret_cast<void **>(sentinel);
    while (node != sentinel) {
        void *next = *reinterpret_cast<void **>(node);
        EraseNode(list, node);
        node = next;
    }
}

void CSimpleNet::FreeList(void *list)
{
    DrainList(list);
    uint8_t *l = static_cast<uint8_t *>(list);
    /* the sentinel is freed without a null test in the original; operator delete takes a null pointer */
    OPERATOR_DELETE(*reinterpret_cast<void **>(l + 4));
    *reinterpret_cast<void **>(l + 4) = NULL;
    *reinterpret_cast<int *>(l + 8) = 0;
}

void CSimpleNet::ReleaseShared(uint8_t *p)
{
    uint8_t c = p[-1];
    if (c == 0 || c == 0xFF)
        OPERATOR_DELETE(p - 1);
    else
        p[-1] = static_cast<uint8_t>(c - 1);
}

void CSimpleNet::DestructBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CSimpleNet;

    /* each receiver is traced and closed */
    for (int i = 0; i < SN_FIELD(int, 0xE0); i++) {
        void *s = SN_FIELD(void *, 0xE4 + 4 * i);
        SIMPLENET_TRACE(1, "Simplenet: Shutting down receiver socket %u", i);
        SIMPLENET_SLOT_A32478(s, 2);
        SIMPLENET_SLOT_A32470(s);
    }
    void *s164 = SN_FIELD(void *, 0x164);
    SIMPLENET_SLOT_A32478(s164, 2);
    SIMPLENET_SLOT_A32470(s164);

    /* the lists: the one at +0xB8 and the one at +4 are drained (their nodes erased) */
    DrainList(reinterpret_cast<uint8_t *>(this) + 0xB8);
    DrainList(reinterpret_cast<uint8_t *>(this) + 4);

    SIMPLENET_SLOT_A32450();

    /* the shared block at +0xD4 is released, then the pointer and two counters are cleared */
    void *shared = SN_FIELD(void *, 0xD4);
    if (shared)
        ReleaseShared(static_cast<uint8_t *>(shared));
    SN_FIELD(void *, 0xD4) = NULL;
    SN_FIELD(void *, 0xD8) = NULL;
    SN_FIELD(void *, 0xDC) = NULL;

    /* the sentinels of both lists are freed and their heads and counts cleared */
    FreeList(reinterpret_cast<uint8_t *>(this) + 0xB8);
    FreeList(reinterpret_cast<uint8_t *>(this) + 4);
}

void CSimpleNet::Delete()
{
    DestructBody();
    OPERATOR_DELETE(this);
}

} /* namespace game::net */

using game::net::CSimpleNet;

void CC_THISCALL S4R_CSimpleNet_DestructBody(CSimpleNet *self)
{
    self->DestructBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CSimpleNet_Delete(CSimpleNet *self)
{
    /* the original tests this for null (test esi,esi) before it runs the body and frees the object */
    if (self)
        self->Delete();
    S4R_NO_TAIL_JUMP();
}

uint32_t CSimpleNet::ReturnDword10()
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x10);
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword10(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CSimpleNet::ReturnDword17C()
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x17C);
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword17C(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword17C();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CSimpleNet::ReturnDword19C()
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x19C);
}

uint8_t CSimpleNet::ReturnByteCC()
{
    return *(reinterpret_cast<uint8_t *>(this) + 0xCC);
}

uint8_t CC_THISCALL S4R_CSimpleNet_ReturnByteCC(CSimpleNet *self)
{
    const uint8_t result = self->ReturnByteCC();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CSimpleNet_ReturnDword19C(CSimpleNet *self)
{
    const uint32_t result = self->ReturnDword19C();
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CSimpleNet::StoreAddressAndConvert(uint32_t address)
{
    *reinterpret_cast<uint32_t *>(0x00A31C24) = address;
    return reinterpret_cast<void *(CC_STDCALL *)(uint32_t)>(*reinterpret_cast<void *const *>(0x00A31C1C))(address);
}

/* self (ecx) is not used by the original; the stack argument is the address */
void *CC_THISCALL S4R_CSimpleNet_StoreAddressAndConvert(void *self, uint32_t address)
{
    void *const result = CSimpleNet::StoreAddressAndConvert(address);
    S4R_NO_TAIL_JUMP();
    return result;
}
