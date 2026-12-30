/* game/statistics/CStatisticArchive.hpp - CStatisticArchive (RTTI name CStatisticArchive): the archive of the statistics of the game, one
 * object at 0x79F3C8 in the exe (a global; the byte scan finds the address at 0x4B293D, 0x4E5A49 and 0x4E61CC, not checked as code).
 * Its constructor (0x4BA960) fills three tables of 0x1B90 dwords (0x6E40 bytes each) with zeros and sets the small
 * header values below; the virtual slots are Load (slot 0, 0x4BAA20) and Save (slot 1, 0x4BAAE0), both stdcall with the object
 * and the stream as two arguments (ret 8). The archive is written as a flag (1 = data follows), five dwords (Save
 * writes 9, 0x31, 0x10, 0x10, 0x10; Load reads them and does not check them) and four blocks: 0x6E40 bytes at +0x44,
 * 0x6E40 at +0x6E84, 0x6E40 at +0xDCC4 and 0xC4 at +0x14B04. Load reads the blocks only when the flag is 1.
 * The header values are named by their place in the constructor (their meaning is not known).
 * Namespace game::simulation, next to CStatistic (the statistics that it archives). */
#ifndef S4R_CSTATISTICARCHIVE_HPP
#define S4R_CSTATISTICARCHIVE_HPP

#include "msvc6.h"

namespace game::statistics {

#define CSTATISTICARCHIVE_TAG    0x2D6ECC9Bu  /* the tag dword before the archive (Load checks it, Save writes it) */
#define CSTATISTICARCHIVE_BLOCK  0x6E40u      /* the size of the three big tables */

class CStatisticArchive {
public:
    static CStatisticArchive &Instance() { return *reinterpret_cast<CStatisticArchive *>(s_storage); }
    /* 0x79F3C8 in the exe: the rebuild's own storage, constructed by the start-up code through Init() */
    alignas(8) static uint8_t s_storage[0x14BC8];

    /* the constructor is the body of 0x4BA960 (the header values and the zeroed tables) */
    CStatisticArchive();
    /* vtable slot 0, 0x4BAA20 (stdcall, the object and the stream as two stack arguments; ret 8) */
    virtual void __attribute__((stdcall)) Load(void *stream);
    /* vtable slot 1, 0x4BAAE0 (stdcall, the same arguments; ret 8) */
    virtual void __attribute__((stdcall)) Save(void *stream);

    int32_t     head04;      /* +0x04: 0xA (the constructor) */
    int32_t     head08;      /* +0x08: 0 */
    int32_t     head0C;      /* +0x0C: -1 */
    int32_t     head10;      /* +0x10: 0x10 */
    int32_t     head14;      /* +0x14: 0xF */
    int32_t     head18;      /* +0x18: 0 */
    int32_t     head1C;      /* +0x1C: 3 */
    int32_t     head20;      /* +0x20: -1 */
    int32_t     head24;      /* +0x24: 0x10 */
    int32_t     head28;      /* +0x28: 0x3C */
    int32_t     head2C;      /* +0x2C: 0 */
    int32_t     head30;      /* +0x30: 0xF */
    int32_t     head34;      /* +0x34: -1 */
    int32_t     head38;      /* +0x38: 0x10 */
    int32_t     head3C;      /* +0x3C: 0xF0 */
    int32_t     head40;      /* +0x40: 0 */
    int32_t     tableA[9][49][16]; /* +0x44: [player][series][sample], 0x6E40 bytes (zeroed by the constructor, saved by Save) */
    int32_t     tableB[9][49][16]; /* +0x6E84: the second big table */
    int32_t     tableC[9][49][16]; /* +0xDCC4: the third big table */
    int32_t     tail04;      /* +0x14B04: the last block (0xC4 bytes, +0x14B04..+0x14BC8); zeroed by the constructor */
    uint8_t     tailPad08[8]; /* +0x14B08: inside the last block */
    int32_t     tail10;      /* +0x14B10: zeroed by the constructor; inside the last block */
    uint8_t     tailEnd[0xB4]; /* +0x14B14: the rest of the last block */

    /* 0x4BA960 (thiscall, no argument, returns this): placement-new of the object at this (the start-up code's call) */
    CStatisticArchive *Init();

    /* 0x4BAA10 (thiscall, no argument, ret 0): the exit path's call (0x4BA950). The vptr is the class's own from the constructor,
       and the class has no destructor, so there is nothing left to do. */
    void SetVtableOnly();

    /* 0x4BABC0 (thiscall, no arguments; ret 0): Tick, called by CLogic every 0x348 ticks and at the start. Three counter pairs
       advance: head18 (wraps at head08, then head0C counts up to head10) and head2C with head20 (head2C wraps at head1C or while
       head20 is -1; head20 counts up to head24), and head40 with head34 (the same with head30 and head38). Then the per-player
       updates 0x4BAD30, 0x4BAD80, 0x4BADD0, 0x4BAE20, 0x4BAE70, 0x4BAEC0, 0x4BAF10 and 0x4BAF60 run for players 1..NumPlayers (not
       one stack argument each; the members below).
       head04 goes up by 10 and becomes 0 above 100. Then event 0x277 goes to the engine.
       The counter names are guesses. */
    void Tick();

