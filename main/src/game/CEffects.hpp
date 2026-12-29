/* game/CEffects.hpp - CEffects (RTTI CEffects, vtable 0x5D6F74; the table at 0x5D6F60 is the same class's second vtable).
   The object holds the effect table: 0x1000 entries of 60 bytes, a 64x64 grid of entry chains, 16 draw rings and the
   per-frame counters. Names are taken from the use in the code; a name marked "guess" has no caller that settles it yet. */
#ifndef S4R_CEFFECTS_HPP
#define S4R_CEFFECTS_HPP

#include "msvc6.h"

#include <stddef.h>
#include "WrapperTrace.hpp"

namespace io {
namespace stream {
class CMemStream;
}
}

namespace game {

class CEffects {
public:
    /* the draw handler of a kind: the dword at 0x650070 + 4 * kind */
    static uint32_t &DrawHandlerAt(uint32_t kind) { return GAME_VAR(uint32_t, 0x00650070u + 4u * kind); }
    /* the resource id of a job: the dword at 0x5D6E04 + 4 * job */
    static uint32_t &JobIdAt(uint32_t job) { return GAME_VAR(uint32_t, 0x005D6E04u + 4u * job); }

    /* One record of the effect table at 0x5D6E18 (28 bytes), indexed by the record argument of the fill at 0x4A22C0
       (Entry::FillFromRecord). The names of the float fields are guesses from their use in that fill. */
    struct Record {
        uint32_t resourceId;        /* +0x00 the resource id: its low byte is the entry's id; its frame count is the entry's */
        float targetYOffset;        /* +0x04 added to the target's screen y (guess) */
        float speedScale;           /* +0x08 scales the speed of the movement (guess) */
        float stepScale;            /* +0x0C scales the level of the movement into a count of ticks (guess) */
        float reach;                /* +0x10 the distance is reduced by twice this, and the step is this times 1/distance (guess) */
        uint32_t directionFunction; /* +0x14 the direction function, stdcall with two floats: DirectionCode (0x4A2070) or a stub (0x4A2060) */
        uint32_t kind;              /* +0x18 the kind of the entry; a value above 0xB becomes 1 */
    };
    static_assert(sizeof(Record) == 28, "CEffects::Record is 28 bytes");
    static Record &RecordAt(uint32_t index) { return *reinterpret_cast<Record *>(0x005D6E18u + 28u * index); }
    /* float constants of DirectionCode: K1 at 0x5D6F54, K2 = -K1 at 0x5D6F50, K3 = tan 22.5 degrees at 0x5D6F4C */
    static const float &DirectionK1() { static const float value = 0x1.561b820000000p-1f; /* 0.668178618 */ return value; }
    static const float &DirectionK2() { static const float value = -0x1.561b820000000p-1f; /* -0.668178618 */ return value; }
    static const float &DirectionK3() { static const float value = 0x1.a8279a0000000p-2f; /* 0.414213568 */ return value; }
    /* the flags set by PopRing (0x789C32 set to 1, 0x789C31 set to 0) and the x and y of the last drawn entry */
    /* what PopRing hands to the graphics engine (0x789968 in the original): the record the draw handlers write, then the
       words PopRing sets itself. The clears of the record reach over all of it. */
    struct PopOutput {
        uint8_t record[0x2C0];
        uint32_t x;
        uint32_t y;
        uint8_t unknown2C8;
        uint8_t flag31;
        uint8_t flag32;
        uint8_t unknown2CB[5];
    };
    static_assert(sizeof(PopOutput) == 0x2D0, "CEffects::PopOutput is 0x2D0 bytes");
    static PopOutput &Output() { static PopOutput output{}; return output; }
    static uint8_t &PopFlag32() { return Output().flag32; }
    static uint8_t &PopFlag31() { return Output().flag31; }
    static uint32_t &PopPosX() { return Output().x; }
    static uint32_t &PopPosY() { return Output().y; }
    /* The kinds of an entry (byte +0). The draw handler of a kind is the dword at 0x650070 + 4 * kind (the fill functions
       copy it into entry +0x34, and PopRing calls it). */
    static const uint8_t kKindFree = 0;         /* not in use; the entry is on the free list */
    static const uint8_t kKindUnfilled = 1;     /* set by LinkEntry on an entry that was never filled; handler 0x4A2150 */
    static const uint8_t kKindImage = 2;        /* a resource image (FillResource, flag 0); handler 0x4A2990 (FillImageFrame) */
    static const uint8_t kKindSettler = 3;      /* a settler animation (FillSettler); handler 0x4A2C10 */
    static const uint8_t kKindMove = 6;         /* a move from one point to another (FillMove); handler 0x4A29E0 */
    static const uint8_t kKindAnimal = 7;       /* an animal (Entry::Fill); handler 0x4A2A40 */
    static const uint8_t kKindFrame = 8;        /* a frame of a graphics object (FillFrame, SetTarget); counted per frame id */
    static const uint8_t kKindFlaggedImage = 9; /* a resource image with the flag set (FillResource); handler 0x4A2B50 */
    static const uint8_t kKindPartnered = 0xB;  /* an entry that refers to a partner entry (FillFromSource); handler 0x4A2D40 */

    /* the counts of the object */
    static const uint32_t kEntryCount = 0x1000;      /* entry indices 0..0xFFF; index 0 is never used */
    static const uint32_t kFrameCounterCount = 0x74; /* the frame counters (one per frame id below 0x74) */
    static const uint32_t kRingGroupCount = 16;      /* the draw rings; a position's group is its low 4 bits */
    static const uint32_t kRingSize = 0x40;          /* the entries of one ring group */
    static const uint32_t kCellsPerSide = 64;        /* the grid of cell heads: 64 x 64; a cell is 16 x 16 map units */

