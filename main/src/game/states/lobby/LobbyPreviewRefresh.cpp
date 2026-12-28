/* game/states/lobby/LobbyPreviewRefresh.cpp - LobbyPreviewRefresh (0x57D0B0, cdecl, no arguments, ret 0), a free function (name is a guess)
 *
 * Original: eax = the running state (the pointer at 0x7B93D4); __RTDynamicCast(state, 0, source type 0x651678 (CGameState),
 * target type 0x6525E0 (CStateLobbyGameSettings), 0). When the result is null, ret. Otherwise it tail-jumps into
 * CStateLobbyGameSettings::DrawMapPreview (0x4CF540) with the result as this. The caller at 0x578AFC ignores eax after the
 * call, so the port returns void.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_runtime.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/LobbyPreviewRefresh.hpp"

namespace {
const uintptr_t kRunningStateFromType = EXE_ADDRESS(0x00651678); /* RTTI type descriptor of CGameState (the source) */
const uintptr_t kLobbySettingsToType = EXE_ADDRESS(0x006525E0);  /* RTTI type descriptor of CStateLobbyGameSettings (the target) */
}

namespace game::states::lobby {

void LobbyPreviewRefresh()
{
    void *const cast = msvc6::RTDynamicCast(
        game::states::CGameState::Current(), 0, reinterpret_cast<const void *>(kRunningStateFromType),
        reinterpret_cast<const void *>(kLobbySettingsToType), 0);
    if (cast == nullptr)
        return;
    static_cast<CStateLobbyGameSettings *>(cast)->DrawMapPreview();
}

} /* namespace game::states::lobby */

void CC_CDECL S4R_LobbyPreviewRefresh_57D0B0(void)
{
    game::states::lobby::LobbyPreviewRefresh();
    S4R_NO_TAIL_JUMP();
}
