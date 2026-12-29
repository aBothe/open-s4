/**
 * @file CStatisticArchive.cpp
 * @brief CStatisticArchive (namespace game::statistics)
 * @details
 *   CStatisticArchive (global at 0x79F3C8, `Instance()`): constructor 0x4BA960, vtable-only constructor 0x4BAA10, Load 0x4BAA20, Save 0x4BAAE0. The atexit stub 0x4BA950 stays original and reaches 0x4BAA10. Read in full.
 */

/* game/statistics/CStatisticArchive.cpp - CStatisticArchive: the constructor (0x4BA960), the vtable-only constructor (0x4BAA10),
 * Load (0x4BAA20, slot 0) and Save (0x4BAAE0, slot 1). The stream is used through the slot layout of CMemStream (io/stream;
 * what the callers pass was not checked):
 * slot 0 reads bytes (stdcall: stream, buf, count), slot 3 reads a dword that must equal the expected value (stdcall:
 * stream, expected), slot 4 writes bytes (stdcall: stream, buf, count) and slot 6 writes a dword (stdcall: stream, value). */
#include "s4.h"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/IEventEngine.hpp"

#include "io/stream/CMemStream.hpp"

static_assert(sizeof(game::statistics::CStatisticArchive) == sizeof game::statistics::CStatisticArchive::s_storage,
              "CStatisticArchive storage");

#define STREAM_READ(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->Read((buf), (count)))
#define STREAM_READ_EXPECT(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDwordExpect((value)))
#define STREAM_WRITE(stream, buf, count) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteBytes((buf), (count)))
#define STREAM_WRITE_TAG(stream, tag) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteTag((tag)))

namespace game::statistics {

/* 0x4BA960 (thiscall, no argument; returns this): placement-new of the object at this */
CStatisticArchive *CStatisticArchive::Init()
{
    ::new (static_cast<void *>(this)) CStatisticArchive();
    return this;
}

/* the header values and the three big tables zeroed (rep stosd of 0x1B90 dwords each); the header values are in the order
   of the constructor's stores. The vptr is stored by the compiler. */
CStatisticArchive::CStatisticArchive()
{
    tail04 = 0;
    tail10 = 0;
    head10 = 0x10;
    head0C = -1;
    head14 = 0xF;
    head08 = 0;
    head18 = 0;
    __builtin_memset(tableA, 0, sizeof tableA);
    head24 = 0x10;
    head20 = -1;
    head28 = 0x3C;
    head1C = 3;
    head2C = 0;
    __builtin_memset(tableB, 0, sizeof tableB);
    head38 = 0x10;
    head34 = -1;
    head3C = 0xF0;
    head30 = 0xF;
    head40 = 0;
    __builtin_memset(tableC, 0, sizeof tableC);
    head04 = 0xA;
}

/* 0x4BAA10 (thiscall, ret 0): the exit path's call. The vptr is already the class's own (the constructor stored it), and the
   class has no destructor, so nothing is left to do. */
void CStatisticArchive::SetVtableOnly()
{
}

/* 0x4BAA20 (slot 0): the tag, then a flag; with the flag 1 five dwords (read and not checked), the three big tables
   and the last block */
void CStatisticArchive::Load(void *stream)
{
    STREAM_READ_EXPECT(stream, CSTATISTICARCHIVE_TAG);
    uint32_t flag = 0;
    STREAM_READ(stream, &flag, 4);
    if (flag != 1)
        return;
    /* bug of the original kept: the five dwords are read and not checked (Save writes 9, 0x31, 0x10, 0x10, 0x10) */
    for (int i = 0; i < 5; i++) {
        uint32_t discarded;
        STREAM_READ(stream, &discarded, 4);
    }
    STREAM_READ(stream, tableA, CSTATISTICARCHIVE_BLOCK);
    STREAM_READ(stream, tableB, CSTATISTICARCHIVE_BLOCK);
    STREAM_READ(stream, tableC, CSTATISTICARCHIVE_BLOCK);
    STREAM_READ(stream, &tail04, 0xC4);
}

/* 0x4BAAE0 (slot 1): the tag, the flag 1, then the five dwords 9, 0x31, 0x10, 0x10, 0x10 (the constants of the
   original), then the same blocks as Load */
void CStatisticArchive::Save(void *stream)
{
    static const uint32_t kFiveDwords[5] = { 9, 0x31, 0x10, 0x10, 0x10 };
    STREAM_WRITE_TAG(stream, CSTATISTICARCHIVE_TAG);
    uint32_t flag = 1;
    STREAM_WRITE(stream, &flag, 4);
    for (int i = 0; i < 5; i++)
        STREAM_WRITE(stream, &kFiveDwords[i], 4);
    STREAM_WRITE(stream, tableA, CSTATISTICARCHIVE_BLOCK);
    STREAM_WRITE(stream, tableB, CSTATISTICARCHIVE_BLOCK);
    STREAM_WRITE(stream, tableC, CSTATISTICARCHIVE_BLOCK);
    STREAM_WRITE(stream, &tail04, 0xC4);
}

/* The row of a series in each table: 16 dwords (0x40 bytes). A player has 49 series, so one player's part is 784 dwords. */
static constexpr uint32_t kSeriesBytes = 0x40u;
static constexpr uint32_t kDwordsPerPlayer = 784u;

/* the three tables of the per-player updates: the value goes to [player][series][sample] in tableA (sample head0C), tableB
   (head20) and tableC (head34), in that order; the sample is a dword index (the original's [reg*4 + disp] stores) */
uint32_t CStatisticArchive::StoreSeries(uint32_t value, uint32_t player, uint32_t series)
{
    const uint32_t row = series * kSeriesBytes;
    const int32_t playerBase = static_cast<int32_t>(player * kDwordsPerPlayer);
    reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(tableA) + row)[head0C + playerBase] = value;
    reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(tableB) + row)[head20 + playerBase] = value;
    reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(tableC) + row)[head34 + playerBase] = value;
    return value;
}

