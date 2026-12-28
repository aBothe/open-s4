/* game/ai/sectors/CAISectorAI_ChooseNearestKindPosition.cpp - CAISectorAI::ChooseNearestKindPosition (0x510550, thiscall, no
 * arguments; ret 0). The name is a guess. The original, in order:
 *   1. Three searches, FindNearestKeyedEntry (0x508BB0, cdecl, six arguments, see game/ai/NearestKeyedEntry.hpp) with the player
 *      index, the kind (0x2E, 0x2F, 0x30 in turn), posX, posY and sectorNumber; each writes six dwords to its own out buffer
 *      (out[0] = the object, out[3] and out[4] = its cell's x and y, out[5] = its distance) and returns true when found.
 *   2. distance1 = 4 * out1[5] when the first search found, else 0x4000; distance2 = 2 * out2[5] when the second found, else
 *      0x4000; distance3 = out3[5] when the third found, else 0x4000. The values are read as signed.
 *   3. When distance1 < distance3 and distance1 < distance2: the first out is used. Else when distance2 < distance3: the second.
 *      Else when distance3 < 0x4000: the third. Else keyObjectId = 0 and the function returns.
 *   4. The chosen out: posX = out[3], posY = out[4], cell = posY * stride (0x7D8948) + posX, then sectorNumber is set to
 *      0x5080F0 of the OLD sectorNumber (bug of the original kept: the argument is the field before the call, not cell), and
 *      keyObjectId = out[0].
 * The out buffers of the searches that did not find are never read. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/NearestKeyedEntry.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"

namespace game::ai::sectors {

namespace {

const uintptr_t kCellStrideAddress = EXE_ADDRESS(0x007D8948u);
constexpr int32_t kNoDistance = 0x4000;
constexpr uint32_t kFirstKind = 0x2Eu;
constexpr uint32_t kSecondKind = 0x2Fu;
constexpr uint32_t kThirdKind = 0x30u;

} // namespace

/* 0x510550 (thiscall, no arguments; ret 0) */
void CAISectorAI::ChooseNearestKindPosition()
{
    const uint32_t playerIndex = PlayerIndex();
    uint32_t firstOut[6] = {};
    uint32_t secondOut[6] = {};
    uint32_t thirdOut[6] = {};
    const bool firstFound = S4R_FindNearestKeyedEntry(playerIndex, kFirstKind, posX, posY, sectorNumber, firstOut) != 0;
    const bool secondFound = S4R_FindNearestKeyedEntry(playerIndex, kSecondKind, posX, posY, sectorNumber, secondOut) != 0;
    const bool thirdFound = S4R_FindNearestKeyedEntry(playerIndex, kThirdKind, posX, posY, sectorNumber, thirdOut) != 0;

    const int32_t firstDistance = firstFound ? static_cast<int32_t>(4u * firstOut[5]) : kNoDistance;
    const int32_t secondDistance = secondFound ? static_cast<int32_t>(2u * secondOut[5]) : kNoDistance;
    const int32_t thirdDistance = thirdFound ? static_cast<int32_t>(thirdOut[5]) : kNoDistance;

    /* applies one search's out buffer: the position, the cell, the sector number and the key */
    auto applyChoice = [this](const uint32_t *choice) {
        posX = choice[3];
        posY = choice[4];
        const uint32_t stride = *reinterpret_cast<const uint32_t *>(kCellStrideAddress);
        cell = stride * posY + posX;
        /* bug of the original kept: 0x5080F0 gets the sector number that is stored before the call, not the cell */
        sectorNumber = S4R_AIMapCell_RecordLow(sectorNumber);
        keyObjectId = choice[0];
    };

    if (firstDistance < thirdDistance && firstDistance < secondDistance)
        applyChoice(firstOut);
    else if (secondDistance < thirdDistance)
        applyChoice(secondOut);
    else if (thirdDistance < kNoDistance)
        applyChoice(thirdOut);
    else
        keyObjectId = 0;
}

} // namespace game::ai::sectors

/* 0x510550 (thiscall, no arguments; ret 0): thunk to CAISectorAI::ChooseNearestKindPosition */
void CC_THISCALL S4R_CAISectorAI_ChooseNearestKindPosition(game::ai::sectors::CAISectorAI *self)
{
    self->ChooseNearestKindPosition();
}
