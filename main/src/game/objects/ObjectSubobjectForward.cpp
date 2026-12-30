/* game/objects/ObjectSubobjectForward.cpp - the six forwarders of 0x4268D0..0x426970. The original of each is the same code with
 * another target: mov eax,[esp+8]; mov edx,[esp+0xC]; mov ecx,[esp+4]; push eax; eax = table[edx]; push ecx;
 * ecx = [eax+0x58]; call target (thiscall, ret 8); ret. So the target gets this = the sub-object, then a, then b, and the
 * forwarder returns the target's eax. */
#include "s4.h"
#include "game/objects/ObjectSubobjectForward.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/info/SideBarRecordFill41E0B0.hpp"
#include "game/info/SideBarRecordFill436E20.hpp"
#include "game/info/SideBarRecordFill436FF0.hpp"
#include "game/roles/buildings/CTradingBuildingRole_SendSideBarInfo.hpp"
#include "game/roles/buildings/CTradingBuildingRole_FillSideBarRecord0D.hpp"
#include "game/roles/buildings/CStorageBuildingRole.hpp"

namespace {

/* the type the targets are called through: the eax they leave is the forwarder's result */
using ForwardFn = uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t);

uint32_t ForwardToSubobject(ForwardFn target, uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t object = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::simulation::CObjectList::Instance()[id]));
    const uint32_t sub = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(object) + 0x58u);
    return target(
        reinterpret_cast<void *>(static_cast<uintptr_t>(sub)), a, b);
}

} /* namespace */

uint32_t CC_CDECL S4R_ObjectForward4268D0(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t result = game::info::SideBarRecordFill41E0B0ForId(a, b, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_ObjectForward4268F0(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t result = ForwardToSubobject(reinterpret_cast<ForwardFn>(reinterpret_cast<void *>(&S4R_SideBarRecordFill_436E20)), /* 0x436E20 */
        a, b, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_ObjectForward426910(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t result = ForwardToSubobject(reinterpret_cast<ForwardFn>(reinterpret_cast<void *>(&S4R_SideBarRecordFill_436FF0)), /* 0x436FF0 */
        a, b, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_ObjectForward426930(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t result = ForwardToSubobject(reinterpret_cast<ForwardFn>(reinterpret_cast<void *>(&game::roles::buildings::S4R_CTradingBuildingRole_SendSideBarInfo)), /* 0x43D720 */
        a, b, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_ObjectForward426950(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t result = ForwardToSubobject(reinterpret_cast<ForwardFn>(reinterpret_cast<void *>(&S4R_CTradingBuildingRole_FillSideBarRecord0D)), /* 0x43D5E0 */
        a, b, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_CDECL S4R_ObjectForward426970(uint32_t a, uint32_t b, uint32_t id)
{
    const uint32_t result = ForwardToSubobject(reinterpret_cast<ForwardFn>(reinterpret_cast<void *>(&S4R_CStorageBuildingRole_SendSideBarInfo)), /* 0x43A630 */
        a, b, id);
    S4R_NO_TAIL_JUMP();
    return result;
}
