/*
 * LobbyCommon.cpp - the code the five lobby screens share (see LobbyCommon.hpp). RunFrame is the Run function of the
 * lobby states (the same code as the Add-On campaign screens' RunFrame, AOCampaignCommon.cpp).
 */
#include "msvc6.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/states/lobby/LobbyCommon.hpp"

namespace game::states::lobby {

/* the Run function of a lobby state (MultiplayerType 0x4D4450, MapSettings, LoadMP, GameSettings, Connect) */
bool RunFrame(uint8_t &initFlag, DWORD &lastRender)
{
    if (!(initFlag & 1)) {
        initFlag |= 1;
        lastRender = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (lastRender + LOBBY_FRAME_MS < now) {
        lastRender = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

}