    /* The per-player updates of Tick. Each takes the player (thiscall, one stack argument; ret 4), gets one value of the statistics
       object (CStatistic::Instance()) for that player, stores it with StoreSeries and returns it (the eax the original leaves). */

    /* 0x4BAD30: series 0; the value from 0x4B9B40 (CStatistic::PlayerStrengthBaseAfterLand): it calls 0x4BA0B0 first, then reads the dword at +0xBA0 of the
       player's block (stride 0x1128); the same field as CStatistic::PlayerStrengthBase (0x4B9B00), which does not call 0x4BA0B0 */
    uint32_t ArchiveStrengthBase(uint32_t player);
    /* 0x4BAD80: series 2; CStatistic::PlayerSettlerEventsClass0 (0x4B9240) */
    uint32_t ArchiveSettlerEventsClass0(uint32_t player);
    /* 0x4BADD0: series 1; CStatistic::PlayerWordBC8 (0x4B9BB0) */
    uint32_t ArchivePlayerWordBC8(uint32_t player);
    /* 0x4BAE20: series 3; CStatistic::PlayerSettlerEventsOther (0x4B92A0) */
    uint32_t ArchiveSettlerEventsOther(uint32_t player);
    /* 0x4BAE70: series 4; CStatistic::PlayerKind1ByAttackerTotal (0x4B98A0) */
    uint32_t ArchiveKind1ByAttackerTotal(uint32_t player);
    /* 0x4BAEC0: series 5; CStatistic::PlayerKind1ByOwnerTotal (0x4B9940) */
    uint32_t ArchiveKind1ByOwnerTotal(uint32_t player);
    /* 0x4BAF10: series 6; CStatistic::PlayerWordE40 (0x4B9980) */
    uint32_t ArchivePlayerWordE40(uint32_t player);

    /* 0x4BAF60: series 7 to 48; CStatistic::KindCount of 42 kinds, each stored as StoreSeries does. Returns the last value. */
    uint32_t ArchiveKindCounts(uint32_t player);

    /* Stores the value for the player in the three tables: tableA, tableB and tableC, each at [player][series][sample], where the
       sample is head0C (tableA), head20 (tableB) or head34 (tableC) and a series is 16 dwords. Returns the value. */
    uint32_t StoreSeries(uint32_t value, uint32_t player, uint32_t series);
};

alignas(8) inline uint8_t CStatisticArchive::s_storage[0x14BC8];

static_assert(sizeof(CStatisticArchive) == 0x14BC8, "CStatisticArchive size: Save writes 0xC4 bytes from tail04");
static_assert(offsetof(CStatisticArchive, head04) == 0x04, "CStatisticArchive::head04 (the vptr is at +0)");
static_assert(offsetof(CStatisticArchive, head40) == 0x40, "CStatisticArchive::head40");
static_assert(offsetof(CStatisticArchive, tableA) == 0x44, "CStatisticArchive::tableA");
static_assert(offsetof(CStatisticArchive, tableB) == 0x6E84, "CStatisticArchive::tableB");
static_assert(offsetof(CStatisticArchive, tableC) == 0xDCC4, "CStatisticArchive::tableC");
static_assert(offsetof(CStatisticArchive, tail04) == 0x14B04, "CStatisticArchive::tail04");
static_assert(offsetof(CStatisticArchive, tail10) == 0x14B10, "CStatisticArchive::tail10");

} /* namespace game::statistics */

/* hook entry points (CStatisticArchive.cpp) */
game::statistics::CStatisticArchive *CC_THISCALL S4R_CStatisticArchive_Init(game::statistics::CStatisticArchive *self); /* 0x4BA960 */
void CC_THISCALL S4R_CStatisticArchive_SetVtableOnly(game::statistics::CStatisticArchive *self);                       /* 0x4BAA10 */
void CC_STDCALL S4R_CStatisticArchive_Load(game::statistics::CStatisticArchive *self, void *stream);                    /* 0x4BAA20 */
void CC_STDCALL S4R_CStatisticArchive_Save(game::statistics::CStatisticArchive *self, void *stream);                    /* 0x4BAAE0 */
void CC_THISCALL S4R_CStatisticArchive_Tick(game::statistics::CStatisticArchive *self);                                /* 0x4BABC0 (ret 0) */
/* the per-player updates of Tick (thiscall, one stack argument; ret 4; eax = the value) */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveStrengthBase(game::statistics::CStatisticArchive *self, uint32_t player);        /* 0x4BAD30 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveSettlerEventsClass0(game::statistics::CStatisticArchive *self, uint32_t player); /* 0x4BAD80 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchivePlayerWordBC8(game::statistics::CStatisticArchive *self, uint32_t player);      /* 0x4BADD0 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveSettlerEventsOther(game::statistics::CStatisticArchive *self, uint32_t player);  /* 0x4BAE20 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveKind1ByAttackerTotal(game::statistics::CStatisticArchive *self, uint32_t player); /* 0x4BAE70 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveKind1ByOwnerTotal(game::statistics::CStatisticArchive *self, uint32_t player);    /* 0x4BAEC0 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchivePlayerWordE40(game::statistics::CStatisticArchive *self, uint32_t player);       /* 0x4BAF10 */
uint32_t CC_THISCALL S4R_CStatisticArchive_ArchiveKindCounts(game::statistics::CStatisticArchive *self, uint32_t player);          /* 0x4BAF60 */

#endif
