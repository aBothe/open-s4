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

game::CInputProcessor game::CInputProcessor::s_instance;

namespace game {

/* the vtable stored first (0x5D75FC, RTTI CInputProcessor) and the final vtable stored before the block at +4 is freed */
#define VTBL_CInputProcessor_Initial ((const void *)0x005D75FCu)
#define VTBL_CInputProcessor_Final   ((const void *)0x005D7608u)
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
    0, 0x004AAC60u, 4, 0x004AF340u, 68, 0x004AF300u, 12, 0x004AAA70u,
    16, 0x004AB330u, 20, 0x004ABBA0u, 24, 0x004AACD0u, 28, 0x004ABF00u,
    32, 0x004ABCA0u, 36, 0x004ABCC0u, 40, 0x004ABDA0u, 44, 0x004ABE50u,
    48, 0x004AAF40u, 52, 0x004AB0C0u, 60, 0x004AB240u, 56, 0x004AAD50u,
    64, 0x004AB2F0u, 72, 0x004AC030u, 76, 0x004AC0E0u, 84, 0x004AC1A0u,
    88, 0x004AC1E0u, 92, 0x004AC3D0u, 96, 0x004AC490u, 100, 0x004AC550u,
    104, 0x004AC600u, 108, 0x004AC9C0u, 112, 0x004AC6D0u, 116, 0x004AC900u,
    120, 0x004ADD40u, 124, 0x004AE250u, 128, 0x004ADB00u, 132, 0x004ADC30u,
    136, 0x004AE010u, 140, 0x004AE1C0u, 144, 0x004AE230u, 148, 0x004AE1D0u,
    152, 0x004AE1F0u, 160, 0x004AE430u, 164, 0x004AE260u, 80, 0x004AAC70u,
    224, 0x004AACA0u, 156, 0x004AE370u, 192, 0x004AD640u, 196, 0x004AD470u,
    168, 0x004ACB10u, 172, 0x004ACB20u, 296, 0x004AF2E0u, 176, 0x004AB460u,
    180, 0x004AB4A0u, 184, 0x004AB4E0u, 188, 0x004AB520u, 200, 0x004AB5A0u,
    204, 0x004AB630u, 208, 0x004AB5E0u, 216, 0x004AD160u, 212, 0x004AD070u,
    272, 0x004ABA10u, 276, 0x004AB950u, 280, 0x004AB7F0u, 284, 0x004AB8A0u,
    288, 0x004AB730u, 292, 0x004AB670u, 328, 0x004B0670u, 300, 0x004ABAD0u,
    228, 0x004ACCE0u, 232, 0x004ACCB0u, 236, 0x004ACD20u, 240, 0x004ACD70u,
    244, 0x004ACDC0u, 248, 0x004ACE10u, 252, 0x004ACE60u, 256, 0x004ACEB0u,
    260, 0x004ACF00u, 264, 0x004AD000u, 268, 0x004AD050u, 304, 0x004AE540u,
    308, 0x004AE710u, 312, 0x004AE620u, 316, 0x004AE7E0u, 320, 0x004AE900u,
    324, 0x004B0560u, 8, 0x004AF330u, 332, 0x004B0760u, 336, 0x004B0770u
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