    /* One effect. 60 bytes (0x3C). A kind uses the fields in its own way; the comments name the kinds that store a use. */
    struct Entry {
        uint8_t kind;             /* +0x00 the kind (kKind*); 0 is free */
        uint8_t id;               /* +0x01 the resource id (kinds 2, 9), the animal (7), the frame id (8; the counter index), the
                                     job (3) or 0x15 for a move (6) */
        uint8_t soundId;          /* +0x02 the sound played when the effect starts (UpdateCells clears it after playing) */
        uint8_t spanOrLevel;      /* +0x03 the span of the interpolation (SampleEntry) and the threshold of SetTarget; SetTarget
                                     stores the level (1..0xFF) here */
        uint8_t directionCount;   /* +0x04 the number of directions: 0x10 (SetTarget, FillFrame), 6 (animal), 1 (image, move);
                                     FillFromSource copies it from the source; FillSettler stores the race here */
        uint8_t direction;        /* +0x05 the direction: SetTarget stores the direction code, Fill the animal's direction;
                                     SetEntryDirection takes it modulo directionCount; FillSettler stores a flag here */
        uint8_t frameCount;       /* +0x06 the number of frames of the resource (at least 1) */
        uint8_t frameTicks;       /* +0x07 the ticks in the current frame, kept modulo frameCount by SetTarget */
        int32_t startTick;        /* +0x08 the clock tick the effect starts at */
        int32_t lifetime;         /* +0x0C the ticks the effect lasts; 0x7FFFFFFF for an effect that does not end */
        int32_t x;                /* +0x10 the map position (x) */
        int32_t y;                /* +0x14 the map position (y) */
        int32_t targetX;          /* +0x18 the target map position (x) in SampleEntry and SetTarget; a screen offset (x) in
                                     the fills of images, settlers, animals and moves; the flag byte (its low byte) of a
                                     partnered entry (TakePartnerFlag) */
        int32_t targetY;          /* +0x1C the target map position (y); a screen offset (y) in the same fills */
        int32_t screenX;          /* +0x20 the screen offset of the current position (x; SetTarget); the float x of the move
                                     vector (FillMove); a pair value of a partnered entry (SetPartnerPair) */
        int32_t screenY;          /* +0x24 the screen offset of the current position (y); the float y of the move vector */
        int32_t targetScreenX;    /* +0x28 the screen offset of the target (x); the float x of the move vector's step */
        int32_t targetScreenY;    /* +0x2C the screen offset of the target (y); the float y of the move vector's step */
        int32_t partnerOrScale;   /* +0x30 the index of the partner entry (kind 0xB) or the scale in percent (kind 8, 100 by
                                     default; SetEntryScale clamps it to 10..500) */
        uint32_t drawHandler;     /* +0x34 the draw function of the kind (the table at 0x650070) */
        uint16_t prev;            /* +0x38 the previous entry of the cell chain or of the free list (0: none) */
        uint16_t next;            /* +0x3A the next entry of the cell chain or of the free list (0: none) */

        /* 0x4A2650 (thiscall, six stack arguments, ret 0x18): kind 7 (animal). The screen offsets of (x, y) are stored as floats
           in targetX and targetY; the frame count is the lifetime; the start tick is the clock's tick plus tickOffset. */
        void Fill(int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset);

        /* stores the screen offsets of the map position (mapX, mapY) as floats in targetX and targetY (the convention of the
           fills; the engine's ConvertMapPositionToWorldScreenOffsets, see the object at 0xA32A08) */
        void StoreScreenOffsets(int32_t mapX, int32_t mapY);

        /* the flag byte of a partnered entry (kind 0xB): the low byte of targetX (+0x18) */
        uint8_t &PartnerFlag() { return *reinterpret_cast<uint8_t *>(&targetX); }

        /* 0x4A2DB0 (thiscall, one stack argument, ret 4): copies the source's map position (+0x10; +0x14 plus 1 when below
           0x400). The direction is the source's direction modulo this directionCount when that is above 1. */
        void CopyFrom(const Entry *src);

        /* 0x4A2990 (fastcall: the entry in ecx, the output object in edx, one stack argument, ret 4; the draw handler of kind 2):
           the frame arg % frameCount of the resource id (+1) is drawn into the output object, and the output takes the
           entry's targetX and targetY. */
        void FillImageFrame(void *out, uint32_t arg) const;

        /* 0x4A2DF0 (thiscall, four stack arguments, ret 0x10): kind 0xB. The entry takes the resource id (+1), its frame count
           (at least 1), the source's start tick and lifetime, and the partner index (+0x30); directionCount is the source's
           when flag bit 0 is set, else 1. Then CopyFrom(src). */
        void FillFromSource(uint32_t id, uint32_t index, const Entry *src, uint32_t flag);

        /* 0x4A2160 (thiscall, seven stack arguments, ret 0x1C): kind 2 (flag 0) or kind 9 (flag set). The map position is
           (mapX, mapY); the frame count is GfxResourceFrames of the resource (at least 1); the lifetime is frameOverride when
           that is above 0, else the frame count; the start tick is the clock's tick plus tickOffset; targetX/targetY are the
           screen offsets of (mapX, mapY). */
        void FillResource(int32_t resource, uint8_t sound, int32_t mapX, int32_t mapY, int32_t tickOffset, int32_t frameOverride, uint8_t flag);

        /* 0x4A2210 (thiscall, six stack arguments, ret 0x18): kind 3 (settler). The record at 0x7D19B4 + 48 * record gives the
           race (directionCount) and a flag (direction). The frame count is GfxSettlerFrames of the race and of the job's id
           from 0x5D6E04 (at least 1), and the lifetime is that count. */
        void FillSettler(int32_t job, uint8_t sound, int32_t mapX, int32_t mapY, int32_t record, int32_t tickOffset);

        /* 0x4A24D0 (thiscall, three stack arguments, ret 0xC): kind 6 (move) from the packed point 'from' (x in the low word,
           y in the high word) to the packed point 'to'. targetX/targetY take the screen offsets of the start (y less 18);
           the vector of the move (screenX, screenY, and targetScreenX/Y as the step) is the step from the start towards the
           end point (less 48 and 90 in screen units), divided by t = (int)(0.2 * distance), or zeros when t is 0. The
           lifetime is t (1 when t is 0). The frame count is that of resource 0x15 (at least 1). */
        void FillMove(uint32_t from, uint32_t to, int32_t tickOffset);

