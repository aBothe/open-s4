/* game/ai/CAIShaman.hpp - CAIShaman (RTTI name in the exe; the vtable of the original is 0x5F74DC; namespace game::ai::darktribe):
   the shaman's searches. A real C++ class: no base and not final (clang warns about virtual in a final root class). The virtual slots, in the
   original's order: 0 Search (0x514100, thiscall, five stack arguments, ret 0x14), 1 SearchByMask (0x514360, four stack arguments,
   ret 0x10), 2 NearestObject (0x5143C0, three stack arguments, ret 0xC), 3 FindNearby (0x5144C0, three stack arguments, ret 0xC).
   The vptr at +0x00 is the compiler's; SetVtableOnly stores it (the original code's store of 0x5F74DC is redirected to it). */
#ifndef S4R_CAISHAMAN_HPP
#define S4R_CAISHAMAN_HPP

#include "msvc6.h"

/* hook thunk of game::ai::darktribe::CAIShaman::SetVtableOnly (0x00514600) */
void CC_CDECL S4R_CAIShaman_SetVtableOnly();

namespace game::ai::darktribe {

/* the fields the rebuilt functions use (partial: the size of the object is not known yet; the names are guesses from the code) */
class CAIShaman {
public:
    /* the constructor that keeps every field: SetVtableOnly places it over the object to store the vptr and nothing else */
    struct KeepFields {};
    explicit CAIShaman(KeepFields) {}

    /* the global object (0x807048 in the original; moved into this storage, see MovedGlobals.cpp) */
    static CAIShaman &Instance()
    {
        alignas(4) static uint8_t storage[0x1C]{};
        static_assert(sizeof(CAIShaman) == sizeof storage, "CAIShaman size");
        return reinterpret_cast<CAIShaman &>(storage);
    }

    /* 0x00514600 (cdecl, no arguments; ret 0): stores the vptr at Instance(), and nothing else */
    static void SetVtableOnly();

    int32_t kind;            /* +0x04: the kind of the last search (slot 0, 0x514100) */
    uint32_t team;           /* +0x08: the team table entry of the kind (0x8076DC) */
    uint32_t mask;           /* +0x0C: the search mask of the kind (0x807724) */
    int32_t startX;          /* +0x10: the start position x (read from the caller) */
    int32_t startY;          /* +0x14: the start position y */
    int32_t startCell;       /* +0x18: the cell record low word of the start position (0x5080F0) */

    /* virtual slots 0 to 3, in the original's order (declaration order is slot order) */
    virtual bool Search(uint32_t kind, uint32_t flags, int32_t *xp, int32_t *yp, uint32_t anyCell);                         /* slot 0, 0x514100 */
    __attribute__((noinline)) virtual bool SearchByMask(uint32_t kind, uint32_t radius, int32_t *x, int32_t *y);            /* slot 1, 0x514360 (the object is not read) */
    __attribute__((noinline)) virtual uint32_t NearestObject(int32_t *x0p, int32_t *y0p, uint32_t kind);                    /* slot 2, 0x5143C0 (the object is not read) */
    __attribute__((noinline)) virtual uint32_t FindNearby(int32_t *xp, int32_t *yp, uint32_t kind);                         /* slot 3, 0x5144C0 (the object is not read) */

    int32_t BlockScore(int32_t x, int32_t y);                                                     /* 0x514000 (ret 8) */
    void ScanChain(uint32_t kind, uint32_t key, int32_t *xOut, int32_t *yOut, int32_t *bestScore, uint32_t anyCell); /* 0x514070 (ret 0x18) */

private:
    bool SearchSteps(int32_t sel, uint32_t flags, uint32_t anyCell, int32_t &x, int32_t &y);      /* part of 0x514100 */
    void NearestOfSubKind(int32_t sel, int32_t &x, int32_t &y);                                   /* part of 0x514100 */
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CAIShaman, kind) == 0x04, "CAIShaman::kind");
static_assert(offsetof(CAIShaman, team) == 0x08, "CAIShaman::team");
static_assert(offsetof(CAIShaman, mask) == 0x0C, "CAIShaman::mask");
static_assert(offsetof(CAIShaman, startX) == 0x10, "CAIShaman::startX");
static_assert(offsetof(CAIShaman, startY) == 0x14, "CAIShaman::startY");
static_assert(offsetof(CAIShaman, startCell) == 0x18, "CAIShaman::startCell");
#pragma clang diagnostic pop

} /* namespace game::ai::darktribe */

/* hook entry points (CAIShaman.cpp) */
bool CC_THISCALL S4R_CAIShaman_Slot0(void *self, uint32_t kind, uint32_t flags, int32_t *xp, int32_t *yp, uint32_t anyCell); /* 0x514100 (slot 0, ret 0x14) */
bool CC_THISCALL S4R_CAIShaman_SearchByMask(void *self, uint32_t kind, uint32_t radius, int32_t *x, int32_t *y); /* 0x514360 (slot 1, ret 0x10) */
uint32_t CC_THISCALL S4R_CAIShaman_NearestObject(void *self, int32_t *x0p, int32_t *y0p, uint32_t kind);             /* 0x5143C0 (slot 2, ret 0xC) */
int32_t CC_THISCALL S4R_CAIShaman_BlockScore(void *self, int32_t x, int32_t y);                                    /* 0x514000 (ret 8) */
uint32_t CC_THISCALL S4R_CAIShaman_FindNearby(void *self, int32_t *xp, int32_t *yp, uint32_t kind);                /* 0x5144C0 (slot 3, ret 0xC) */
void CC_THISCALL S4R_CAIShaman_ScanChain(void *self, uint32_t kind, uint32_t key, int32_t *xOut, int32_t *yOut, int32_t *bestScore, uint32_t anyCell); /* 0x514070 (ret 0x18) */

/* the callees the searches used to reach through FUN macros, now rebuilt (CAIShaman.cpp) */
uint32_t CC_THISCALL S4R_AINode_KindLink(void *node, uint32_t kind);  /* 0x49A9A0 (ret 4) */
uint32_t CC_THISCALL S4R_CAIShaman_SubKindScore(void *obj);           /* 0x431AF0 (ret 0) */

#endif
