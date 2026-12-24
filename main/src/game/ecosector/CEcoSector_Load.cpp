/*
 * CEcoSector_Load.cpp - the constructor of CEcoSector from a stream (0x498070, thiscall, the stream; ret 4), the mirror of
 * Save (0x499C30). Three record versions are accepted: 5, 6 (adds byte384) and 7 (adds the four dwords at +0x3B8). v1A8,
 * v1B8 and v1C8 are not part of the record.
 *
 * The original has one branch per version. Versions 5 and 6 expand in line what version 7 calls: the table loads (0x49EA40,
 * 0x49EB00), the deque push (0x479240) and the load of a word vector (0x49EBD0). Here all versions call them.
 * The three loaders are rebuilt at the end of this file.
 */
#include "UnwindGuard.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "msvc6_deque.h"
#include "msvc6_heap.h"
#include "msvc6_runtime.hpp"
#include "msvc6_stream.h"
#include "msvc6_vector.h"

namespace game::ecosector {
namespace {

/* original callees: STL instances and the sub-object that is not rebuilt */
using SupplyPriorityLoadFn    = void *(CC_THISCALL *)(void *self, msvc6::IStream *stream);
using SupplyPriorityDestroyFn = void(CC_THISCALL *)(void *self);
using QueuePushFn             = void(CC_THISCALL *)(msvc6::DequeRecord<uint16_t> *self, const uint32_t *value);
using InsertVectorFn          = void *(CC_THISCALL *)(EcoVector *self, uint32_t pos, const msvc6::Vector<uint16_t> *value);
using InsertByteFn            = void *(CC_THISCALL *)(EcoVector *self, uint32_t pos, const uint8_t *value);

const auto kLoadSupplyPriority    = reinterpret_cast<SupplyPriorityLoadFn>(0x004882D0);    /* ret 4 */
const auto kDestroySupplyPriority = reinterpret_cast<SupplyPriorityDestroyFn>(0x00497DA0); /* ret 0 */
const auto kQueuePush             = reinterpret_cast<QueuePushFn>(0x00479240);             /* ret 4 */
const auto kInsertVector          = reinterpret_cast<InsertVectorFn>(0x0049E570);          /* ret 8 */
const auto kInsertByte            = reinterpret_cast<InsertByteFn>(0x0049E2F0);            /* ret 8 */

/* a byte field is stored as a short; value is the one short slot of the original's frame, kept when a read fails */
uint8_t ReadByteField(msvc6::IStream &stream, int16_t &value)
{
    stream >> (&value);
    return static_cast<uint8_t>(value);
}

/* a byte vector: a short count (its low byte counts), then one short per byte, appended at the end */
void ReadByteVector(msvc6::IStream &stream, EcoVector &vector, int16_t &count, int16_t &value)
{
    stream >> (&count);
    for (int32_t i = count & 0xFF; i > 0; --i) {
        const uint8_t byte = ReadByteField(stream, value);
        kInsertByte(&vector, vector.end, &byte);
    }
}

void InitVector(EcoVector &vector, uint8_t tag)
{
    vector.tag      = tag;
    vector.begin    = 0;
    vector.end      = 0;
    vector.capacity = 0;
}

} // namespace

CEcoSector *CEcoSector::ConstructForLoad(msvc6::IStream &stream)
{
    const uint8_t allocByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&stream));

    vtbl = reinterpret_cast<void *>(0x005C2224); /* CPersistence */
    InitVector(v188, allocByte);
    InitVector(v198, allocByte);
    InitVector(v1A8, allocByte);
    InitVector(v1B8, allocByte);
    InitVector(v1C8, allocByte);
    msvc6::UnwindGuard listsGuard([this] { /* states 4 to 0 */
        v1C8.ReleaseStorage(); /* 0x49E2C0 */
        v1B8.ReleaseStorage(); /* 0x49E290 */
        v1A8.ReleaseStorage(); /* 0x49E260 */
        ReleaseV198Entries(v198);
        v188.DestroyQueueRecords();
    });
    kLoadSupplyPriority(&supplyPriority, &stream);
    msvc6::UnwindGuard supplyGuard([this] { kDestroySupplyPriority(&supplyPriority); });
    S4R_CGoodTransportPriority_Read(&transportPriority, &stream);
    InitVector(v364, allocByte);
    InitVector(v374, allocByte);
    InitVector(v388, allocByte);
    InitVector(v398, allocByte);
    InitVector(v3A8, allocByte);
    msvc6::UnwindGuard bytesGuard([this] { /* states 10 to 6 */
        v3A8.ReleaseStorage();
        v398.ReleaseStorage();
        v388.ReleaseStorage();
        v374.ReleaseStorage();
        v364.ReleaseStorage();
    });
    vtbl = reinterpret_cast<void *>(0x005D6BBC); /* CEcoSector */

    int32_t unused = 0;
    stream >> (&unused);
    /* the version goes into the argument slot, which still holds the stream pointer */
    uint32_t version = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&stream));
    stream >> (&version);
    if (version != 5 && version != 6 && version != 7)
        game::persistence::ThrowInvalidEntityVersion();

    int16_t value = 0; /* the frame's short slot */
    stream >> (&field0C);
    stream >> (&field04);
    owner  = ReadByteField(stream, value);
    byte13 = ReadByteField(stream, value);
    byte14 = ReadByteField(stream, value);
    byte15 = static_cast<int8_t>(ReadByteField(stream, value));
    byte16 = static_cast<int8_t>(ReadByteField(stream, value));
    stream >> (&word18);
    stream >> (&word1A);
    byte1C = ReadByteField(stream, value);
    byte1D = ReadByteField(stream, value);
    byte1E = ReadByteField(stream, value);
    stream >> (&word20);
    stream >> (&word22);
    /* the record holds a cell index here: word10 is the eco sector of that cell's tile */
    stream >> (&field08);
    if (field08 >= 0)
        word10 = map::TileRecord::At(map::Landscape::Get().TileIds()[field08]).EcoSector();
    else
        word10 = 0;
    field08 = -1;

    LoadWordTable(stream, words24, sizeof(words24));
    LoadWordTable(stream, slotHead, sizeof(slotHead));
    LoadWordTable(stream, words130, sizeof(words130));

    /* v188 gets its 43 queues, copies of an empty one. The tag byte of the temporaries is the low byte of the version */
    {
        msvc6::DequeRecord<uint16_t> empty;
        empty.pad00 = static_cast<uint8_t>(version);
        empty.begin.Clear();
        empty.end.Clear();
        empty.map     = nullptr;
        empty.mapSize = 0;
        empty.count   = 0;
        msvc6::UnwindGuard emptyGuard([&empty] { S4R_DequeRecordDrain(&empty); });
        const uint32_t size = static_cast<uint32_t>(v188.Count48());
        if (size < 43)
            v188.InsertQueues(v188.end, 43 - static_cast<uint32_t>(v188.Count48()), &empty);
        else if (static_cast<uint32_t>(v188.Count48()) > 43)
            v188.EraseQueues(v188.begin + 43 * sizeof(msvc6::DequeRecord<uint16_t>), v188.end);
        emptyGuard.Dismiss();
        while (empty.count != 0)
            S4R_DequePopFront(&empty);
    }

    for (uint32_t kind = 0; kind < 43; ++kind) {
        int32_t count = 0;
        stream >> (&count);
        for (int32_t i = 0; i < count; ++i) {
            uint32_t id = 0;
            stream >> (reinterpret_cast<int32_t *>(&id));
            const uint32_t pushed = id; /* the push stores the low word */
            kQueuePush(reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(v188.begin) + kind, &pushed);
        }
    }

    LoadWordTable(stream, words1D8, sizeof(words1D8));
    LoadByteTable(stream, bytes2A4, sizeof(bytes2A4));
    LoadByteTable(stream, bytes2A9, 2); /* two of the three bytes */

    int32_t lists = 0;
    stream >> (&lists);
    for (int32_t i = 0; i < lists; ++i) {
        const uint8_t tag = static_cast<uint8_t>(version);
        msvc6::Vector<uint16_t> words;
        words.Construct(&tag);
        msvc6::UnwindGuard wordsGuard([&words] { msvc6::OperatorDelete(words.first); });
        LoadWordVector(stream, words);
        kInsertVector(&v198, v198.end, &words);
        /* the guard frees the temporary at the end of the pass, as the original does */
    }

    LoadWordTable(stream, stock, sizeof(stock));
    LoadWordTable(stream, words302, sizeof(words302));
    LoadByteTable(stream, bytes358, sizeof(bytes358));

    int16_t count = 0;
    ReadByteVector(stream, v388, count, value);
    ReadByteVector(stream, v398, count, value);
    ReadByteVector(stream, v3A8, count, value);
    if (version >= 6)
        byte384 = ReadByteField(stream, value);
    ReadByteVector(stream, v364, count, value);
    ReadByteVector(stream, v374, count, value);

    int32_t last = 0; /* read and not used */
    stream >> (&last);
    if (version == 7) {
        stream >> (&dwords3B8[0]);
        stream >> (&dwords3B8[1]);
        stream >> (&dwords3B8[2]);
        stream >> (&dwords3B8[3]);
    }

    if (word10 != 0)
        S4R_CEcoSectorManager_SetSlot(&CEcoSectorManager::Instance(), word10, this, 0);

    bytesGuard.Dismiss();
    supplyGuard.Dismiss();
    listsGuard.Dismiss();
    return this;
}