        /* 0x4A22C0 (thiscall, six stack arguments, ret 0x18; eax result: the kind): the fill of the entry from record recordIndex
           (RecordAt). The from point (x in the low word, y in the high word) is placed on the screen and moved by (offsetX,
           offsetY); the to point is placed on the screen; the vector from the origin to it gives the direction (the record's
           function, with dx and dy as floats), the frame count (GfxResourceFrames of the record's resource) and the movement.
           The kind and draw handler come from the record; the start tick is the clock's tick plus tickOffset. Called by
           FillFreeHeadSpan through its address; the rebuilt FillFreeHeadSpan does not call it directly yet. */
        uint32_t FillFromRecord(uint32_t recordIndex, uint32_t fromPoint, uint32_t toPoint, int32_t tickOffset, int32_t offsetX, int32_t offsetY);

        /* 0x4A26D0 (thiscall, three stack arguments, ret 0xC): kind 8 (frame). The frame id (stored at +1) gives the frame count
           (at least 1). mapX and mapY are stored as the map position and as the target map position; the screen offsets of
           them fill screenX..targetScreenY; the scale is 0x64, the lifetime 0x7FFFFFFF, the handler is the table's entry 8. */
        void FillFrame(uint32_t frame, int32_t mapX, int32_t mapY);

        /* 0x4A27A0 (thiscall, three stack arguments, ret 0xC; eax result): steps a kind-8 entry towards a target. The elapsed
           ticks (the clock minus startTick, 0 before the start) are added to frameTicks, kept modulo frameCount. While the
           elapsed ticks are below spanOrLevel and above 0, the current position (x, y, screenX, screenY) moves towards the
           target by (target - current) * elapsed / spanOrLevel. At or past the span it takes the target. Then, when flag
           bit 0 is clear, the target is (x, y) with its screen offsets, and spanOrLevel becomes the scale (partnerOrScale)
           times the screen distance to the current position, shifted right by 9, clamped to 1..0xFF; directionCount is 0x10
           and direction the DirectionCode of the screen vector. When bit 0 is set, the target takes the current position,
           spanOrLevel is 1 and the result is the frame count. In both cases the start tick is the clock's tick, the lifetime
           0x7FFFFFFF, the kind 8, and the handler the table's entry 8. */
        int32_t SetTarget(int32_t mapX, int32_t mapY, uint32_t flag);

        /* 0x4A2070 (stdcall, two float arguments, ret 8; eax result): the direction code 0..15 of the vector (a, b). The
           constants are read from the image at 0x5D6F54, 0x5D6F50 and 0x5D6F4C (see DirectionCode in CEffects.cpp). */
        static uint32_t DirectionCode(float a, float b);
    };

    /* 0x4A3060 (thiscall, no arguments, ret 0): the destructor body of the secondary base. The this of the original is the
       secondary base (object + 8), not a CEffects at this, so it is static and takes the secondary. See CEffects.cpp. */
    static void DestroySecondaryBody(void *secondary);
    /* 0x4A3B40 (thiscall, one argument, ret 4; vtable slot 12 of the 0x5D6F60 table): the frame counter of frame id 'index'
       (the dword at +0x441B8 + 4 * index): the number of live kind-8 entries of that frame. */
    int32_t ReadFrameCount(int32_t index);

    /* 0x4A3D50 (thiscall, one argument, ret 4; vtable slot 18 of the 0x5D6F60 table): entryValues[index], the dword at
       +0x401B0 + 4 * index. One value per entry index; its owner is not known yet. */
    int32_t ReadEntryValue(int32_t index);

    /* 0x4A3D30 (thiscall, two arguments, ret 8; vtable slot 19): stores value as entryValues[index], the write side of
       ReadEntryValue. */
    void WriteEntryValue(int32_t index, int32_t value);

    /* 0x4A3CB0 (thiscall, one argument, ret 4; vtable slot 16): for an index 1..0xFFF whose entry is kind 8, the entry's
       direction (+5); otherwise 0. */
    uint8_t GetEntryDirection(int32_t index);

    /* 0x4A3C10 (thiscall, two arguments, ret 8; vtable slot 14): for an index 1..0xFFF whose entry is kind 8, stores value
       clamped to 10..500 as its scale (partnerOrScale). */
    void SetEntryScale(int32_t index, int32_t value);

    /* 0x4A3CE0 (thiscall, two arguments, ret 8; vtable slot 17): for an index 1..0xFFF whose entry is kind 8 with more than
       one direction, and for value >= 0, stores value % directionCount as its direction. */
    void SetEntryDirection(int32_t index, int32_t value);

    /* 0x4A3590 (thiscall, one argument, ret 4): links the entry at index into the chain of its cell (cell = (y >> 4) * 64 +
       (x >> 4), from the entry's x and y). An entry that is kind 0 gets kind 1 and the draw handler of kind 1 (0x650074).
       The entry becomes the head of its cell: prev 0, next the old head, and the old head's prev is this index. */
    void LinkEntry(int32_t index);

    /* 0x4A3600 (thiscall, one argument, ret 4): the inverse of LinkEntry: the entry leaves its cell chain (the cell word when
       it is the head) and its prev and next are cleared. */
    void UnlinkEntry(int32_t index);

    /* 0x4A3C60 (thiscall, four stack arguments, ret 0x10; eax result; the name is a guess): index 0 gives 0. Else UnlinkEntry,
       Entry::SetTarget of the entry with (targetX, targetY, flag), then LinkEntry. */
    int32_t RefillEntry(int32_t index, int32_t targetX, int32_t targetY, uint32_t flag);

    /* 0x4A3D60 (thiscall, three stack arguments, ret 0xC; eax result; the name is a guess): 0 for index 0 or >= 0x1000, and
       for a source entry of kind 0 or 0xB. Else the free-list head is unlinked, filled by Entry::FillFromSource (0x4A2DF0)
       from the source with (newId, index, flag), linked again, and the head is the result (0 when the list is empty). */
    int32_t FillFromFreeHead(uint32_t newId, uint32_t index, uint32_t flag);

