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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CInputProcessor.hpp"

namespace game {

/* the vtable stored first (0x5D75FC, RTTI CInputProcessor) and the final vtable stored before the block at +4 is freed */
#define VTBL_CInputProcessor_Initial ((const void *)EXE_ADDRESS(0x005D75FC))
#define VTBL_CInputProcessor_Final   ((const void *)EXE_ADDRESS(0x005D7608))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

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
    vtable = VTBL_CInputProcessor_Initial;

    /* the list owned at +8 */
    if (stateMachine) {
        ClearQueue(stateMachine);
        OPERATOR_DELETE(stateMachine);
        stateMachine = NULL;
    }

    /* the block of boxIds is freed without a null test in the original; operator delete takes a null pointer */
    OPERATOR_DELETE(boxIds.first);
    boxIds.first = NULL;
    boxIds.last = NULL;
    boxIds.end = NULL;

    /* the final vtable is stored, then the block of handlers is freed (also without a null test) */
    uint8_t *block = handlers;
    vtable = VTBL_CInputProcessor_Final;
    OPERATOR_DELETE(block);
}

void *CInputProcessor::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

/* 0x4AA680 (see the header): (offset, value) pairs of the 84 dword stores into the block at +4 */
static const uint32_t kBlockStores[] = {
    0, EXE_ADDRESS(0x004AAC60U), 4, EXE_ADDRESS(0x004AF340U), 68, EXE_ADDRESS(0x004AF300U), 12, EXE_ADDRESS(0x004AAA70U),
    16, EXE_ADDRESS(0x004AB330U), 20, EXE_ADDRESS(0x004ABBA0U), 24, EXE_ADDRESS(0x004AACD0U), 28, EXE_ADDRESS(0x004ABF00U),
    32, EXE_ADDRESS(0x004ABCA0U), 36, EXE_ADDRESS(0x004ABCC0U), 40, EXE_ADDRESS(0x004ABDA0U), 44, EXE_ADDRESS(0x004ABE50U),
    48, EXE_ADDRESS(0x004AAF40U), 52, EXE_ADDRESS(0x004AB0C0U), 60, EXE_ADDRESS(0x004AB240U), 56, EXE_ADDRESS(0x004AAD50U),
    64, EXE_ADDRESS(0x004AB2F0U), 72, EXE_ADDRESS(0x004AC030U), 76, EXE_ADDRESS(0x004AC0E0U), 84, EXE_ADDRESS(0x004AC1A0U),
    88, EXE_ADDRESS(0x004AC1E0U), 92, EXE_ADDRESS(0x004AC3D0U), 96, EXE_ADDRESS(0x004AC490U), 100, EXE_ADDRESS(0x004AC550U),
    104, EXE_ADDRESS(0x004AC600U), 108, EXE_ADDRESS(0x004AC9C0U), 112, EXE_ADDRESS(0x004AC6D0U), 116, EXE_ADDRESS(0x004AC900U),
    120, EXE_ADDRESS(0x004ADD40U), 124, EXE_ADDRESS(0x004AE250U), 128, EXE_ADDRESS(0x004ADB00U), 132, EXE_ADDRESS(0x004ADC30U),
    136, EXE_ADDRESS(0x004AE010U), 140, EXE_ADDRESS(0x004AE1C0U), 144, EXE_ADDRESS(0x004AE230U), 148, EXE_ADDRESS(0x004AE1D0U),
    152, EXE_ADDRESS(0x004AE1F0U), 160, EXE_ADDRESS(0x004AE430U), 164, EXE_ADDRESS(0x004AE260U), 80, EXE_ADDRESS(0x004AAC70U),
    224, EXE_ADDRESS(0x004AACA0U), 156, EXE_ADDRESS(0x004AE370U), 192, EXE_ADDRESS(0x004AD640U), 196, EXE_ADDRESS(0x004AD470U),
    168, EXE_ADDRESS(0x004ACB10U), 172, EXE_ADDRESS(0x004ACB20U), 296, EXE_ADDRESS(0x004AF2E0U), 176, EXE_ADDRESS(0x004AB460U),
    180, EXE_ADDRESS(0x004AB4A0U), 184, EXE_ADDRESS(0x004AB4E0U), 188, EXE_ADDRESS(0x004AB520U), 200, EXE_ADDRESS(0x004AB5A0U),
    204, EXE_ADDRESS(0x004AB630U), 208, EXE_ADDRESS(0x004AB5E0U), 216, EXE_ADDRESS(0x004AD160U), 212, EXE_ADDRESS(0x004AD070U),
    272, EXE_ADDRESS(0x004ABA10U), 276, EXE_ADDRESS(0x004AB950U), 280, EXE_ADDRESS(0x004AB7F0U), 284, EXE_ADDRESS(0x004AB8A0U),
    288, EXE_ADDRESS(0x004AB730U), 292, EXE_ADDRESS(0x004AB670U), 328, EXE_ADDRESS(0x004B0670U), 300, EXE_ADDRESS(0x004ABAD0U),
    228, EXE_ADDRESS(0x004ACCE0U), 232, EXE_ADDRESS(0x004ACCB0U), 236, EXE_ADDRESS(0x004ACD20U), 240, EXE_ADDRESS(0x004ACD70U),
    244, EXE_ADDRESS(0x004ACDC0U), 248, EXE_ADDRESS(0x004ACE10U), 252, EXE_ADDRESS(0x004ACE60U), 256, EXE_ADDRESS(0x004ACEB0U),
    260, EXE_ADDRESS(0x004ACF00U), 264, EXE_ADDRESS(0x004AD000U), 268, EXE_ADDRESS(0x004AD050U), 304, EXE_ADDRESS(0x004AE540U),
    308, EXE_ADDRESS(0x004AE710U), 312, EXE_ADDRESS(0x004AE620U), 316, EXE_ADDRESS(0x004AE7E0U), 320, EXE_ADDRESS(0x004AE900U),
    324, EXE_ADDRESS(0x004B0560U), 8, EXE_ADDRESS(0x004AF330U), 332, EXE_ADDRESS(0x004B0760U), 336, EXE_ADDRESS(0x004B0770U)
};

void CInputProcessor::SetBlockVtables()
{
    uint8_t *const block = handlers;
    for (size_t i = 0; i < sizeof(kBlockStores) / sizeof(kBlockStores[0]); i += 2) {
        *reinterpret_cast<uint32_t *>(block + kBlockStores[i]) = kBlockStores[i + 1];
    }
}

}

void CC_THISCALL S4R_CInputProcessor_DtorBody(game::CInputProcessor *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CInputProcessor_DeletingDestructor(game::CInputProcessor *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CInputProcessor_SetBlockVtables(game::CInputProcessor *self)
{
    self->SetBlockVtables();
    S4R_NO_TAIL_JUMP();
}
