/* CLogicRingBuffer.hpp - the class CLogicRingBuffer (RTTI name .?AVCLogicRingBuffer@@) of S4_Main.exe, see s4.h
 *
 * Its layout, from the RTTI and the functions below:
 *   offset 0x00: the CRingBuffer<CEvn_Logic> part (CRingBuffer_CEvn_Logic.hpp); the primary vtable is 0x5DC3FC, whose
 *                slot 0 is the deleting destructor 0x4E4B90 and whose slots 1 to 6 are the ring slots of 0x5DC41C
 *   offset 0x18: a second base with the secondary vtable 0x5DC3F0; its slot 1 is 0x4E4B20 (DrainSaved below), which is
 *                entered with this - 0x18
 * The rest of the layout is not mapped yet.
 */
#ifndef S4R_CLOGICRINGBUFFER_HPP
#define S4R_CLOGICRINGBUFFER_HPP

#include "msvc6.h"

class CLogicRingBuffer {
public:
    /* 0x4E4B90 (vtable slot 0 of 0x5DC3FC; thiscall, one stack argument (flags); ret 4): the deleting destructor. It runs the
     * destructor body of the CRingBuffer<CEvn_Logic> part (0x4E4BB0: the vtable becomes 0x5DC41C, the child at +0x14 gets slot 2
     * with flag 3), then frees the object when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x4E4B20 (secondary vtable 0x5DC3F0, slot 1; stdcall, two stack arguments (the secondary this, the stream); ret 8). The
     * member gets this = the secondary this - 0x18. It calls slot 4 (SaveHead) of this, counts the entries it takes with slot 6
     * while slot 5 (SavedHeadIsNotTail) says so, calls the stream's slot 5 with (stream, count), calls slot 4 again, then takes
     * each remaining entry with slot 6 and calls the entry's slot 1 with (entry, stream) while slot 5 says so. The result is the
     * eax of the last slot 5 call (its low byte is the bool; the upper bits are whatever that call left). */
    uint32_t DrainSaved(void *stream);

    /* 0x4E4A30 (secondary vtable 0x5DC3F0, slot 0; stdcall, two stack arguments (the secondary this, the stream); ret 8). The
     * member gets this = the secondary this - 0x18. It takes the count from the stream (its slot 2, stdcall with the stream as
     * the only argument), then for each entry calls slot 1 of this (thiscall, one argument: a 0x20-byte scratch CEvn_Logic built
     * from the vtable 0x5C10AC and the event engine's child, see the .cpp). A false answer prints the fatal error of the load
     * and reports it (an int3 when the report answers 1) and the loop goes on. Returns the count (eax at every exit). The EH frame
     * is not reproduced: its one unwind action (0x5B91E0) destroys the scratch and nothing runs on the normal path. */
    uint32_t LoadSavedEntries(void *stream);
};

void *CC_THISCALL S4R_CLogicRingBuffer_DeletingDestructor(CLogicRingBuffer *self, uint8_t flags); /* 0x4E4B90 */
uint32_t CC_STDCALL S4R_CLogicRingBuffer_DrainSaved(void *secondary, void *stream); /* 0x4E4B20 */
uint32_t CC_STDCALL S4R_CLogicRingBuffer_LoadSavedEntries(void *secondary, void *stream); /* 0x4E4A30 */

#endif