    /* 0x4A3800 (thiscall, six stack arguments, ret 0x18; eax result; vtable slot 6; the name is a guess): with an empty free
       list the result is addedTicks (a guess from AddTicks below). Else the head is unlinked, filled by the original at 0x4A22C0
       (not rebuilt) with (fillArgument1..fillArgument6, not decoded: passed on unchanged), linked again, and the result is the
       head's lifetime plus addedTicks. */
    int32_t FillFreeHeadSpan(uint32_t fillArgument1, uint32_t fillArgument2, uint32_t fillArgument3, uint32_t addedTicks,
                             uint32_t fillArgument5, uint32_t fillArgument6);

    /* 0x4A3DE0 (thiscall, three stack arguments, ret 0xC; the name is a guess): for an index 1..0xFFF whose entry is kind 0xB,
       stores pairScreenX at screenX and pairScreenY at screenY (the pair of a partnered entry). */
    void SetPartnerPair(uint32_t index, int32_t pairScreenX, int32_t pairScreenY);

    /* 0x4A3E20 (thiscall, one stack argument, ret 4): for an index whose entry is kind 0xB and whose partner (partnerOrScale)
       is in 1..0xFFF with a kind other than 0 and 0xB, the entry is unlinked, refilled from the partner by Entry::CopyFrom
       (0x4A2DB0) and linked again. */
    void RefillFromPartner(uint32_t index);

    /* 0x4A3EA0 (thiscall, one stack argument, ret 4; the name is a guess): for an index whose entry is kind 0xB, returns 1
       when its flag byte (the low byte of targetX) was set and clears it; otherwise 0. */
    uint8_t TakePartnerFlag(uint32_t index);

    /* 0x4A3EE0 (thiscall, no arguments, ret; the name is a guess): walks (s * s + 31) / 32 cells of the grid from the cursor
       sweepCursor (x in the low word, y in the high word; s = map size >> 4). Each cell's chain is searched: an entry whose
       age (the object's tick minus startTick) is at or past its lifetime is unlinked and freed. The cursor is stored at the
       end as (y << 16) + x. */
    void SweepCellsFromCursor();

    /* 0x4A33B0 (the load; stdcall on the secondary base, see the thunk; ret 8; vtable 0x5D6F60 slot 2): zeroes the table from
       limits to the end of the cell heads, sets cursorPos and cursorRow to -1, then reads from the stream: the tag 0x93465693,
       the version 1, the entry count 0x1000, the entry size 0x3C, a dword that is not kept, the 0x2100 bytes of cellHead (with
       the 0x100 bytes after it) and the 0x3C000 bytes of the entries; the tag 0x56939346 ends it. Then sweepCursor and sweepTick
       are cleared, the frame counters and the draw record 0x789968 are cleared, and every entry from index 2 on takes its draw
       handler (a kind above 0xB becomes 1 first) and counts its frame. */
    void Load(io::stream::CMemStream &stream);

    /* 0x4A34A0 (the save; stdcall on the secondary base, see the thunk; ret 8; vtable 0x5D6F60 slot 3): when sweepTick is below
       the clock's tick, SweepEntries runs first. Then the stream gets the tag 0x93465693, the values 1, 0x1000, 0x3C and 0x3C000,
       the 0x2100 bytes of cellHead and the 0x3C000 bytes of the entries, and the tag 0x56939346. */
    void Save(io::stream::CMemStream &stream);

    /* 0x4A3690 (thiscall, no arguments, ret): the sweep of the entry table. sweepCursor becomes 0, sweepTick the tick, and the
       free-list head 0. Then indices 2..0xFFF: an entry of a non-zero kind whose age is below its lifetime is kept; the
       others are unlinked. Every entry is cleared and chained after the previous one (prev, next), which rebuilds the free
       list. */
    void SweepEntries();

    /* vtable slot 3 (0x4A33A0, thiscall, no arguments, ret 0): if the owned object at +0x08 is not null, calls its slot 0 (the
       scalar deleting destructor) with 1. */
    void ReleaseMember();

    /* 0x4A3540 (thiscall, one argument, ret 4): puts the entry at index at the head of the free list: its kind is cleared,
       next takes the old head, prev becomes 1 (the sentinel), and the old head's prev becomes index. */
    void FreeEntry(int32_t index);

    /* vtable slot 9 (0x4A39E0, thiscall, one argument, ret 4): ignores index 0, indices >= 0x1000 and free entries. A kind-8
       entry whose frame id is below 0x74 gives up one count of its frame counter (not below 0). Then UnlinkEntry and
       FreeEntry. */
    void ReleaseEntry(int32_t index);

    /* 0x4A30D0 (thiscall, five arguments, ret 0x14; vtable slot 0): the five arguments are clamped to 0..0x3FF and stored at
       limits. The clock's tick is stored at tick; cursorPos and cursorRow become -1 and ringPos 0. */
    void SetLimits(int32_t firstLimit, int32_t secondLimit, int32_t thirdLimit, int32_t fourthLimit, int32_t fifthLimit);

    /* 0x4A3180 (thiscall, one argument, ret 4; vtable slot 1): pos >> 4 is the row. When it differs from cursorRow, the 16
       group counts are cleared and the cells of that row from limits[0] (minus 1) to limits[4] (plus 1) are walked. Each
       entry of a cell chain: one whose age is below 0 is kept; one at or past its lifetime is unlinked and freed; a pending
       sound (soundId) plays when the age is 0; the others are queued in the ring group of their y & 0xF while that group's
       count is below 0x40, else unlinked and freed. Then cursorPos = pos, ringPos = 0, and PopRing (slot 2) runs; its eax (the
       record, or 0) is the result, which GfxEngine reads. */
    uint32_t UpdateCells(int32_t pos);

