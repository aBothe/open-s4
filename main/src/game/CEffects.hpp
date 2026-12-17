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

    /* 0x4A3590 (thiscall, one argument, ret 4): links the entry at this + 0x41B0 + index * 60 into the grid cell of its
       position (x at +0x10, y at +0x14; cell = (y >> 4) * 64 + (x >> 4), the word table at +0x20B0). On first use the
       entry's in-use byte is set and its +0x34 dword takes the global at 0x650074. The entry is put at the head of the
       cell's list: +0x38 is the previous index, +0x3A the next index. */
    void LinkEntry(int32_t index);

    /* 0x4A3600 (thiscall, one argument, ret 4): the inverse of LinkEntry: takes the entry at this + 0x41B0 + index * 60 out
       of its cell's list (the grid word at +0x20B0 when it is the head) and clears its +0x38 and +0x3A links. */
    void UnlinkEntry(int32_t index);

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
};

/* the hook entries (thiscall) */
int32_t CC_THISCALL S4R_CEffects_ReadTable441B8(CEffects *self, int32_t index);
int32_t CC_THISCALL S4R_CEffects_ReadTable401B0(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_LinkEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_UnlinkEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_ReleaseMember(CEffects *self);
void CC_THISCALL S4R_CEffects_FreeEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_ReleaseEntry(CEffects *self, int32_t index);
void CC_THISCALL S4R_CEffects_Entry_Fill(CEffects::Entry *self, int32_t a1, int32_t a2, int32_t x, int32_t y, int32_t a5, int32_t a6);
void CC_THISCALL S4R_CEffects_Entry_FillResource(CEffects::Entry *self, int32_t resource, uint8_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, uint8_t flag);
void CC_THISCALL S4R_CEffects_Entry_FillSettler(CEffects::Entry *self, int32_t job, uint8_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_Entry_FillMove(CEffects::Entry *self, uint32_t from, uint32_t to, int32_t tickOffset);
int32_t CC_THISCALL S4R_CEffects_PlaceEntry(CEffects *self, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6);
int32_t CC_THISCALL S4R_CEffects_PlaceResourceEntry(CEffects *self, int32_t resource, int32_t a2, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag);
int32_t CC_THISCALL S4R_CEffects_PlaceSettlerEntry(CEffects *self, int32_t job, int32_t a2, int32_t x, int32_t y, int32_t record, int32_t tickOffset);
int32_t CC_THISCALL S4R_CEffects_PlaceMoveEntry(CEffects *self, uint32_t from, uint32_t to, int32_t tickOffset);
void CC_THISCALL S4R_CEffects_SetLimits(CEffects *self, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5);

#endif
