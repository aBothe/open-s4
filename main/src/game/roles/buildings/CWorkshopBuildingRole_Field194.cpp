/* CWorkshopBuildingRole_Field194.cpp - CWorkshopBuildingRole (CWorkshopBuildingRole.hpp): 0x4435F0 (IsKindSetInField194). The
   other kindShares helpers (0x4435D0, 0x443400) are in CWorkshopBuildingRole.cpp. */
#include "engine/ExeImage.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"

namespace game {
namespace roles {
namespace buildings {

/* 0x4435F0 (thiscall, one stack argument: the kind; ret 4; returns al): true when the table 0x629460 holds the kind at an index
   whose byte of kindShares is not zero, else false. The table has five dwords (0x629460 to 0x629474). */
bool CWorkshopBuildingRole::IsKindSetInField194(int32_t kind)
{
    for (int32_t index = 0; index < 5; ++index) {
        if (reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x00629460))[index] == static_cast<uint32_t>(kind) && kindShares[index] != 0)
            return true;
    }
    return false;
}

}
}
}

/* the hook thunk is in the global namespace, as the other thunks of CWorkshopBuildingRole (declared in the header) */
uint8_t CC_THISCALL S4R_CWorkshopBuildingRole_IsKindSetInField194(game::roles::buildings::CWorkshopBuildingRole *self, int32_t kind)
{
    const uint8_t result = self->IsKindSetInField194(kind) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}
