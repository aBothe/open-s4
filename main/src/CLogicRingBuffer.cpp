/**
 * @file CLogicRingBuffer.cpp
 * @brief CLogicRingBuffer (CLogicRingBuffer.hpp): the deleting destructor (0x4E4B90) and the drain of the saved entries (0x4E4B20).
 */

#include "engine/ExeImage.hpp"
#include "engine/IEventEngine.hpp"
#include "s4.h"
#include "CLogicRingBuffer.hpp"
#include "CRingBuffer_CEvn_Logic.hpp"
#include "BBSupportImports.h"
#include "io/stream/CMemStream.hpp"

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
    CRingBuffer_CEvn_Logic *const ring = reinterpret_cast<CRingBuffer_CEvn_Logic *>(this);
    ring->CallSaveHead();
    uint32_t count = 0;
    uint32_t last = ring->CallSavedHeadIsNotTail();
    if (static_cast<uint8_t>(last) != 0) {
        do {
            ring->CallTakeSavedEntry();
            ++count;
            last = ring->CallSavedHeadIsNotTail();
        } while (static_cast<uint8_t>(last) != 0);
    }
    reinterpret_cast<io::stream::CMemStream *>(stream)->WriteDword(count);
    ring->CallSaveHead();
    last = ring->CallSavedHeadIsNotTail();
    if (static_cast<uint8_t>(last) != 0) {
        do {
            void *const entry = ring->CallTakeSavedEntry();
            reinterpret_cast<EntryFn>(VFUNC(entry, 1))(entry, stream);
            last = ring->CallSavedHeadIsNotTail();
        } while (static_cast<uint8_t>(last) != 0);
    }
    return last;
}

/* 0x4E4A30 (stdcall, two stack arguments (the secondary this, the stream); ret 8; secondary vtable 0x5DC3F0 slot 0). See the
   header. The scratch entry is 0x20 bytes at ebp-0x30 in the original: its vptr is the CEvn_Logic vtable (the import at 0x5C10AC;
   the CEvn_Event vtable stored first is overwritten), and the words the original zeroes are 0, +0x10 is the first dword of the
   child at +0x18 of the event engine (0xA32A10), or 0 when either pointer is null. The bytes the original leaves unset are zero
   here. The original's return is the count: its eax at every exit (the loop reloads the count after each call). */
uint32_t CLogicRingBuffer::LoadSavedEntries(void *stream)
{
    uint8_t scratch[0x20];
    __builtin_memset(scratch, 0, sizeof scratch);
    const uint32_t engine = reinterpret_cast<uint32_t>(::engine::IEventEngine::Current());
    const uint32_t child = (engine != 0) ? *reinterpret_cast<const uint32_t *>(engine + 0x18) : 0;
    const uint32_t first = (child != 0) ? *reinterpret_cast<const uint32_t *>(child) : 0;
    *reinterpret_cast<void **>(scratch + 0x00) = CEvn_Logic_vftable; /* EventEngine.dll CEvn_Logic vtable */
    *reinterpret_cast<uint32_t *>(scratch + 0x10) = first;

    /* the stream's slot 2 (stdcall, the stream as its one argument: the ecx of the original is the vtable and is not read) */
    const uint32_t count = reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDword();
    for (uint32_t i = 0; i < count; ++i) {
        /* slot 1 of this (thiscall, the scratch as its one argument; the answer is al) */
        const uint8_t wrote = static_cast<uint8_t>(reinterpret_cast<CRingBuffer_CEvn_Logic *>(this)->CallPutTailEntry(scratch));
        if (wrote == 0) {
            BBSupportTracePrint(3, "FATAL ERROR: Can't write to logic ringbuffer during load!");
            BBSupportTracePrintF(3, "->          Event#: %d", static_cast<unsigned>(i));
            const int answer = BBSupportDbgReport(
                1,reinterpret_cast<const char *>(EXE_ADDRESS(0x00654938u)), 0x30u, "Internal error (L0)- aborting!\nInterner Fehler (L0) aufgetreten! Programm wird abgebrochen!");
            if (answer == 1) {
                __asm__ volatile("int3");
            }
        }
    }
    return count;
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

uint32_t CC_STDCALL S4R_CLogicRingBuffer_LoadSavedEntries(void *secondary, void *stream)
{
    CLogicRingBuffer *const self = reinterpret_cast<CLogicRingBuffer *>(static_cast<uint8_t *>(secondary) - 0x18);
    const uint32_t r = self->LoadSavedEntries(stream);
    S4R_NO_TAIL_JUMP();
    return r;
}
