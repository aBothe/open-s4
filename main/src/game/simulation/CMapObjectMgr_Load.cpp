/*
 * CMapObjectMgr_Load.cpp - CMapObjectMgr::Load (0x475A50, thiscall, one stack argument: the chunk file; ret 4). The map
 * objects of a save: chunk 0xAA, read through an istringstream whose exception mask is badbit | failbit. The try block starts
 * at the version read (original state 4) and catches std::ios_base::failure; the invalid-version throw is not caught here.
 *
 * Listing, block by block:
 *   0x475A50-0x475A7E  the frame; the trace "CMapObjectMgr load" (0x62C984).
 *   0x475A7F-0x475A9A  the flag: the byte at [ebp+0x0B] is the top byte of the file pointer argument (the caller's stack
 *                      slot is read as a byte and a word, see "Argument slot" below). FindChunk(0xAA, 0, &extra, none);
 *                      extra is not read afterwards.
 *   0x475AA9-0x475AE6  the text: its first byte gets the flag, _Tidy(false), assign(chunk, strlen(chunk)).
 *   0x475AE8-0x475B1B  the istringstream (CIStringStream::Construct, the mask saved).
 *   0x475B3F-0x475B6C  the mask is set to badbit | failbit, clear(state, false).
 *   0x475B7C-0x475B9C  state 4: version (unsigned); not 1 -> throw the invalid-map exception (0x5B0280, info 0x60C650).
 *   0x475BA1-0x475C2B  state 5: record A (flag in its first byte, iterators and map cleared); the update vector is resized
 *                      to 32 records (ResizeListsTo32); record A is drained (its pop loop never runs).
 *   0x475C44-0x475CEA  currentSlot = 0; record B as A; state 6: the killed vector is resized; record B drained.
 *   0x475CEC-0x475D5A  state 4: ints SearchStart (0x62C978), LastId (0x778A50), PeakId (0x778A54), NextSerial (0x62C97C);
 *                      unsigned LogicCrc (0x62C980), currentSlot, the update group count.
 *   0x475D61-0x475E0C  the update lists: per group an unsigned entry count, per entry an unsigned short pushed at the back
 *                      of updateLists[group] (push_back as the deque code does it, PushBackWord).
 *   0x475E0E-0x475EC5  the killed lists: the same with killedLists (+0x18).
 *   0x475ECB-0x475ED8  the catch handler (state 4..6): trace "output defect", then continues at 0x475EDE.
 *   0x475EDE-0x475F36  the end: RestoreMask(old), the stream destroyed, the text freed (normal and caught paths).
 *   Unwind map (FuncInfo 0x6113F0): state 5 and 6 drain record A and B (0x476E40), state 4..0 destroy the stream and the text.
 *
 * Argument slot: the original reads [ebp+0x0A] (a word) and [ebp+0x0B] (a byte) from its stack argument, i.e. the high bytes of
 * the file pointer (argument at [ebp+0x08]). The byte is read before any word is stored there, so it is the file pointer's top
 * byte (the flag). The word is a scratch for each element read; nothing reads the argument slot after the store. The rebuild
 * keeps the flag and uses a local word for the scratch: no byte of the caller's pointer is written.
 *
 * Not proven here: the ios_base and basic_ios constructor and destructor imports. The original calls the basic_ios
 * constructor (0x5C14E8) and destructor (0x5C15C0) and the istringstream destructor (0x5C13CC) on the stream's parts; CIStringStream
 * (shared with the other istringstream loaders) uses the ios_base constructor (0x5C1520) and the ios_base destructor (0x5C1598).
 * The effects are expected equal, but not verified in the game.
 *
 * Bug of the original kept: the list indices are not checked against 32 (a count above 32 writes past the vector's 32 records).
 * Not built here and not run: the syntax check only.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_deque.h"
#include "msvc6_exception.h"
#include "msvc6_stream.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CIStringStream.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"

using msvc6::CatchTypeFrame;

namespace game::simulation {

namespace {

using Record = msvc6::DequeRecord<uint16_t>;

static_assert(sizeof(Record) == 0x30, "list records are 0x30 bytes");

/* the chunk of the map objects and the version the loader accepts */
constexpr uint32_t kMapObjectsChunkId = 0xAA;
constexpr uint32_t kMapObjectsVersion = 1;

/* the invalid-map exception: an object with only its vtable (0x5C1B88), thrown with the info 0x60C650 (CBBException::ThrowInfo) */
struct InvalidMapException {
    const void *vtable;
};

void ThrowInvalidMap()
{
    InvalidMapException exception = {reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1B88))};
    msvc6::CxxThrowException(&exception, engine::bbsupport::CBBException::ThrowInfo());
}

/* 0x477DA0 is BuyBack, 0x476E40 is Drain. The original's push_back of one word at the back of a record (0x475DAC-0x475DEE):
   with the record non-empty and its end cursor not at the end of the block, the cursor moves one word and the word is stored
   there; when the cursor then reaches the block end the store comes first and BuyBack follows. Otherwise (empty record, or the
   cursor at the block end) BuyBack runs first and the word is stored at the new cursor. The count goes up by one. */
