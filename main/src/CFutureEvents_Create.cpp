/**
 * @file CFutureEvents_Create.cpp
 * @brief CFutureEvents::Create (0x4A47F0): allocates one CFutureEvents block and constructs it in place.
 */

/*
 * CFutureEvents_Create.cpp - 0x4A47F0 (cdecl, no argument, ret; returns the new object or 0). The listing allocates 0x60010
 * bytes with operator new (0x5B0242); on a null block it returns 0 without constructing. Otherwise it passes the block in ecx
 * to the constructor 0x4A4850 and returns that constructor's result, which is the block itself. The original's exception
 * frame guards the allocation and the constructor call; it only restores fs:[0] and rethrows, so the rebuild has no frame.
 * The only caller is the constructor of CLogic (0x4B2680), which stores the result at +0x20 of the logic object.
 */
#include "s4.h"
#include "CFutureEvents.hpp"

/* 0x4A47F0 (cdecl, no argument; ret 0): the new future-events object, or 0 when the allocation fails */
CFutureEvents *CFutureEvents::Create()
{
    void *const block = msvc6::OperatorNew(sizeof(CFutureEvents));
    if (block == nullptr)
        return nullptr;
    return static_cast<CFutureEvents *>(block)->Construct();
}

CFutureEvents *CC_CDECL S4R_CFutureEvents_Create(void)
{
    CFutureEvents *const created = CFutureEvents::Create();
    S4R_NO_TAIL_JUMP();
    return created;
}
