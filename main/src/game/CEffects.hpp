/* game/CEffects.hpp - the CEffects class (RTTI CEffects, vtable 0x5D6F74; the table at 0x5D6F60 is the same class's other
   vtable). Only the table accessors are declared here: the class's fields are not mapped yet. The tables are read by index
   at this + 0x441B8 and this + 0x401B0. */
#ifndef S4R_CEFFECTS_HPP
#define S4R_CEFFECTS_HPP

#include "msvc6.h"

class CEffects {
public:
    /* 0x4A3B40 (thiscall, one argument, ret 4; the entry at 0x5D6F74 index 12 by the slot scan): returns the int32 at
       this + index * 4 + 0x441B8 (the table is not named yet) */
    int32_t ReadTable441B8(int32_t index);

    /* 0x4A3D50 (thiscall, one argument, ret 4; the entry at 0x5D6F60 index 23 by the slot scan): returns the int32 at
       this + index * 4 + 0x401B0 (the table is not named yet) */
    int32_t ReadTable401B0(int32_t index);

    /* 0x4A3D30 (thiscall, two arguments, ret 8; vtable slot 19 of the 0x5D6F74 table): stores the second argument at
       this + index * 4 + 0x401B0, the write side of ReadTable401B0 */
    void WriteTable401B0(int32_t index, int32_t value);

    /* 0x4A3CB0 (thiscall, one argument, ret 4; vtable slot 16): for index 1..0xFFF whose entry at this + 0x41B0 + index * 60
       has kind 8, returns the byte at entry + 5; otherwise 0 */
    uint8_t GetEntryByte5(int32_t index);

    /* 0x4A3C10 (thiscall, two arguments, ret 8; vtable slot 14): for index 1..0xFFF whose entry has kind 8, stores value
       clamped to 10..500 at entry + 0x30 */
    void SetEntryField30(int32_t index, int32_t value);

    /* 0x4A3CE0 (thiscall, two arguments, ret 8; vtable slot 17): for index 1..0xFFF whose entry has kind 8 and whose byte at
       entry + 4 is above 1, and for value >= 0, stores value % (that byte) at entry + 5 */
    void SetEntryByte5Modulo(int32_t index, int32_t value);

    /* 0x4A3590 (thiscall, one argument, ret 4): links the entry at this + 0x41B0 + index * 60 into the grid cell of its
       position (x at +0x10, y at +0x14; cell = (y >> 4) * 64 + (x >> 4), the word table at +0x20B0). On first use the
       entry's in-use byte is set and its +0x34 dword takes the global at 0x650074. The entry is put at the head of the
       cell's list: +0x38 is the previous index, +0x3A the next index. */
    void LinkEntry(int32_t index);

    /* 0x4A3600 (thiscall, one argument, ret 4): the inverse of LinkEntry: takes the entry at this + 0x41B0 + index * 60 out
       of its cell's list (the grid word at +0x20B0 when it is the head) and clears its +0x38 and +0x3A links. */
    void UnlinkEntry(int32_t index);

    /* 0x4A3C60 (thiscall, four stack arguments, ret 0x10; eax result; the name is a guess): UnlinkEntry, the original fill 0x4A27A0
       of the entry with (index, a2, a3), then LinkEntry. Returns the fill's result; 0 for index 0. The fourth argument is unused. */
    int32_t RefillEntry(int32_t index, int32_t a2, int32_t a3, int32_t a4);

    /* 0x4A3D60 (thiscall, three stack arguments, ret 0xC; eax result; the name is a guess): 0 for index 0 or >= 0x1000 and for
       a kind byte of 0 or 0xB; else the free-list head (+0x4226) is unlinked, filled by 0x4A2DF0 and linked again; returns the head */
    int32_t FillFromFreeHead(uint32_t arg1, uint32_t index, uint32_t arg3);

