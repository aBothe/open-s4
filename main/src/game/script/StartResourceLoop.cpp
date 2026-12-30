/*
 * StartResourceLoop.cpp - the start resource loop of 0x4B2800. The argument (stdcall) is the game settings. The calls are the rebuilt CGameScriptManager::StartResources (0x47DB80).
 */
#include "game/CGameSettings.hpp"
#include "msvc6.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/StartResourceLoop.hpp"

namespace game::script {

}

/* 0x4B2800 (stdcall, one argument; ret 4). The original reloads the count from the object after each call, and reads the level,
   the two numbers and the value before it; the same here. Index i + 1 is the third number, the value the fourth argument. */
void CC_STDCALL S4R_StartResourceLoop_4B2800(void *selfPtr)
{
    using namespace game::script;
    const ::game::CGameSettings *const self = static_cast<const ::game::CGameSettings *>(selfPtr);
    if (self->m_mapData24 != 1)
        return;

    /* the loop runs over the players of the session; the count is read again each pass */
    for (uint32_t i = 0; i < static_cast<uint32_t>(self->m_sessionPlayerCount); ++i) {
        const uint32_t value = static_cast<uint32_t>(self->m_playerType[i]); /* 0 skips, 1 gives 0, n gives n - 1 */
        if (value == 0u)
            continue;
        const uint32_t fourth = (value == 1u) ? 0u : value - 1u;
        const auto level = self->m_startResourceLevel;
        const int first = self->m_startX[i];
        const int second = self->m_startY[i];
        CGameScriptManager::OfGameRun()->StartResources(level, first, second, static_cast<int>(i + 1u), static_cast<int>(fourth));
    }
}