msvc6::IStream &CEcoSector::LoadWordTable(msvc6::IStream &stream, uint16_t *table, uint32_t bytes)
{
    const uint32_t capacity = bytes >> 1;
    uint32_t unused = 0;
    uint32_t count  = 0;
    stream >> (&unused);
    stream >> (&count);
    if (count > capacity) {
        /* all words go to a temporary block (not initialised), then the first capacity ones to the table */
        uint16_t *const words = static_cast<uint16_t *>(game_new(count * sizeof(uint16_t)));
        for (uint32_t i = 0; i < count; ++i)
            stream >> (&words[i]);
        for (uint32_t i = 0; i < capacity; ++i)
            table[i] = words[i];
        game_delete(words);
    } else {
        for (uint32_t i = 0; i < count; ++i)
            stream >> (&table[i]);
    }
    return stream;
}

msvc6::IStream &CEcoSector::LoadByteTable(msvc6::IStream &stream, int8_t *table, uint32_t bytes)
{
    uint32_t unused = 0;
    uint32_t count  = 0;
    stream >> (&unused);
    stream >> (&count);
    if (count > bytes) {
        int8_t *const values = static_cast<int8_t *>(game_new(count));
        /* the short slot is the stream's argument slot: its low word is kept when the first read fails */
        int16_t value = static_cast<int16_t>(reinterpret_cast<uintptr_t>(&stream));
        for (uint32_t i = 0; i < count; ++i) {
            stream >> (&value);
            values[i] = static_cast<int8_t>(value);
        }
        for (uint32_t i = 0; i < bytes; ++i)
            table[i] = values[i];
        game_delete(values);
    } else {
        /* here the short slot is the table's argument slot */
        int16_t value = static_cast<int16_t>(reinterpret_cast<uintptr_t>(table));
        for (uint32_t i = 0; i < count; ++i) {
            stream >> (&value);
            table[i] = static_cast<int8_t>(value);
        }
    }
    return stream;
}