    /* 0x4A3800 (thiscall, six stack arguments, ret 0x18; eax result; vtable slot 6; the name is a guess): with an empty free list
       (+0x4226 is 0) returns arg4; else the head is unlinked, filled by 0x4A22C0 with (arg1..arg6), linked again, and the result
       is the head's span (+0xC) plus arg4 */
    int32_t FillFreeHeadSpan(uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6);

    /* 0x4A3DE0 (thiscall, three stack arguments, ret 0xC): for index 1..0xFFF whose entry has kind 0xB, stores a2 at the entry's
       +0x20 and a3 at +0x24; otherwise nothing happens */
    void SetEntryPair20(uint32_t index, int32_t a2, int32_t a3);

    /* 0x4A3E20 (thiscall, one stack argument, ret 4): for an index of kind 0xB whose partner (+0x30) has another kind (not 0 or
       0xB), unlinks the index, fills it from the partner's entry (0x4A2DB0) and links it again */
    void RefillFromPartner(uint32_t index);

    /* 0x4A3EA0 (thiscall, one stack argument, ret 4): for a kind 0xB entry, returns 1 when its byte +0x18 was set, and clears it;
       returns 0 otherwise (and for index 0 or >= 0x1000) */
    uint8_t TakeEntryFlag18(uint32_t index);

    /* 0x4A3EE0 (thiscall, no arguments, ret; the name is a guess): walks (s * s + 31) / 32 grid cells from the cursor at +0x441B0
       (x low word, y high word; s = Landscape::Size() >> 4, the block count). Entries in a visited cell's chain whose time (this +0x20 minus +8) is at or
       past their span (+0xC) are unlinked and freed. The cursor is stored at the end as (y << 16) + x */
    void SweepCellsFromCursor();

    /* 0x4A3690 (thiscall, no arguments, ret): resets the free-list head (+0x4226) and the two dwords at +0x441B0 and +0x441B4,
       then sweeps indices 2..0xFFF: expired entries (tick minus +8 reaches +0xC) are unlinked, and every free entry is cleared
       and chained after the previous one through +0x38 and +0x3A */
    void SweepEntries();

    /* vtable slot 3 (0x4A33A0; thiscall, no arguments, ret 0): if this is not null, calls slot 0 of the object at this + 8 with 1
       (its scalar deleting destructor, the member's vtable pointer is the dword at +8). */
    void ReleaseMember();

    /* 0x4A3540 (thiscall, one argument, ret 4): puts the entry at this + 0x41B0 + index * 60 at the head of the free list headed
       by the word at +0x4226: its in-use byte is cleared, its +0x3A takes the old head, its +0x38 becomes 1, the old head's +0x38
       becomes index, and the head becomes index. */
    void FreeEntry(int32_t index);

    /* vtable slot 9 (0x4A39E0; thiscall, one argument, ret 4): ignores index 0 and indices of 0x1000 and above, and entries whose
       in-use byte is 0. An entry of kind 8 whose id byte (+1) is below 0x74 decrements the counter at this + 0x441B8 + id * 4
       (not below 0). Then the entry is unlinked (UnlinkEntry) and freed (FreeEntry). */
    void ReleaseEntry(int32_t index);

    /* the 60-byte entry at this + 0x41B0 + index * 60 (the object passed in ecx); the fields are read by offset: +0 the
       in-use byte, +1 and +2 two bytes, +4 the kind byte, +5 a byte, +6 the low byte of the frame count, +8 the tick plus
       the last argument, +0xC the frame count, +0x10 x, +0x14 y, +0x18 and +0x1C the screen offsets, +0x34 a dword from
       the global at 0x65008C */
    struct Entry {
        /* 0x4A2650 (thiscall, six arguments, ret 0x18): fills the entry for a frame count from the object at 0xA32A1C, the
           tick of the time object at 0xA32A04 and the screen offsets from the graphics engine (0xA32A08) */
        void Fill(int32_t a1, int32_t a2, int32_t x, int32_t y, int32_t a5, int32_t a6);

        /* 0x4A2DB0 (thiscall, one argument, ret 4): copies from the source entry: when this kind byte (+4) is above 1, byte +5
           becomes the source's +5 modulo it; the dword at +0x10 is copied; +0x14 takes the source's +0x14, plus 1 when that is
           below 0x400 */
        void CopyFrom(const Entry *src);