    /* 0x4A32D0 (thiscall, no argument, ret; vtable slot 2): takes the next entry of the ring group cursorPos & 0xF at ringPos.
       When the position reaches the group's count it returns 0. Otherwise the entry is drawn: a kind-0xB entry first draws
       its partner (when the partner is valid and is neither free nor kind 0xB), then the entry itself through its draw
       handler (ecx = entry, edx = 0x789968, one stack argument: the age). The entry's x and y are copied to 0x789C28 and
       0x789C2C; the result is 0x789968. */
    __attribute__((noinline)) uint32_t PopRing();
    /* vtable slot 2 (thiscall, no arguments; ret 0): PopRing; the slot has this one body, so it is called directly */
    uint32_t CallPopRing()
    {
        S4R_COUNT_WRAPPER(CEffects_PopRing);
        if (S4R_WRAPPER_VIRTUAL(CEffects_PopRing))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(this, 2))(this);
        return PopRing();
    }

    /* 0x4A3530 (thiscall, one argument, ret 4; eax 0): vtable slot 25; a stub: the argument is not read and the result is 0. */
    int32_t ReturnZero(int32_t arg);

    /* 0x4A2E80 (cdecl, no arguments, plain ret): new CEffects. operator new of sizeof(CEffects) (0x44388, 0x5B0242), then the
       original constructor 0x4A2EE0 (thiscall); the result is the constructed object, or null when the allocation fails. */
    static CEffects *Create();
    /* 0x4A2EE0 (thiscall, no arguments, ret 0; eax result: this): the original constructor. It fills the object (the vtables,
       the cell heads, the entry free list, the frame counters) and returns it. See CEffects.cpp. */
    CEffects *Construct();

    /* 0x4A3B50 (thiscall, five arguments, ret 0x14; vtable slot 13): index selects the entry. *a is its id. The elapsed time is
       the clock's tick minus startTick (0 before it). When elapsed >= spanOrLevel, *b and *c are targetX and targetY; when
       elapsed <= 0 they are x and y; otherwise both are interpolated from x to targetX and from y to targetY by
       elapsed / span. *d is the direction. */
    void SampleEntry(int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d);

    /* 0x4A3AB0 (thiscall, two arguments, ret 8; vtable slot 11): for index != 0 and a frame below 0x56 of a kind-8 entry: the
       counter of its old frame id falls by one when positive, the counter of the new frame rises by one, the id is stored,
       and frameCount (at least 1) and frameTicks (0) are set from GfxResourceFrames. */
    void SetEntryFrame(int32_t index, int32_t frame);

    /* 0x4A3A50 (thiscall, three stack arguments, ret 0xC; eax result; vtable slot 10): the head of the free list is taken
       (unlink), filled as a frame (Entry::FillFrame), linked again; the frame counter of frame (when below 0x74) rises by
       one. The result is the index (0 when the free list is empty). */
    uint32_t AddEntry(uint32_t frame, int32_t x, int32_t y);

    /* 0x4A3750 (thiscall, seven stack arguments, ret 0x1C; eax result; vtable slot 4): when x and y are both below the bound
       at 0x6829A8 and the free-list head is not 0, the head is unlinked, filled as a resource (Entry::FillResource), linked
       again, and the result is its lifetime plus tickOffset. Otherwise the result is tickOffset, or 1 when that is 0. */
    int32_t PlaceResourceEntry(int32_t resource, int32_t soundIdArgument, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag);

    /* 0x4A3960 (thiscall, six stack arguments, ret 0x18; eax result; vtable slot 5): when job is not 0 and the free-list head
       is not 0, the head is unlinked, filled as a settler (Entry::FillSettler), linked again, and the result is its lifetime
       plus tickOffset. Otherwise the result is tickOffset. */
    int32_t PlaceSettlerEntry(int32_t job, int32_t soundIdArgument, int32_t x, int32_t y, int32_t record, int32_t tickOffset);

    /* 0x4A3870 (thiscall, three stack arguments, ret 0xC; eax result; vtable slot 7): a move from the packed point 'from' to
       'to'. The result of PlaceResourceEntry (resource 0x14 at from) is the tick. When the free list is empty that result is
       returned; else the head is unlinked, filled as a move (Entry::FillMove), linked again, and the result is its lifetime
       plus the tick. */
    int32_t PlaceMoveEntry(uint32_t from, uint32_t to, int32_t tickOffset);

