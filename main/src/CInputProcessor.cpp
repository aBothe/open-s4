/**
 * @file CInputProcessor.cpp
 * @brief CInputProcessor (global namespace): the destructor body, the list helper and the deleting destructor.
 */

/*
 * CInputProcessor.cpp - the body (0x4AA5F0) releases in this order: the list at +8 (ClearQueue, then the list block itself,
 * then +8 is zeroed), the block at +0x58 (then +0x58, +0x5C and +0x60 are zeroed), and the block at +4 (after the final vtable
 * store). The original's EH frame (fs:[0] push and restore) only matters when an exception passes through; a destructor here
 * does not throw, so the frame is not reproduced.
 */
#include "s4.h"
#include "CInputProcessor.hpp"

/* the vtable stored first (0x5D75FC, RTTI CInputProcessor) and the final vtable stored before the block at +4 is freed */
#define VTBL_CInputProcessor_Initial ((const void *)0x005D75FC)
#define VTBL_CInputProcessor_Final   ((const void *)0x005D7608)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))
/* the field at byte offset off of this, with type T */
#define CIP_FIELD(T, off) (*reinterpret_cast<T *>(reinterpret_cast<uint8_t *>(this) + (off)))

void CInputProcessor::ClearQueue(void *qv)
{
    uint8_t *q = static_cast<uint8_t *>(qv);
    void *buf = *reinterpret_cast<void **>(q + 4);
    if (buf)
        OPERATOR_DELETE(buf);

    uint8_t *sentinel = *reinterpret_cast<uint8_t **>(q + 0x10);
    uint8_t *node = *reinterpret_cast<uint8_t **>(sentinel);
    while (node != sentinel) {
        uint8_t *next = *reinterpret_cast<uint8_t **>(node);
        uint8_t *prev = *reinterpret_cast<uint8_t **>(node + 4);
        /* unlink: prev->next = next; next->prev = prev */
        *reinterpret_cast<uint8_t **>(prev) = next;
        *reinterpret_cast<uint8_t **>(next + 4) = prev;
        OPERATOR_DELETE(node);
        (*reinterpret_cast<int *>(q + 0x14))--;
        node = next;
    }
    OPERATOR_DELETE(sentinel);
    *reinterpret_cast<void **>(q + 0x10) = NULL;
    *reinterpret_cast<int *>(q + 0x14) = 0;
}

void CInputProcessor::DtorBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CInputProcessor_Initial;

    /* the list owned at +8 */
    void *list = CIP_FIELD(void *, 8);
    if (list) {
        ClearQueue(list);
        OPERATOR_DELETE(list);
        CIP_FIELD(void *, 8) = NULL;
    }

    /* the block at +0x58 is freed without a null test in the original; operator delete takes a null pointer */
    OPERATOR_DELETE(CIP_FIELD(void *, 0x58));
    CIP_FIELD(void *, 0x58) = NULL;
    CIP_FIELD(void *, 0x5C) = NULL;
    CIP_FIELD(void *, 0x60) = NULL;

    /* the final vtable is stored, then the block at +4 is freed (also without a null test) */
    void *block4 = CIP_FIELD(void *, 4);
    *reinterpret_cast<const void **>(this) = VTBL_CInputProcessor_Final;
    OPERATOR_DELETE(block4);
}

void *CInputProcessor::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void CC_THISCALL S4R_CInputProcessor_DtorBody(CInputProcessor *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CInputProcessor_DeletingDestructor(CInputProcessor *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