        /* 0x4A2990 (fastcall: the entry in ecx, the output object in edx, one stack argument, ret 4): see the .cpp for the
           GfxGetResourceImage call and the output fields */
        void FillImageFrame(void *out, uint32_t arg) const;

        /* 0x4A2DF0 (thiscall, four stack arguments, ret 0x10): fills the entry from the source entry for the resource id; see the
           .cpp for the fields. The second argument is the index stored at +0x30; the fourth argument's bit 0 picks the +4 value */
        void FillFromSource(uint32_t id, uint32_t index, const Entry *src, uint32_t flag);

        /* 0x4A2160 (thiscall, seven arguments, ret 0x1C): fills the entry for a resource id: the frame count from
           GfxResourceFrames (0x586810, the graphics object at 0xA32A1C; at least 1), the tick plus the fifth argument, the
           frame override (the sixth argument if positive, else the count) and the screen offsets of (x, y). The seventh
           argument selects kind 9 (handler 0x650094) when nonzero, else kind 2 (handler 0x650078) */
        void FillResource(int32_t resource, uint8_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, uint8_t flag);

        /* 0x4A2210 (thiscall, six arguments, ret 0x18): fills kind 3 (handler 0x65007C) for a settler job: the record at
           0x7D19B4 + 48 * record gives the race (+4) and a flag (+5); the frame count is GfxSettlerFrames (0x585FA0) of
           that race and the job id from 0x5D6E04 (at least 1); the fifth argument is the record index */
        void FillSettler(int32_t job, uint8_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset);

        /* 0x4A24D0 (thiscall, three stack arguments, ret 0xC): fills kind 6 (handler 0x650088) for a move from the packed
           point P (first argument; x in the low word, y in the high word) to the packed point Q (second argument). The
           screen offsets of P are stored at +0x18/+0x1C (the latter less 18), those of Q less (48, 90) give the target;
           the direction (dx, dy) is divided by t = (int)(0.2 * distance), and the vector (+0x20..+0x2C) is the unit step
           times the direction, or zero when t <= 0. The result (+0xC) is t, or 1 when t <= 0. The third argument is
           added to the tick (+8). The frame count (+6) comes from GfxResourceFrames of resource 0x15 (at least 1) */
        void FillMove(uint32_t from, uint32_t to, int32_t tickOffset);

        /* 0x4A26D0 (thiscall, three stack arguments, ret 0xC): fills kind 8 (type byte at + 0) for a frame of the graphics
           object at 0xA32A1C: the frame (first argument, low byte at + 1) gives the count at + 6 (GfxResourceFrames, at
           least 1, see FillResource) and the tick at + 8 is the time object's tick (0xA32A04 + 0x20) with the span at + 0xC
           set to 0x7FFFFFFF. The two arguments x and y are stored at + 0x10 and + 0x14 and at + 0x18 and + 0x1C; the
           screen offsets from the graphics engine (ConvertMapPositionToWorldScreenOffsets, truncated to int32 as _ftol
           does) go to + 0x20 and + 0x24 and again to + 0x28 and + 0x2C. + 0x30 is 0x64 and + 0x34 a dword from the global
           at 0x650090. */
        void FillFrame(uint32_t frame, int32_t x, int32_t y);