    /* 0x4A38F0 (thiscall, six stack arguments, ret 0x18; eax result; vtable slot 8): when the free-list head is 0 the last
       argument is the result. Otherwise the head is unlinked, filled with Entry::Fill, linked again, and the result is its
       lifetime plus the last argument. */
    __attribute__((noinline)) int32_t PlaceEntry(int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset);
    /* vtable slot 8 (PlaceEntry; thiscall, six stack arguments, ret 0x18; eax result) */
    int32_t CallPlaceEntry(int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset)
    {
        S4R_COUNT_WRAPPER(CEffects_PlaceEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_PlaceEntry))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t)>(VFUNC(this, 8))(this, animalType, soundIdArgument, mapX, mapY, directionArgument, tickOffset);
        return PlaceEntry(animalType, soundIdArgument, mapX, mapY, directionArgument, tickOffset);
    }

    /* vtable slot 4 (PlaceResourceEntry; thiscall, seven stack arguments, ret 0x1C; eax result) */
    int32_t CallPlaceResourceEntry(int32_t resource, int32_t soundIdArgument, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag)
    {
        S4R_COUNT_WRAPPER(CEffects_PlaceResourceEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_PlaceResourceEntry))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t)>(VFUNC(this, 4))(this, resource, soundIdArgument, x, y, tickOffset, frameOverride, flag);
        return PlaceResourceEntry(resource, soundIdArgument, x, y, tickOffset, frameOverride, flag);
    }

    /* vtable slot 5 (PlaceSettlerEntry; thiscall, six stack arguments, ret 0x18; eax result) */
    int32_t CallPlaceSettlerEntry(int32_t job, int32_t soundIdArgument, int32_t x, int32_t y, int32_t record, int32_t tickOffset)
    {
        S4R_COUNT_WRAPPER(CEffects_PlaceSettlerEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_PlaceSettlerEntry))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t)>(VFUNC(this, 5))(this, job, soundIdArgument, x, y, record, tickOffset);
        return PlaceSettlerEntry(job, soundIdArgument, x, y, record, tickOffset);
    }

    /* vtable slot 9 (ReleaseEntry; thiscall, one stack argument, ret 4) */
    void CallReleaseEntry(int32_t index)
    {
        S4R_COUNT_WRAPPER(CEffects_ReleaseEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_ReleaseEntry)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(VFUNC(this, 9))(this, index);
            return;
        }
        ReleaseEntry(index);
    }

    /* vtable slot 10 (AddEntry; thiscall, three stack arguments, ret 0xC; eax result) */
    uint32_t CallAddEntry(uint32_t frame, int32_t x, int32_t y)
    {
        S4R_COUNT_WRAPPER(CEffects_AddEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_AddEntry))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, int32_t, int32_t)>(VFUNC(this, 10))(this, frame, x, y);
        return AddEntry(frame, x, y);
    }

    /* vtable slot 13 (SampleEntry; thiscall, five stack arguments, ret 0x14) */
    void CallSampleEntry(int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d)
    {
        S4R_COUNT_WRAPPER(CEffects_SampleEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_SampleEntry)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, int32_t, uint32_t *, uint32_t *, uint32_t *, uint32_t *)>(VFUNC(this, 13))(this, index, a, b, c, d);
            return;
        }
        SampleEntry(index, a, b, c, d);
    }

    /* vtable slot 14 (SetEntryScale; thiscall, two stack arguments, ret 8) */
    void CallSetEntryScale(int32_t index, int32_t value)
    {
        S4R_COUNT_WRAPPER(CEffects_SetEntryScale);
        if (S4R_WRAPPER_VIRTUAL(CEffects_SetEntryScale)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, int32_t, int32_t)>(VFUNC(this, 14))(this, index, value);
            return;
        }
        SetEntryScale(index, value);
    }

    /* vtable slot 15 (RefillEntry; thiscall, four stack arguments, ret 0x10; eax result) */
    int32_t CallRefillEntry(int32_t index, int32_t targetX, int32_t targetY, uint32_t flag)
    {
        S4R_COUNT_WRAPPER(CEffects_RefillEntry);
        if (S4R_WRAPPER_VIRTUAL(CEffects_RefillEntry))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, uint32_t)>(VFUNC(this, 15))(this, index, targetX, targetY, flag);
        return RefillEntry(index, targetX, targetY, flag);
    }

    /* vtable slot 20 (FillFromFreeHead; thiscall, three stack arguments, ret 0xC; eax result) */
    int32_t CallFillFromFreeHead(uint32_t newId, uint32_t index, uint32_t flag)
    {
        S4R_COUNT_WRAPPER(CEffects_FillFromFreeHead);
        if (S4R_WRAPPER_VIRTUAL(CEffects_FillFromFreeHead))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 20))(this, newId, index, flag);
        return FillFromFreeHead(newId, index, flag);
    }

    /* vtable slot 21 (SetPartnerPair; thiscall, three stack arguments, ret 0xC) */
    void CallSetPartnerPair(uint32_t index, int32_t pairScreenX, int32_t pairScreenY)
    {
        S4R_COUNT_WRAPPER(CEffects_SetPartnerPair);
        if (S4R_WRAPPER_VIRTUAL(CEffects_SetPartnerPair)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t, int32_t, int32_t)>(VFUNC(this, 21))(this, index, pairScreenX, pairScreenY);
            return;
        }
        SetPartnerPair(index, pairScreenX, pairScreenY);
    }

    /* vtable slot 22 (RefillFromPartner; thiscall, one stack argument, ret 4) */
    void CallRefillFromPartner(uint32_t index)
    {
        S4R_COUNT_WRAPPER(CEffects_RefillFromPartner);
        if (S4R_WRAPPER_VIRTUAL(CEffects_RefillFromPartner)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 22))(this, index);
            return;
        }
        RefillFromPartner(index);
    }

    /* ---- the fields of the object (each offset is pinned by a static_assert below) ---- */
    uint32_t vtable;                            /* +0x00 the vtable pointer (0x5D6F74); not used by the rebuilt code */
    uint32_t subObjectVtable;                   /* +0x04 a vtable pointer (0x5D6F68, code slots) stored by the constructor; the sub-object it belongs to is a guess */
    uint32_t ownedObject;                       /* +0x08 an object embedded here; its vtable pointer is this dword (ReleaseMember) */
    int32_t limits[5];                          /* +0x0C .. +0x1C the five limits of SetLimits (0..0x3FF): limits[0] is the lowest
                                                   column (in units of 16 cells), limits[4] the highest; limits[1..3] are not read yet */
    uint32_t tick;                              /* +0x20 the clock's tick as of SetLimits; UpdateCells, PopRing and the sweeps read it as now */
    int32_t cursorPos;                          /* +0x24 the position of the last UpdateCells: its row is cursorPos >> 4, its ring group
                                                   cursorPos & 0xF */
    int32_t cursorRow;                          /* +0x28 the row of the last UpdateCells; -1 after SetLimits */
    int32_t ringPos;                            /* +0x2C the read position of PopRing in the current ring group */
    uint16_t ringCount[kRingGroupCount];        /* +0x30 .. +0x4F the entries queued in each ring group */
    uint8_t unnamed50[0x60];                    /* +0x50 .. +0xAF cleared by UpdateCells together with ringCount; not read yet */
    uint16_t ring[kRingGroupCount][kRingSize];  /* +0xB0 .. +0x8AF the entry indices queued for drawing, 64 per group */
    uint8_t unnamed8B0[0x1800];                 /* +0x8B0 .. +0x20AF not read yet */
    uint16_t cellHead[kCellsPerSide][kCellsPerSide]; /* +0x20B0 .. +0x40AF the first entry of each cell (0: none) */
    uint8_t unnamed40B0[0x100];                 /* +0x40B0 .. +0x41AF not read yet */
    Entry entries[kEntryCount];                 /* +0x41B0 .. +0x401AF; entry 1 is the sentinel of the free list (its next is the head) */
    int32_t entryValues[kEntryCount];           /* +0x401B0 .. +0x441AF one int32 per entry index (ReadEntryValue, WriteEntryValue) */
    int32_t sweepCursor;                        /* +0x441B0 the cell cursor of SweepCellsFromCursor: x in the low word, y in the high word */
    int32_t sweepTick;                          /* +0x441B4 the tick stored by SweepEntries; Save runs the sweep again when it is below the clock */
    int32_t frameCounts[kFrameCounterCount];    /* +0x441B8 .. +0x44387 the live kind-8 entries of each frame id */

    /* the free list's head: the next link of the sentinel entry 1 (the word at +0x4226) */
    uint16_t &FreeListHead() { return entries[1].next; }
};

