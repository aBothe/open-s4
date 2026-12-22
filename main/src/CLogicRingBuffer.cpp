/**
 * @file CLogicRingBuffer.cpp
 * @brief CLogicRingBuffer (CLogicRingBuffer.hpp): the deleting destructor (0x4E4B90) and the drain of the saved entries (0x4E4B20).
 */

#include "s4.h"
#include "CLogicRingBuffer.hpp"
#include "CRingBuffer_CEvn_Logic.hpp"

/* the slot types of the ring (thiscall, no arguments) and of the stream and entry calls (stdcall, as the original pushes the
   arguments and does not clean up) */
typedef void (CC_THISCALL *RingVoidFn)(void *);
typedef uint32_t (CC_THISCALL *RingBoolFn)(void *);
typedef void *(CC_THISCALL *RingTakeFn)(void *);
typedef void (CC_STDCALL *StreamCountFn)(void *, uint32_t);
typedef void (CC_STDCALL *EntryFn)(void *, void *);

/* 0x4E4B90 (thiscall, one stack argument (flags); ret 4; vtable slot 0 of 0x5DC3FC). The original calls the destructor body of the
   CRingBuffer<CEvn_Logic> part (0x4E4BB0), which is the base's deleting destructor on the same object (the base is at offset 0). */
void *CLogicRingBuffer::DeletingDestructor(uint8_t flags)
{
    return reinterpret_cast<CRingBuffer_CEvn_Logic *>(this)->DeletingDestructor(flags);
}

/* 0x4E4B20 (stdcall, two stack arguments (the secondary this, the stream); ret 8; secondary vtable 0x5DC3F0 slot 1). See the
   header. The original keeps the eax of the last slot 5 call as its return; this port returns that call's eax as well. */
uint32_t CLogicRingBuffer::DrainSaved(void *stream)
{
    reinterpret_cast<RingVoidFn>(VFUNC(this, 4))(this);
    uint32_t count = 0;
    uint32_t last = reinterpret_cast<RingBoolFn>(VFUNC(this, 5))(this);
    if (static_cast<uint8_t>(last) != 0) {
        do {
            reinterpret_cast<RingTakeFn>(VFUNC(this, 6))(this);
            ++count;
            last = reinterpret_cast<RingBoolFn>(VFUNC(this, 5))(this);
        } while (static_cast<uint8_t>(last) != 0);
    }
    reinterpret_cast<StreamCountFn>(VFUNC(stream, 5))(stream, count);
    reinterpret_cast<RingVoidFn>(VFUNC(this, 4))(this);
    last = reinterpret_cast<RingBoolFn>(VFUNC(this, 5))(this);
    if (static_cast<uint8_t>(last) != 0) {
        do {
            void *const entry = reinterpret_cast<RingTakeFn>(VFUNC(this, 6))(this);
            reinterpret_cast<EntryFn>(VFUNC(entry, 1))(entry, stream);
            last = reinterpret_cast<RingBoolFn>(VFUNC(this, 5))(this);
        } while (static_cast<uint8_t>(last) != 0);
    }
    return last;
}

void *CC_THISCALL S4R_CLogicRingBuffer_DeletingDestructor(CLogicRingBuffer *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CLogicRingBuffer_DrainSaved(void *secondary, void *stream)
{
    CLogicRingBuffer *const self = reinterpret_cast<CLogicRingBuffer *>(static_cast<uint8_t *>(secondary) - 0x18);
    const uint32_t r = self->DrainSaved(stream);
    S4R_NO_TAIL_JUMP();
    return r;
}