        /* 0x4A27A0 (thiscall, three stack arguments, ret 0xC; eax result; the name is a guess): steps the entry towards a target.
           The tick (+8) is compared with the stored stamp; the byte +7 counts the ticks modulo the divisor (byte +6). While the
           tick delta is below the threshold (byte +3) and above 0, the current position (+0x10, +0x14 map; +0x20, +0x24 screen)
           moves towards the target (+0x18, +0x1C map; +0x28, +0x2C screen) by delta / threshold; otherwise the current position
           takes the target. Then, when bit 0 of the third argument is clear, the target is the first two arguments (+0x18, +0x1C),
           its screen offsets come from IGfxEngine::ConvertMapPositionToWorldScreenOffsets (+0x28, +0x2C), and the screen distance
           from the current screen position (+0x20, +0x24) gives the level (dword +0x30 times the square root of the squared
           distance, >> 9, clamped to 1..0xFF) stored in byte +3, with byte +4 = 0x10 and byte +5 = the direction code of 0x4A2070
           (stdcall, two floats). With bit 0 set, the target takes the current position, byte +3 is 1, and eax is the divisor.
           The tick is stored at +8, the span at +0xC is 0x7FFFFFFF, byte +0 is 8, and +0x34 takes the dword at 0x650090.
           The +0x18 and +0x1C fields are the target map position here, not the screen offsets that FillResource and
           FillMove store there. */
        int32_t SetTarget(int32_t x, int32_t y, uint32_t flag);

        /* 0x4A2070 (stdcall, two float arguments, ret 8; eax result; the name is a guess): a direction code 0..15 of the vector
           (a, b). The constants are read from the image: K1 = tan 33.75 degrees (0x5D6F54), K3 = tan 22.5 degrees (0x5D6F4C).
           The sign cases and comparisons are described at the definition in CEffects.cpp. */
        static uint32_t DirectionCode(float a, float b);
    };

    /* 0x4A38F0 (thiscall, six arguments, ret 0x18; no vtable name): if the count word at this + 0x4226 is 0, returns the
       last argument. Otherwise the entry at that count is unlinked, filled with the arguments (Entry::Fill), linked again,
       and the result is the entry's frame count (+0xC) plus the last argument. */
    int32_t PlaceEntry(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6);

    /* 0x4A3750 (thiscall, seven arguments, ret 0x1C; vtable slot 4): when x and y (the third and fourth arguments) are both
       below the global at 0x6829A8 and the count word at + 0x4226 is not 0, the entry at that count is unlinked, filled
       with Entry::FillResource, linked again, and the result is its frame count (+0xC) plus tickOffset. Otherwise the
       result is tickOffset when that is not 0, and 1 when it is 0. */
    int32_t PlaceResourceEntry(int32_t resource, int32_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag);

    /* 0x4A3960 (thiscall, six arguments, ret 0x18; vtable slot 5): when job (the first argument) is not 0 and the count word
       at + 0x4226 is not 0, the entry at that count is unlinked, filled with Entry::FillSettler, linked again, and the result
       is its frame count (+0xC) plus tickOffset. Otherwise the result is tickOffset. */
    int32_t PlaceSettlerEntry(int32_t job, int32_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset);

    /* 0x4A3870 (thiscall, three arguments, ret 0xC; vtable slot 7): the packed point from (x in the low word, y in the high
       word) and to (the second argument) with tickOffset. The result of PlaceResourceEntry (resource 0x14, x and y from
       from, tickOffset, no frame override, flag 0) is the tick. When the count word at + 0x4226 is 0 that result is returned.
       Otherwise the entry at that count is unlinked, filled with Entry::FillMove (from, to, the result), linked again, and
       the result is its frame count (+0xC) plus the result of PlaceResourceEntry. */
    int32_t PlaceMoveEntry(uint32_t from, uint32_t to, int32_t tickOffset);

    /* 0x4A30D0 (thiscall, five arguments, ret 0x14; vtable slot 0): the five arguments are clamped to 0..0x3FF and stored
       at + 0xC, + 0x10, + 0x14, + 0x18 and + 0x1C. + 0x20 takes the dword at + 0x20 of the object at 0xA32A04; + 0x24 and
       + 0x28 become -1 and + 0x2C becomes 0. */
    void SetLimits(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5);

