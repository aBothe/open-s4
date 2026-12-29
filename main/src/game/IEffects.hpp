/* game/IEffects.hpp - the primary interface of CEffects (vtable 0x5D6F74, 26 slots, all thiscall). GfxEngine gets the object
 * through SetEffectSystemInterfacePtr and calls it, so the slot order is fixed. Namespace game. */
#ifndef S4R_IEFFECTS_HPP
#define S4R_IEFFECTS_HPP

#include <stdint.h>

namespace game {

class IEffects {
public:
    virtual void SetLimits(int32_t firstLimit, int32_t secondLimit, int32_t thirdLimit, int32_t fourthLimit, int32_t fifthLimit) = 0; /* 0: 0x4A30D0, ret 0x14 */
    virtual uint32_t UpdateCells(int32_t pos) = 0; /* 1: 0x4A3180, ret 4 */
    virtual uint32_t PopRing() = 0; /* 2: 0x4A32D0, ret 0 */
    virtual void ReleaseMember() = 0; /* 3: 0x4A33A0, ret 0 */
    virtual int32_t PlaceResourceEntry(int32_t resource, int32_t soundIdArgument, int32_t x, int32_t y, int32_t tickOffset, int32_t frameOverride, int32_t flag) = 0; /* 4: 0x4A3750, ret 0x1C */
    virtual int32_t PlaceSettlerEntry(int32_t job, int32_t soundIdArgument, int32_t x, int32_t y, int32_t record, int32_t tickOffset) = 0; /* 5: 0x4A3960, ret 0x18 */
    virtual int32_t FillFreeHeadSpan(uint32_t fillArgument1, uint32_t fillArgument2, uint32_t fillArgument3, uint32_t addedTicks, uint32_t fillArgument5, uint32_t fillArgument6) = 0; /* 6: 0x4A3800, ret 0x18 */
    virtual int32_t PlaceMoveEntry(uint32_t from, uint32_t to, int32_t tickOffset) = 0; /* 7: 0x4A3870, ret 0xC */
    virtual int32_t PlaceEntry(int32_t animalType, int32_t soundIdArgument, int32_t mapX, int32_t mapY, int32_t directionArgument, int32_t tickOffset) = 0; /* 8: 0x4A38F0, ret 0x18 */
    virtual void ReleaseEntry(int32_t index) = 0; /* 9: 0x4A39E0, ret 4 */
    virtual uint32_t AddEntry(uint32_t frame, int32_t x, int32_t y) = 0; /* 10: 0x4A3A50, ret 0xC */
    virtual void SetEntryFrame(int32_t index, int32_t frame) = 0; /* 11: 0x4A3AB0, ret 8 */
    virtual int32_t ReadFrameCount(int32_t index) = 0; /* 12: 0x4A3B40, ret 4 */
    virtual void SampleEntry(int32_t index, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) = 0; /* 13: 0x4A3B50, ret 0x14 */
    virtual void SetEntryScale(int32_t index, int32_t value) = 0; /* 14: 0x4A3C10, ret 8 */
    virtual int32_t RefillEntry(int32_t index, int32_t targetX, int32_t targetY, uint32_t flag) = 0; /* 15: 0x4A3C60, ret 0x10 */
    virtual uint8_t GetEntryDirection(int32_t index) = 0; /* 16: 0x4A3CB0, ret 4 */
    virtual void SetEntryDirection(int32_t index, int32_t value) = 0; /* 17: 0x4A3CE0, ret 8 */
    virtual int32_t ReadEntryValue(int32_t index) = 0; /* 18: 0x4A3D50, ret 4 */
    virtual void WriteEntryValue(int32_t index, int32_t value) = 0; /* 19: 0x4A3D30, ret 8 */
    virtual int32_t FillFromFreeHead(uint32_t newId, uint32_t index, uint32_t flag) = 0; /* 20: 0x4A3D60, ret 0xC */
    virtual void SetPartnerPair(uint32_t index, int32_t pairScreenX, int32_t pairScreenY) = 0; /* 21: 0x4A3DE0, ret 0xC */
    virtual void RefillFromPartner(uint32_t index) = 0; /* 22: 0x4A3E20, ret 4 */
    virtual uint8_t TakePartnerFlag(uint32_t index) = 0; /* 23: 0x4A3EA0, ret 4 */
    virtual void SweepCellsFromCursor() = 0; /* 24: 0x4A3EE0, ret 0 */
    virtual int32_t ReturnZero(int32_t arg) = 0; /* 25: 0x4A3530, ret 4 */
};

} /* namespace game */

#endif
