/* game/objects/CTransportShip_PostTargetPoint.cpp - CTransportShip::PostTargetPointAndSwapIds (0x468B20), see CTransportShip.hpp.
   The name is a guess. The point is the position of the secondary target: for state 1 the object of objectIdAC, for state 2 the object of
   objectIdA8, each taken at +0x4C when it is of kind 8; otherwise targetPoint. Then CCart::PostPositionEvent runs with x = the low word and
   y = the high word, the two ids are swapped, ArmCargoDrain runs and drainCargoRequested is set. */
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CCart.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"

namespace {

/* the point at +0x4C of the object with the id, when the object is of kind 8; otherwise the original reads the dword at address 0x4C
   (an access violation). There is no null test, so a null object faults at 0x4C as the original does. */
uint32_t PointOfKindEightObject(uint32_t id)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || static_cast<uint8_t>(object->kind) != 8u)
        object = nullptr;
    return static_cast<uint32_t>(static_cast<const volatile game::simulation::CBuilding *>(object)->point4C);
}

} /* namespace */

/* 0x468B20 (thiscall, no arguments; ret 0). The eax at the ret is the result of ArmCargoDrain (0x468EC0), which is 0. */
uint32_t game::simulation::CTransportShip::PostTargetPointAndSwapIds()
{
    uint32_t point = targetPoint;
    if (targetIdSelector == 1 && objectIdAC != 0)
        point = PointOfKindEightObject(objectIdAC);
    if (targetIdSelector == 2 && objectIdA8 != 0)
        point = PointOfKindEightObject(objectIdA8);

    reinterpret_cast<game::simulation::CCart *>(this)->PostPositionEvent(static_cast<int32_t>(point & 0xFFFFu),
                                                                          static_cast<int32_t>(point) >> 16);
    const uint32_t previousIdAC = objectIdAC;
    objectIdAC = objectIdA8;
    objectIdA8 = previousIdAC;
    ArmCargoDrain();
    drainCargoRequested = 1;
    return 0;
}

/* hook entry of 0x468B20: thiscall, no arguments (ret 0; eax 0) */
uint32_t CC_THISCALL S4R_CTransportShip_PostTargetPointAndSwapIds(game::simulation::CTransportShip *self)
{
    const uint32_t result = self->PostTargetPointAndSwapIds();
    S4R_NO_TAIL_JUMP();
    return result;
}
