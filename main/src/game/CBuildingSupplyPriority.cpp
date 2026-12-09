/*
 * CBuildingSupplyPriority.cpp - the constructor of CBuildingSupplyPriority (0x488090, vtable 0x5D68D4).
 *
 * The constructor's single argument is the kind (a dword at [esp+4] of the entry). The original reads its low byte twice
 * (al and cl both come from that one dword) for the base's +4 and +5 bytes: kept (see BUGS.md).
 */
#include "s4.h"

namespace game {

/* the kind initializers: original code, thiscall, no arguments, ret 0 (0x488090's jump table at 0x4881A4) */
#define ORIG_4892A0_Kind0 ((void (CC_THISCALL *)(void *))0x004892A0)
#define ORIG_489970_Kind1 ((void (CC_THISCALL *)(void *))0x00489970)
#define ORIG_48A290_Kind2 ((void (CC_THISCALL *)(void *))0x0048A290)
#define ORIG_48AAF0_Kind4 ((void (CC_THISCALL *)(void *))0x0048AAF0)

/* 0x488090 (the body, after the hook's prologue): the base part, the vtable, then the kind's initializer.
 * kind 3 has no initializer, and a kind above 4 is ignored (cmp eax, 4 / ja 0x48818C). */
void CBuildingSupplyPriority::Construct(unsigned kind)
{
    ConstructBase((uint8_t)kind, (uint8_t)kind);          /* 0x4880A8..0x488147: the base part */
    vtable = VTBL_CBuildingSupplyPriority;                 /* 0x48815B: mov [esi], 0x5D68D4 */

    switch (kind) {                                        /* 0x488150..0x488163: cmp eax, 4; ja; jmp [eax*4 + 0x4881A4] */
    case 0: ORIG_4892A0_Kind0(this); break;                /* 0x48816A: mov ecx, esi; call 0x4892A0 */
    case 1: ORIG_489970_Kind1(this); break;                /* 0x488173: call 0x489970 */
    case 2: ORIG_48A290_Kind2(this); break;                /* 0x48817C: call 0x48A290 */
    case 3: break;                                         /* 0x48818C: no initializer */
    case 4: ORIG_48AAF0_Kind4(this); break;                /* 0x488185: call 0x48AAF0 */
    default: break;                                        /* above 4: 0x48818C */
    }
}

}

/* hook entry (0x488090): the constructor is thiscall with one stack argument, so the callee pops 4 (ret 4) */
game::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(game::CBuildingSupplyPriority *self,
                                                                                unsigned kind)
{
    self->Construct(kind);
    return self;
}
