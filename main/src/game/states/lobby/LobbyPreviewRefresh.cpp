/* game/states/lobby/LobbyPreviewRefresh.cpp - LobbyPreviewRefresh (0x57D0B0, cdecl, no arguments, ret 0), a free function (name is a guess)
 *
 * Original: eax = the running state (the pointer at 0x7B93D4); __RTDynamicCast(state, 0, source type 0x651678 (CGameState),
 * target type 0x6525E0 (CStateLobbyGameSettings), 0). When the result is null, ret. Otherwise it tail-jumps into
 * CStateLobbyGameSettings::DrawMapPreview (0x4CF540) with the result as this. The caller at 0x578AFC ignores eax after the
 * call, so the port returns void.
 */
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/LobbyPreviewRefresh.hpp"

namespace game::states::lobby {

void LobbyPreviewRefresh()
{
    game::states::CGameState *const running = game::states::CGameState::Current();
    CStateLobbyGameSettings *const settings = (running != nullptr) ? running->AsLobbyGameSettings() : nullptr;
    if (settings == nullptr)
        return;
    settings->DrawMapPreview();
}

} /* namespace game::states::lobby */

void CC_CDECL S4R_LobbyPreviewRefresh_57D0B0(void)
{
    game::states::lobby::LobbyPreviewRefresh();
    S4R_NO_TAIL_JUMP();
}