void PushBackWord(Record &list, uint16_t value)
{
    if (list.count != 0 && list.end.cur != list.end.blockEnd) {
        uint16_t *stored = list.end.cur;
        list.end.cur = stored + 1;
        *stored = value;
        if (list.end.cur == list.end.blockEnd)
            list.BuyBack();
    } else {
        list.BuyBack();
        uint16_t *stored = list.end.cur;
        list.end.cur = stored + 1;
        *stored = value;
    }
    list.count += 1;
}

/* the normal exit of a temporary record: its pop loop (0x476F00 is PopFront) runs while the count is not zero. It never
   does here: the record is the value of the resize and is not filled. */
void PopAllRecords(Record &record)
{
    while (record.count != 0)
        record.PopFront();
}

/* the body of the try block: the version, the id counters, the logic checksum, the current slot and the lists */
__attribute__((noinline)) void ReadMapObjects(CMapObjectMgr &mgr, msvc6::IStream &in, uint8_t flag)
{
    uint32_t version = 0;
    in >> &version;
    if (version != kMapObjectsVersion)
        ThrowInvalidMap();

    /* state 5: the update vector is resized with a record whose first byte is the flag; an exception drains the record */
    Record updateValue{};
    updateValue.pad00 = flag;
    {
        msvc6::UnwindGuard drainUpdateValue([&] { updateValue.Drain(); });
        CMapObjectMgr::ResizeListsTo32(mgr.UpdateVector(), updateValue);
        drainUpdateValue.Dismiss();
    }
    PopAllRecords(updateValue);

    mgr.currentSlot = 0;

    /* state 6: the killed vector, the same way */
    Record killedValue{};
    killedValue.pad00 = flag;
    {
        msvc6::UnwindGuard drainKilledValue([&] { killedValue.Drain(); });
        CMapObjectMgr::ResizeListsTo32(mgr.KilledVector(), killedValue);
        drainKilledValue.Dismiss();
    }
    PopAllRecords(killedValue);

    /* state 4: the id counters, the logic checksum and the current slot (the unsigned read of the original) */
    in >> &CObjectList::SearchStart();
    in >> &CObjectList::LastId();
    in >> &CObjectList::PeakId();
    in >> &CObjectList::NextSerial();
    in >> &CMapObjectMgr::LogicCrc();
    in >> reinterpret_cast<unsigned *>(&mgr.currentSlot);

    uint32_t updateGroupCount = 0;
    in >> &updateGroupCount;
    for (uint32_t group = 0; group < updateGroupCount; ++group) {
        uint32_t entryCount = 0;
        in >> &entryCount;
        for (uint32_t entry = 0; entry < entryCount; ++entry) {
            uint16_t word = 0;
            in >> &word;
            PushBackWord(mgr.updateLists[group], word);
        }
    }

    uint32_t killedGroupCount = 0;
    in >> &killedGroupCount;
    for (uint32_t group = 0; group < killedGroupCount; ++group) {
        uint32_t entryCount = 0;
        in >> &entryCount;
        for (uint32_t entry = 0; entry < entryCount; ++entry) {
            uint16_t word = 0;
            in >> &word;
            PushBackWord(mgr.killedLists[group], word);
        }
    }
}

/* false when a stream failure was caught (the handler traces "output defect" in the caller) */
__attribute__((noinline)) bool TryReadMapObjects(CMapObjectMgr &mgr, msvc6::IStream &in, uint8_t flag)
{
    volatile msvc6::CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, MSVC_TYPE_IOS_FAILURE)) {
        ReadMapObjects(mgr, in, flag);
        CatchType_End(frame);
        return true;
    }
    return false;
}

}

/* 0x475A50 (thiscall, one stack argument: the chunk file; ret 4) */
void CMapObjectMgr::Load(io::CMapFile &file)
{
    S4R_Trace("CMapObjectMgr load");
    /* the flag of the original: the top byte of the file pointer, read from its argument slot at [ebp+0x0B] */
    const uint8_t flag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&file) >> 24);

    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(kMapObjectsChunkId, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    /* the text: its first byte is the flag (the original stores it before _Tidy(false)), then the chunk's C string */
    msvc6::MsvcString text;
    text.allocator = flag;
    msvc6::StringOps<char>::Tidy(&text, false);
    msvc6::UnwindGuard freeText([&] { text.Free(); });
    const char *chunkText = reinterpret_cast<const char *>(data);
    text.Assign(chunkText, static_cast<unsigned>(__builtin_strlen(chunkText)));

    io::stream::CIStringStream in;
    const uint32_t oldMask = in.Construct(text);
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });
    if (!TryReadMapObjects(*this, in.Stream(), flag))
        S4R_Trace("output defect");
    in.RestoreMask(oldMask);
}

}

/* 0x475A50 (ret 4) */
void CC_THISCALL S4R_CMapObjectMgr_Load(game::simulation::CMapObjectMgr *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