    /* 0x4A32D0 (thiscall, no argument, ret; vtable slot 2): takes the next index from the ring at + 0xB0 (the count and the
       limit word for the group of + 0x24 are at + 0x2C and + 0x30). When the count reaches the limit it returns 0. Otherwise
       the entry at this + 0x41B0 + index * 60 is taken: type 0xB entries call the entry named by their + 0x30 index first
       (when that index is valid and that entry is neither empty nor type 0xB), then their own record function (+ 0x34) with
       the difference of + 0x20 and the entry's + 0x8. The record functions are called with ecx = entry, edx = 0x789968 and
       one stack argument (callee cleans). The + 0x10 and + 0x14 of the entry go to 0x789C28 and 0x789C2C. Returns 0x789968. */
    uint32_t PopRing();

    /* 0x4A3530 (thiscall, one argument, ret 4; eax 0): vtable slot 25 of CEffects. The argument is not read and the result is
       always 0; the slot is a stub whose purpose is not known yet. */
    int32_t ReturnZero(int32_t arg);

    /* 0x4A3B50 (thiscall, five arguments, ret 0x14; vtable slot 13): index selects the entry at this + 0x41B0 + index * 60.
       The byte at + 1 goes to a. The elapsed time is the dword at + 0x20 of the object at 0xA32A04 minus the dword at + 8
       of the entry (0 when it is before it). With span = the byte at + 3: when elapsed >= span, b and c take + 0x18 and
       + 0x1C; when elapsed <= 0 they take + 0x10 and + 0x14; otherwise both are interpolated linearly from + 0x10 to + 0x18
       and from + 0x14 to + 0x1C, by elapsed / span. d takes the byte at + 5. */
    void SampleEntry(int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d);

    /* 0x4A3180 (thiscall, one argument, ret 4; vtable slot 1): pos >> 4 is the row. When it equals the row at + 0x28 nothing
       is walked. Otherwise the row is stored at + 0x28, the 32 words from + 0x30 are cleared, and the columns from the
       limit at + 0xC (minus 1 when above 0) to the limit at + 0x1C (plus 1 below 0x3F) are walked. For each cell the chain of
       entries at the word index of the cell (+ 0x20B0 table) is followed through the word at entry + 0x3A. An entry whose
       time (this + 0x20 minus the dword at entry + 8) is negative is skipped; one at or past
       its span at + 0xC is unlinked and freed; the others play their pending sound (+ 2 flag, when the time is 0) and are
       queued on the ring of group (entry + 0x14 & 0xF) at + 0xB0 while the group count at + 0x30 is below 0x40, or else
       unlinked and freed. At the end + 0x24 takes pos, + 0x2C becomes 0 and the object's slot 2 (PopRing) runs. */
    void UpdateCells(int32_t pos);

    /* 0x4A3AB0 (thiscall, two arguments, ret 8; vtable slot 11): when index is not 0 and frame is below 0x56, an entry of
       type 8 moves its frame: the counter of its old frame (+ 0x441B8, below 0x74) drops by one when positive, the counter
       of the new frame rises by one, the frame is stored at + 1, and the entry's + 6 and + 7 bytes are set from
       GfxResourceFrames(0xA32A1C, frame) (+ 6 = (count == 0) + count, + 7 = 0). */
    void SetEntryFrame(int32_t index, int32_t frame);