/* 0x4BAD30 (thiscall, one stack argument; ret 4): series 0. The value is CStatistic::PlayerStrengthBaseAfterLand (0x4B9B40). */
uint32_t CStatisticArchive::ArchiveStrengthBase(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerStrengthBaseAfterLand(player);
    return StoreSeries(value, player, 0);
}

/* 0x4BAD80 (thiscall, ret 4): series 2 */
uint32_t CStatisticArchive::ArchiveSettlerEventsClass0(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerSettlerEventsClass0(player);
    return StoreSeries(value, player, 2);
}

/* 0x4BADD0 (thiscall, ret 4): series 1 */
uint32_t CStatisticArchive::ArchivePlayerWordBC8(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerWordBC8(player);
    return StoreSeries(value, player, 1);
}

/* 0x4BAE20 (thiscall, ret 4): series 3 */
uint32_t CStatisticArchive::ArchiveSettlerEventsOther(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerSettlerEventsOther(player);
    return StoreSeries(value, player, 3);
}

/* 0x4BAE70 (thiscall, ret 4): series 4 */
uint32_t CStatisticArchive::ArchiveKind1ByAttackerTotal(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerKind1ByAttackerTotal(player);
    return StoreSeries(value, player, 4);
}

/* 0x4BAEC0 (thiscall, ret 4): series 5 */
uint32_t CStatisticArchive::ArchiveKind1ByOwnerTotal(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerKind1ByOwnerTotal(player);
    return StoreSeries(value, player, 5);
}

/* 0x4BAF10 (thiscall, ret 4): series 6 */
uint32_t CStatisticArchive::ArchivePlayerWordE40(uint32_t player)
{
    const uint32_t value = game::statistics::CStatistic::Instance().PlayerWordE40(player);
    return StoreSeries(value, player, 6);
}

/* 0x4BABC0 (thiscall, no arguments; ret 0): Tick. Read in full. The original has an EH frame (fs:[0], the CRT handler 0x5B6BA9)
   whose only local is an engine::CEvn_Event: it has no destructor, so the normal path has nothing to clean up and the frame is not
   reproduced. The event's extra word is the first dword of the engine's child (+0x18), as the CEvn_Event constructor computes it.
   The original calls SendAMessage without a null check on the engine; this port does the same (bug of the original kept). */
void CStatisticArchive::Tick()
{
    /* the first counter pair: head18 counts up to head08; on a wrap head0C counts up to head10 */
    if (++head18 >= head08) {
        head18 = 0;
        const int32_t next0C = head0C + 1;
        head0C = next0C;
        if (next0C >= head10) {
            head0C = 0;
        }
    }

    /* the second pair: head2C counts up to head1C and head20 advances when it wraps or while head20 is -1 */
    const int32_t next2C = ++head2C;
    if (next2C >= head1C || head20 == -1) {
        head2C = 0;
        const int32_t next20 = head20 + 1;
        head20 = next20;
        if (next20 >= head24) {
            head20 = 0;
        }
    }

    /* the third pair: head40 counts up to head30 and head34 advances when it wraps or while head34 is -1 */
    const int32_t next40 = ++head40;
    if (next40 >= head30 || head34 == -1) {
        head40 = 0;
        const int32_t next34 = head34 + 1;
        head34 = next34;
        if (next34 >= head38) {
            head34 = 0;
        }
    }

    /* the per-player updates; the player count is read again after each round, as the original does */
    for (int32_t player = 1; player <= game::CPlayerManager::NumPlayers(); ++player) {
        const uint32_t p = static_cast<uint32_t>(player);
        ArchiveStrengthBase(p);
        ArchiveSettlerEventsClass0(p);
        ArchivePlayerWordBC8(p);
        ArchiveSettlerEventsOther(p);
        ArchiveKind1ByAttackerTotal(p);
        ArchiveKind1ByOwnerTotal(p);
        ArchivePlayerWordE40(p);
        ArchiveKindCounts(p);
    }

    /* head04 goes up by 10; above 100 it becomes 0 (signed compare) */
    head04 += 10;
    if (head04 > 100) {
        head04 = 0;
    }

    engine::CEvn_Event ev(engine::EvnEventType::kStatisticsUpdate, 0u, 0u);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

} /* namespace game::statistics */