static_assert(offsetof(CEffects, vtable) == 0x00, "vtable");
static_assert(offsetof(CEffects, ownedObject) == 0x08, "ownedObject");
static_assert(offsetof(CEffects, limits) == 0x0C, "limits");
static_assert(offsetof(CEffects, tick) == 0x20, "tick");
static_assert(offsetof(CEffects, cursorPos) == 0x24, "cursorPos");
static_assert(offsetof(CEffects, cursorRow) == 0x28, "cursorRow");
static_assert(offsetof(CEffects, ringPos) == 0x2C, "ringPos");
static_assert(offsetof(CEffects, ringCount) == 0x30, "ringCount");
static_assert(offsetof(CEffects, ring) == 0xB0, "ring");
static_assert(offsetof(CEffects, cellHead) == 0x20B0, "cellHead");
static_assert(offsetof(CEffects, entries) == 0x41B0, "entries");
static_assert(offsetof(CEffects, entryValues) == 0x401B0, "entryValues");
static_assert(offsetof(CEffects, sweepCursor) == 0x441B0, "sweepCursor");
static_assert(offsetof(CEffects, sweepTick) == 0x441B4, "sweepTick");
static_assert(offsetof(CEffects, frameCounts) == 0x441B8, "frameCounts");
static_assert(sizeof(CEffects) == 0x44388, "CEffects size");
static_assert(sizeof(CEffects::Entry) == 60, "CEffects::Entry is 60 bytes");
static_assert(offsetof(CEffects::Entry, startTick) == 0x08, "startTick");
static_assert(offsetof(CEffects::Entry, lifetime) == 0x0C, "lifetime");
static_assert(offsetof(CEffects::Entry, x) == 0x10, "x");
static_assert(offsetof(CEffects::Entry, targetX) == 0x18, "targetX");
static_assert(offsetof(CEffects::Entry, screenX) == 0x20, "screenX");
static_assert(offsetof(CEffects::Entry, targetScreenX) == 0x28, "targetScreenX");
static_assert(offsetof(CEffects::Entry, partnerOrScale) == 0x30, "partnerOrScale");
static_assert(offsetof(CEffects::Entry, drawHandler) == 0x34, "drawHandler");
static_assert(offsetof(CEffects::Entry, prev) == 0x38, "prev");
static_assert(offsetof(CEffects::Entry, next) == 0x3A, "next");
static_assert(offsetof(CEffects, entries) + sizeof(CEffects::Entry) + offsetof(CEffects::Entry, next) == 0x4226,
              "the free list head is the next link of entry 1");

} /* namespace game */