msvc6::IStream &CEcoSector::LoadWordVector(msvc6::IStream &stream, msvc6::Vector<uint16_t> &words)
{
    int32_t count = 0;
    stream >> (&count);
    /* the word slot is the vector's argument slot: its low word is kept when the first read fails */
    uint16_t value = static_cast<uint16_t>(reinterpret_cast<uintptr_t>(&words));
    for (int32_t i = 0; i < count; ++i) {
        stream >> (&value);
        words.PushBack(value);
    }
    return stream;
}

} // namespace game::ecosector

game::ecosector::CEcoSector *CC_THISCALL S4R_CEcoSector_ConstructForLoad(game::ecosector::CEcoSector *self, msvc6::IStream *stream)
{
    game::ecosector::CEcoSector *const result = self->ConstructForLoad(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

msvc6::IStream *CC_CDECL S4R_CEcoSector_LoadWordTable(msvc6::IStream *stream, uint16_t *table, uint32_t bytes)
{
    msvc6::IStream &result = game::ecosector::CEcoSector::LoadWordTable(*stream, table, bytes);
    S4R_NO_TAIL_JUMP();
    return &result;
}

msvc6::IStream *CC_CDECL S4R_CEcoSector_LoadByteTable(msvc6::IStream *stream, int8_t *table, uint32_t bytes)
{
    msvc6::IStream &result = game::ecosector::CEcoSector::LoadByteTable(*stream, table, bytes);
    S4R_NO_TAIL_JUMP();
    return &result;
}

msvc6::IStream *CC_CDECL S4R_CEcoSector_LoadWordVector(msvc6::IStream *stream, msvc6::Vector<uint16_t> *words)
{
    msvc6::IStream &result = game::ecosector::CEcoSector::LoadWordVector(*stream, *words);
    S4R_NO_TAIL_JUMP();
    return &result;
}