    /* 0x4A3A50 (thiscall, three arguments, ret 0xC; vtable slot 10): the head index of the free list at + 0x4226 is taken
       (word); when it is not 0 that entry is unlinked, filled with Entry::FillFrame (frame, x, y) and linked again, and the
       frame counter of frame (+ 0x441B8, when frame is below 0x74) rises by one. The result is the index (0 when the list
       is empty). */
    uint32_t AddEntry(uint32_t frame, int32_t x, int32_t y);
};

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEffects_ReadTable441B8(CEffects *self, int32_t index);
int32_t CC_THISCALL S4R_CEffects_ReadTable401B0(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_WriteTable401B0(CEffects *self, int32_t index, int32_t value);
uint8_t CC_THISCALL S4R_CEffects_GetEntryByte5(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_SetEntryField30(CEffects *self, int32_t index, int32_t value);
void CC_THISCALL S4R_CEffects_SetEntryByte5Modulo(CEffects *self, int32_t index, int32_t value);
void CC_THISCALL S4R_CEffects_LinkEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_UnlinkEntry(CEffects *self, int32_t index);
int32_t CC_THISCALL S4R_CEffects_RefillEntry(CEffects *self, int32_t index, int32_t a2, int32_t a3, int32_t a4);
int32_t CC_THISCALL S4R_CEffects_FillFromFreeHead(CEffects *self, uint32_t arg1, uint32_t index, uint32_t arg3);
int32_t CC_THISCALL S4R_CEffects_FillFreeHeadSpan(CEffects *self, uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5, uint32_t arg6);
void CC_THISCALL S4R_CEffects_SetEntryPair20(CEffects *self, uint32_t index, int32_t a2, int32_t a3);
void CC_THISCALL S4R_CEffects_RefillFromPartner(CEffects *self, uint32_t index);
uint8_t CC_THISCALL S4R_CEffects_TakeEntryFlag18(CEffects *self, uint32_t index);
void CC_THISCALL S4R_CEffects_SweepEntries(CEffects *self);
void CC_THISCALL S4R_CEffects_SweepCellsFromCursor(CEffects *self);
void CC_THISCALL S4R_CEffects_ReleaseMember(CEffects *self);
void CC_THISCALL S4R_CEffects_FreeEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_ReleaseEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_Entry_Fill(CEffects::Entry *self, int32_t a1, int32_t a2, int32_t x, int32_t y, int32_t a5, int32_t a6);
void CC_THISCALL S4R_CEffects_Entry_CopyFrom(CEffects::Entry *self, const CEffects::Entry *src);
void CC_FASTCALL S4R_CEffects_Entry_FillImageFrame(CEffects::Entry *self, void *out, uint32_t arg);
void CC_THISCALL S4R_CEffects_Entry_FillFromSource(CEffects::Entry *self, uint32_t id, uint32_t index, const CEffects::Entry *src, uint32_t flag);
void CC_THISCALL S4R_CEffects_Entry_FillResource(CEffects::Entry *self, int32_t resource, uint8_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, uint8_t flag);
void CC_THISCALL S4R_CEffects_Entry_FillSettler(CEffects::Entry *self, int32_t job, uint8_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_Entry_FillMove(CEffects::Entry *self, uint32_t from, uint32_t to, int32_t tickOffset);
int32_t CC_THISCALL S4R_CEffects_PlaceEntry(CEffects *self, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6);
int32_t CC_THISCALL S4R_CEffects_PlaceResourceEntry(CEffects *self, int32_t resource, int32_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag);
int32_t CC_THISCALL S4R_CEffects_PlaceSettlerEntry(CEffects *self, int32_t job, int32_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset);
int32_t CC_THISCALL S4R_CEffects_PlaceMoveEntry(CEffects *self, uint32_t from, uint32_t to, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_SetLimits(CEffects *self, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5);
uint32_t CC_THISCALL S4R_CEffects_PopRing(CEffects *self);
int32_t CC_THISCALL S4R_CEffects_ReturnZero(CEffects *self, int32_t arg); /* 0x4A3530 (ret 4) */
void CC_THISCALL S4R_CEffects_SampleEntry(CEffects *self, int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d);
void CC_THISCALL S4R_CEffects_UpdateCells(CEffects *self, int32_t pos);
void CC_THISCALL S4R_CEffects_SetEntryFrame(CEffects *self, int32_t index, int32_t frame);
void CC_THISCALL S4R_CEffects_Entry_FillFrame(CEffects::Entry *self, uint32_t frame, int32_t x, int32_t y);
int32_t CC_THISCALL S4R_CEffects_Entry_SetTarget(CEffects::Entry *self, int32_t x, int32_t y, uint32_t flag);
uint32_t CC_STDCALL S4R_CEffects_Entry_DirectionCode(float a, float b);
uint32_t CC_FASTCALL S4R_IntegerSqrt(uint32_t value);
uint32_t CC_THISCALL S4R_CEffects_AddEntry(CEffects *self, uint32_t frame, int32_t x, int32_t y);

#endif