/* The hook entries. The thunks are global: dllmain.cpp names them in kHooks[]. Each calls the member of the same name. */
int32_t CC_THISCALL S4R_CEffects_ReadFrameCount(game::CEffects *self, int32_t index);
int32_t CC_THISCALL S4R_CEffects_ReadEntryValue(game::CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_WriteEntryValue(game::CEffects *self, int32_t index, int32_t value);
uint8_t CC_THISCALL S4R_CEffects_GetEntryDirection(game::CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_SetEntryScale(game::CEffects *self, int32_t index, int32_t value);
void CC_THISCALL S4R_CEffects_SetEntryDirection(game::CEffects *self, int32_t index, int32_t value);
void CC_THISCALL S4R_CEffects_LinkEntry(game::CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_UnlinkEntry(game::CEffects *self, int32_t index);
int32_t CC_THISCALL S4R_CEffects_RefillEntry(game::CEffects *self, int32_t index, int32_t targetX, int32_t targetY, uint32_t flag);
int32_t CC_THISCALL S4R_CEffects_FillFromFreeHead(game::CEffects *self, uint32_t newId, uint32_t index, uint32_t flag);
int32_t CC_THISCALL S4R_CEffects_FillFreeHeadSpan(game::CEffects *self, uint32_t fillArgument1, uint32_t fillArgument2, uint32_t fillArgument3, uint32_t addedTicks, uint32_t fillArgument5, uint32_t fillArgument6);
void CC_THISCALL S4R_CEffects_SetPartnerPair(game::CEffects *self, uint32_t index, int32_t pairScreenX, int32_t pairScreenY);
void CC_THISCALL S4R_CEffects_RefillFromPartner(game::CEffects *self, uint32_t index);
uint8_t CC_THISCALL S4R_CEffects_TakePartnerFlag(game::CEffects *self, uint32_t index);
void CC_THISCALL S4R_CEffects_SweepEntries(game::CEffects *self);
void CC_THISCALL S4R_CEffects_SweepCellsFromCursor(game::CEffects *self);
void CC_THISCALL S4R_CEffects_ReleaseMember(game::CEffects *self);
void CC_THISCALL S4R_CEffects_FreeEntry(game::CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_ReleaseEntry(game::CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_Entry_Fill(game::CEffects::Entry *self, int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_Entry_CopyFrom(game::CEffects::Entry *self, const game::CEffects::Entry *src);
void CC_FASTCALL S4R_CEffects_Entry_FillImageFrame(game::CEffects::Entry *self, void *out, uint32_t arg);
void CC_THISCALL S4R_CEffects_Entry_FillFromSource(game::CEffects::Entry *self, uint32_t id, uint32_t index, const game::CEffects::Entry *src, uint32_t flag);
void CC_THISCALL S4R_CEffects_Entry_FillResource(game::CEffects::Entry *self, int32_t resource, uint8_t sound, int32_t mapX, int32_t mapY, int32_t tickOffset, int32_t frameOverride, uint8_t flag);
void CC_THISCALL S4R_CEffects_Entry_FillSettler(game::CEffects::Entry *self, int32_t job, uint8_t sound, int32_t mapX, int32_t mapY, int32_t record, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_Entry_FillMove(game::CEffects::Entry *self, uint32_t from, uint32_t to, int32_t tickOffset);
/* 0x4A22C0 (thiscall, six stack arguments, ret 0x18; eax result: the kind): thunk to Entry::FillFromRecord */
uint32_t CC_THISCALL S4R_CEffects_Entry_FillFromRecord(game::CEffects::Entry *self, uint32_t recordIndex, uint32_t fromPoint, uint32_t toPoint, int32_t tickOffset, int32_t offsetX, int32_t offsetY);
int32_t CC_THISCALL S4R_CEffects_PlaceEntry(game::CEffects *self, int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset);
int32_t CC_THISCALL S4R_CEffects_PlaceResourceEntry(game::CEffects *self, int32_t resource, int32_t soundIdArgument, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag);
int32_t CC_THISCALL S4R_CEffects_PlaceSettlerEntry(game::CEffects *self, int32_t job, int32_t soundIdArgument, int32_t x, int32_t y, int32_t record, int32_t tickOffset);
int32_t CC_THISCALL S4R_CEffects_PlaceMoveEntry(game::CEffects *self, uint32_t from, uint32_t to, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_SetLimits(game::CEffects *self, int32_t firstLimit, int32_t secondLimit, int32_t thirdLimit, int32_t fourthLimit, int32_t fifthLimit);
uint32_t CC_THISCALL S4R_CEffects_PopRing(game::CEffects *self);
int32_t CC_THISCALL S4R_CEffects_ReturnZero(game::CEffects *self, int32_t arg);
game::CEffects *S4R_CEffects_Create(void);
/* 0x4A2EE0 (thiscall, no arguments, ret 0; eax result: this): thunk to CEffects::Construct */
game::CEffects *CC_THISCALL S4R_CEffects_Construct(game::CEffects *self);
void CC_THISCALL S4R_CEffects_SampleEntry(game::CEffects *self, int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d);
uint32_t CC_THISCALL S4R_CEffects_UpdateCells(game::CEffects *self, int32_t pos);
void CC_THISCALL S4R_CEffects_SetEntryFrame(game::CEffects *self, int32_t index, int32_t frame);
void CC_THISCALL S4R_CEffects_Entry_FillFrame(game::CEffects::Entry *self, uint32_t frame, int32_t mapX, int32_t mapY);
int32_t CC_THISCALL S4R_CEffects_Entry_SetTarget(game::CEffects::Entry *self, int32_t mapX, int32_t mapY, uint32_t flag);
uint32_t CC_STDCALL S4R_CEffects_Entry_DirectionCode(float a, float b);
uint32_t CC_FASTCALL S4R_IntegerSqrt(uint32_t value);
uint32_t CC_THISCALL S4R_CEffects_AddEntry(game::CEffects *self, uint32_t frame, int32_t x, int32_t y);
/* 0x4A3030 (thiscall, one stack argument: the flags; ret 4): the scalar deleting destructor of the CEffects secondary base
   (its vtable is 0x5D6F60; the this the caller passes is the object + 8). Returns the object (this - 8). */
void *CC_THISCALL S4R_CEffects_SecondaryScalarDeleting(void *self, uint32_t flags);
/* 0x4A3060 (thiscall, no arguments; ret 0): the destructor body of the secondary base (the this is object + 8) */
void CC_THISCALL S4R_CEffects_DestroySecondaryBody(void *secondary);
/* 0x4A33B0 and 0x4A34A0 (stdcall, the secondary base as the first argument, the stream as the second, ret 8): the base is at
   object + 4 in their listings (the sweep is called with object = self - 4), so the thunks pass self - 4 to Load and Save. */
void CC_STDCALL S4R_CEffects_SecondaryLoad(void *self, io::stream::CMemStream *stream);
void CC_STDCALL S4R_CEffects_SecondarySave(void *self, io::stream::CMemStream *stream);
/* the draw handlers of the kinds (CEffectsDraw.cpp): fastcall (entry in ecx, record in edx), the age on the stack, ret 4 */
void CC_FASTCALL S4R_CEffects_Draw_Move(game::CEffects::Entry *self, void *out, uint32_t age);        /* 0x4A29E0 */
void CC_FASTCALL S4R_CEffects_Draw_Animal(game::CEffects::Entry *self, void *out, uint32_t age);      /* 0x4A2A40 */
void CC_FASTCALL S4R_CEffects_Draw_FlaggedImage(game::CEffects::Entry *self, void *out, uint32_t age); /* 0x4A2B50 */
void CC_FASTCALL S4R_CEffects_Draw_Partnered(game::CEffects::Entry *self, void *out, uint32_t age);   /* 0x4A2D40 */
void CC_FASTCALL S4R_CEffects_Draw_Settler(game::CEffects::Entry *self, void *out, uint32_t age);     /* 0x4A2C10 */
void CC_FASTCALL S4R_CEffects_Draw_Arc(game::CEffects::Entry *self, void *out, uint32_t age);         /* 0x4A2BA0 */
void CC_FASTCALL S4R_CEffects_Draw_ArcCopy(game::CEffects::Entry *self, void *out, uint32_t age);     /* 0x4A2CD0 */
void CC_FASTCALL S4R_CEffects_Draw_ArcTicks(game::CEffects::Entry *self, void *out, uint32_t age);    /* 0x4A2C70 */

#endif
