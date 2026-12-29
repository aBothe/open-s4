/* game/ai/CAIShaman.hpp - CAIShaman (vtable 0x5F74DC, namespace game::ai): the shaman's searches.
   Rebuilt: slot 1 (0x514360, thiscall with four stack arguments, ret 0x10: the search by the mask of a kind, see CAIShaman.cpp).
   Rebuilt: slot 2 (0x5143C0, the nearest object of a kind to a position; thiscall, three stack arguments, ret 0xC; it uses game::map::HexDistance).
   Rebuilt: slot 0 (0x514100, the search for a kind: thiscall with five stack arguments, ret 0x14, see CAIShaman.cpp), slot 3 (0x5144C0, FindNearby). */
#ifndef S4R_CAISHAMAN_HPP
#define S4R_CAISHAMAN_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"

/* hook thunk of game::ai::darktribe::CAIShaman::SetVtableOnly (0x00514600) */
void CC_CDECL S4R_CAIShaman_SetVtableOnly();

namespace game::ai::darktribe {

#define VTBL_CAIShaman  ((const void *)0x005F74DCu)

/* the fields the rebuilt functions use (partial: the size of the object is not known yet; the names are guesses from the code) */
class CAIShaman {
public:
    static inline const uint32_t kVtable = 0x005F74DCu; /* stored at +0x00 of the object */
    /* the global object (0x807048 in the original; its owner is not named in the repo) */
    static CAIShaman &Instance()
    {
        alignas(4) static uint8_t storage[0x1C]{};
        static_assert(sizeof(CAIShaman) == sizeof storage, "CAIShaman size");
        return reinterpret_cast<CAIShaman &>(storage);
    }

    /* 0x00514600 (cdecl, no arguments; ret 0): stores the vptr at Instance(), and nothing else */
    static void SetVtableOnly();
    const void *vtable;      /* +0x00 */
    int32_t kind;            /* +0x04: the kind of the last search (slot 0, 0x514100) */
    uint32_t team;           /* +0x08: the team table entry of the kind (0x8076DC) */
    uint32_t mask;           /* +0x0C: the search mask of the kind (0x807724) */
    int32_t startX;          /* +0x10: the start position x (read from the caller) */
    int32_t startY;          /* +0x14: the start position y */
    int32_t startCell;       /* +0x18: the cell record low word of the start position (0x5080F0) */

    /* the searches (vtable slots 0 to 3 and two helpers); the hook thunks S4R_CAIShaman_* below call these */
    bool Search(uint32_t kind, uint32_t flags, int32_t *xp, int32_t *yp, uint32_t anyCell);       /* 0x514100 (slot 0, ret 0x14) */
    __attribute__((noinline)) bool SearchByMask(uint32_t kind, uint32_t radius, int32_t *x, int32_t *y);                    /* 0x514360 (slot 1, ret 0x10; the object is not read) */
    __attribute__((noinline)) uint32_t NearestObject(int32_t *x0p, int32_t *y0p, uint32_t kind);                            /* 0x5143C0 (slot 2, ret 0xC; the object is not read) */
    __attribute__((noinline)) uint32_t FindNearby(int32_t *xp, int32_t *yp, uint32_t kind);                                 /* 0x5144C0 (slot 3, ret 0xC; the object is not read) */

    /* vtable slots 1 to 3 (SearchByMask, NearestObject, FindNearby): the callers use them as calls; one wrapper each
       (WrapperTrace.hpp): the vtable slot of the same number is called when S4R_WRAPPER_VIRTUAL is set */
    bool CallSearchByMask(uint32_t kind, uint32_t radius, int32_t *x, int32_t *y)
    {
        S4R_COUNT_WRAPPER(CAIShaman_SearchByMask);
        if (S4R_WRAPPER_VIRTUAL(CAIShaman_SearchByMask))
            return reinterpret_cast<bool (CC_THISCALL *)(void *, uint32_t, uint32_t, int32_t *, int32_t *)>(VFUNC(this, 1))(this, kind, radius, x, y);
        return SearchByMask(kind, radius, x, y);
    }
    uint32_t CallNearestObject(int32_t *x0p, int32_t *y0p, uint32_t kind)
    {
        S4R_COUNT_WRAPPER(CAIShaman_NearestObject);
        if (S4R_WRAPPER_VIRTUAL(CAIShaman_NearestObject))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, int32_t *, int32_t *, uint32_t)>(VFUNC(this, 2))(this, x0p, y0p, kind);
        return NearestObject(x0p, y0p, kind);
    }
    uint32_t CallFindNearby(int32_t *xp, int32_t *yp, uint32_t kind)
    {
        S4R_COUNT_WRAPPER(CAIShaman_FindNearby);
        if (S4R_WRAPPER_VIRTUAL(CAIShaman_FindNearby))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, int32_t *, int32_t *, uint32_t)>(VFUNC(this, 3))(this, xp, yp, kind);
        return FindNearby(xp, yp, kind);
    }
    int32_t BlockScore(int32_t x, int32_t y);                                                     /* 0x514000 (ret 8) */
    void ScanChain(uint32_t kind, uint32_t key, int32_t *xOut, int32_t *yOut, int32_t *bestScore, uint32_t anyCell); /* 0x514070 (ret 0x18) */

private:
    bool SearchSteps(int32_t sel, uint32_t flags, uint32_t anyCell, int32_t &x, int32_t &y);      /* part of 0x514100 */
    void NearestOfSubKind(int32_t sel, int32_t &x, int32_t &y);                                   /* part of 0x514100 */
};

static_assert(offsetof(CAIShaman, vtable) == 0x00, "CAIShaman::vtable");
static_assert(offsetof(CAIShaman, kind) == 0x04, "CAIShaman::kind");
static_assert(offsetof(CAIShaman, team) == 0x08, "CAIShaman::team");
static_assert(offsetof(CAIShaman, mask) == 0x0C, "CAIShaman::mask");
static_assert(offsetof(CAIShaman, startX) == 0x10, "CAIShaman::startX");
static_assert(offsetof(CAIShaman, startY) == 0x14, "CAIShaman::startY");
static_assert(offsetof(CAIShaman, startCell) == 0x18, "CAIShaman::startCell");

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
