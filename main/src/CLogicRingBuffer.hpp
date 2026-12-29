/* CLogicRingBuffer.hpp - the class CLogicRingBuffer (RTTI name .?AVCLogicRingBuffer@@) of S4_Main.exe, see s4.h
 *
 * It derives from CRingBuffer_CEvn_Logic (offset 0; its vtable 0x5DC3FC has the ring's seven slots) and from
 * io::ISaveChunkObject (offset 0x18, vtable 0x5DC3F0: load 0x4E4A30, save 0x4E4B20). The save files write it as chunk 0x84.
 */
#ifndef S4R_CLOGICRINGBUFFER_HPP
#define S4R_CLOGICRINGBUFFER_HPP

#include "msvc6.h"
#include "CRingBuffer_CEvn_Logic.hpp"
#include "io/ISaveChunkObject.hpp"

class CLogicRingBuffer final : public CRingBuffer_CEvn_Logic, public io::ISaveChunkObject {
public:
    void CC_STDCALL Load(io::stream::CMemStream &stream) override { LoadSavedEntries(&stream); }
    void CC_STDCALL Save(io::stream::CMemStream &stream) override { DrainSaved(&stream); }

    /* 0x4E4B20 (0x5DC3F0 slot 1; stdcall, two stack arguments (the secondary this, the stream); ret 8). Saves the head,
     * counts the saved entries it takes, writes the count, then takes each entry again and calls its slot 1 (CEvn_Logic's
     * save, EventEngine.dll) with the stream. Returns the eax of the last SavedHeadIsNotTail. */
    uint32_t DrainSaved(void *stream);

    /* 0x4E4A30 (0x5DC3F0 slot 0; stdcall, the same arguments; ret 8). It reads the count from the stream, then for each
     * entry calls PutTailEntry with a 0x20-byte scratch CEvn_Logic (vtable import 0x5C10AC, see the .cpp). A false answer
     * prints the fatal error of the load and reports it (an int3 when the report answers 1) and the loop goes on. Returns
     * the count. The EH frame is not reproduced: its one unwind action (0x5B91E0) destroys the scratch. */
    uint32_t LoadSavedEntries(void *stream);
};
static_assert(sizeof(CLogicRingBuffer) == 0x1C, "the logic ring buffer is 0x1C bytes");

void *CC_THISCALL S4R_CLogicRingBuffer_DeletingDestructor(CLogicRingBuffer *self, uint8_t flags); /* 0x4E4B90 */
uint32_t CC_STDCALL S4R_CLogicRingBuffer_DrainSaved(void *secondary, void *stream); /* 0x4E4B20 */
uint32_t CC_STDCALL S4R_CLogicRingBuffer_LoadSavedEntries(void *secondary, void *stream); /* 0x4E4A30 */

#endif