/* 0x4BABC0 (thiscall, ret 0): thunk to CStatisticArchive::Tick */
void CC_THISCALL S4R_CStatisticArchive_Tick(game::statistics::CStatisticArchive *self)
{
    self->Tick();
    /* not a tail call: keeps the ret 0 of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4BA960 */
game::statistics::CStatisticArchive *CC_THISCALL S4R_CStatisticArchive_Init(game::statistics::CStatisticArchive *self)
{
    return self->Init();
}

/* 0x4BAA10 */
void CC_THISCALL S4R_CStatisticArchive_SetVtableOnly(game::statistics::CStatisticArchive *self)
{
    self->SetVtableOnly();
}

/* 0x4BAD30 .. 0x4BAF10 (thiscall, one stack argument; ret 4): thunks to the per-player updates, eax = the value */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveStrengthBase(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchiveStrengthBase(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveSettlerEventsClass0(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchiveSettlerEventsClass0(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchivePlayerWordBC8(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchivePlayerWordBC8(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveSettlerEventsOther(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchiveSettlerEventsOther(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveKind1ByAttackerTotal(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchiveKind1ByAttackerTotal(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveKind1ByOwnerTotal(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchiveKind1ByOwnerTotal(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchivePlayerWordE40(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t result = self->ArchivePlayerWordE40(player);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BAA20 (slot 0) */
void CC_STDCALL S4R_CStatisticArchive_Load(game::statistics::CStatisticArchive *self, void *stream)
{
    self->game::statistics::CStatisticArchive::Load(stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4BAAE0 (slot 1) */
void CC_STDCALL S4R_CStatisticArchive_Save(game::statistics::CStatisticArchive *self, void *stream)
{
    self->game::statistics::CStatisticArchive::Save(stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::statistics {

namespace {

/* the kind of 0x4B8F00 and the series it is stored in, in the order of the calls of 0x4BAF60 */
struct KindSeries {
    uint8_t kind;
    uint8_t series;
};
constexpr KindSeries kKindSeries[] = {
    {0x01, 7},  {0x02, 8},  {0x03, 9},  {0x04, 10}, {0x26, 44}, {0x05, 11}, {0x06, 12}, {0x07, 13}, {0x08, 14}, {0x09, 15},
    {0x0A, 16}, {0x28, 45}, {0x0B, 17}, {0x0C, 18}, {0x0D, 19}, {0x0E, 20}, {0x0F, 21}, {0x27, 46}, {0x10, 22}, {0x11, 23},
    {0x12, 24}, {0x13, 25}, {0x14, 26}, {0x15, 27}, {0x16, 28}, {0x17, 29}, {0x18, 30}, {0x19, 31}, {0x1A, 32}, {0x1B, 33},
    {0x1C, 34}, {0x1D, 35}, {0x1E, 36}, {0x1F, 37}, {0x20, 38}, {0x21, 39}, {0x2A, 47}, {0x29, 48}, {0x22, 40}, {0x23, 41},
    {0x24, 42}, {0x25, 43},
};

}

/* 0x4BAF60 (thiscall, one stack argument; ret 4). The statistics object is the one at 0x795938. */
uint32_t CStatisticArchive::ArchiveKindCounts(uint32_t player)
{
    uint32_t value = 0;
    for (const KindSeries &entry : kKindSeries)
        value = StoreSeries(CStatistic::Instance().KindCount(player, entry.kind), player, entry.series);
    return value;
}

} /* namespace game::statistics */

uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveKindCounts(game::statistics::CStatisticArchive *self, uint32_t player)
{
    const uint32_t value = self->ArchiveKindCounts(player);
    S4R_NO_TAIL_JUMP();
    return value;
}
