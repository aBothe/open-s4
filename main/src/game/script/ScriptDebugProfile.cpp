/**
 * @file ScriptDebugProfile.cpp
 * @brief Debug.ProfileCheckBuild (0x481880) and Debug.ProfileMiniMap (0x481940), the profiling Lua functions
 * @details
 *   Both are cdecl, no stack arguments, plain ret. The timer is util::ProfileTimer (0x18 bytes on the stack, see its header).
 *   ProfileCheckBuild stores the Lua frame's first dword at the holder global 0xA340E4 (as ReadFirstArg does), checks argument 1
 *   (S4R_LuaCheckArg, 0x47F840, with the frame as the holder), reads it as a number truncated like _ftol, and returns when it is
 *   not 0 < n < 0x53. The trace is level 2 (S4R_TraceLevel, 0x47FA70).
 *   The unnamed globals: the map width at 0x6829A8 (Landscape::Size); the Lua state at 0x7792A0 (its +0x0C is the frame).
 */

#include "msvc6.h"
#include "game/states/CStateGame_Render.hpp"
#include "util/Traces.hpp"
#include "game/script/ScriptDebugProfile.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/Landscape.hpp"
#include "util/ProfileTimer.hpp"

namespace game::script {

/* 0x481880 (cdecl, no arguments, plain ret): the first cell loop is over the square map, x and y from 0 to the width (0x6829A8), each
 * cell with FindSite427610 (x, y, player 1, kind n, mode 0). The timer covers the loops only. */
void ProfileCheckBuild()
{
    /* the Lua state at 0x7792A0 has the frame at +0x0C; its first dword is stored at 0xA340E4 (the holder's current state) */
    const uint32_t state = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(CGameScriptManager::OfGameRun()));
    const uint32_t frame = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(state + 0x0C));
    SLuaHolder::CurrentState() = reinterpret_cast<void *>(static_cast<uintptr_t>(*reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(frame))));

    /* argument 1 is checked with the frame as the holder, then read as a number and truncated */
    S4R_LuaCheckArg(reinterpret_cast<SLuaHolder *>(static_cast<uintptr_t>(frame)), 1);
    const int32_t kind = TruncateLikeFtol(lua::GetNumber(lua::Lua2C(1)));
    if (kind <= 0 || kind >= 0x53)
        return;

    const int32_t width = game::map::Landscape::Get().Size();
    util::ProfileTimer timer;
    timer.Init();
    timer.Start();
    if (width > 0) {
        for (int32_t y = 0; y < width; ++y) {
            for (int32_t x = 0; x < width; ++x) {
                game::buildings::CBuildingLists::Instance().FindSite427610(x, y, 1, kind, 0);
            }
        }
    }
    timer.Stop();
    const char *elapsed = timer.Report(0u, 3u);
    S4R_TraceLevel(2, "Debug.ProfileCheckBuild(): %s ms.", elapsed);
}

/* 0x481940 (cdecl, no arguments, plain ret): the cell count is width * width (32 bits); ten rounds of the minimap colour for each cell
 * index 0 to count - 1 (S4R_GfxMiniMapColor, fastcall: the index in ecx; the original's 0x402DD0). */
void ProfileMiniMap()
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t cells = static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(width));
    util::ProfileTimer timer;
    timer.Init();
    timer.Start();
    for (int round = 10; round != 0; --round) {
        for (int32_t cell = 0; cell < cells; ++cell) {
            S4R_GfxMiniMapColor(static_cast<unsigned>(cell));
        }
    }
    timer.Stop();
    const char *elapsed = timer.Report(0u, 3u);
    S4R_TraceLevel(2, "Debug.ProfileMiniMap(): %s ms.", elapsed);
}

} /* namespace game::script */

/* 0x481880 */
void CC_CDECL S4R_ProfileCheckBuild()
{
    game::script::ProfileCheckBuild();
    S4R_NO_TAIL_JUMP();
}

/* 0x481940 */
void CC_CDECL S4R_ProfileMiniMap()
{
    game::script::ProfileMiniMap();
    S4R_NO_TAIL_JUMP();
}
