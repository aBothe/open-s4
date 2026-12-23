/* game/statistics/CLocalStatisticGraph.cpp - 0x5687D0: the graph of panel dialog 0x4C. The axis lines (0x568700), the LineDDA callback
   (0x5691F0) and the rescale redraw (0x569260) stay original and are used by address. */
#include "s4.h"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/statistics/CStatisticCurve.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"

namespace game::statistics {

void CLocalStatisticGraph::Draw()
{
    constexpr int DIALOG = 0x4C;
    constexpr int IMAGE = 0x5BF;
    static const int32_t LABEL = 0x5C3;

    engine::IGuiEngine::Current()->EraseOwnerImage(DIALOG, IMAGE);
    int32_t rect[4];
    engine::IGuiEngine::Current()->LockOwnerImage(DIALOG, IMAGE, rect, &pixels, &pitch);
    int32_t seen = 0;
    if (pixels != nullptr) {
        pitch >>= 1;
        ((void (CC_CDECL *)())0x00568700)(); /* the axis marks */
        const uint32_t white = engine::IGfxEngine::ConvertRgbToHicol(0xFF, 0xFF, 0xFF);

        CStatisticArchive &archive = CStatisticArchive::Instance();
        const uint8_t *table = nullptr;
        const int32_t *newest = nullptr;
        const int32_t *samples = nullptr;
        switch (mode) {
        case 0: table = archive.tableA; newest = &archive.head0C; samples = &archive.head10; break;
        case 1: table = archive.tableB; newest = &archive.head20; samples = &archive.head24; break;
        case 2: table = archive.tableC; newest = &archive.head34; samples = &archive.head38; break;
        }
        if (table != nullptr && *newest >= 0) {
            const int32_t player = ::game::CPlayerManager::LocalPlayer();
            uint32_t rgb[4];
            /* IGfxEngine::GetPlayerColor (GfxEngine.dll) */
            ((bool (CC_STDCALL *)(engine::IGfxEngine *, int, uint32_t *))IAT_PTR(0x005C1190))(
                engine::IGfxEngine::Current(), static_cast<int>(::game::CPlayerManager::Info(player).colour), rgb);
            CStatisticCurve curve;
            curve.color = engine::IGfxEngine::ConvertRgbToHicol(rgb[0], rgb[1], rgb[2]);
            curve.white = white;
            curve.table = reinterpret_cast<const int32_t *>(table);
            curve.newest = newest;
            curve.samples = samples;
            curve.series = &series;
            curve.row = player * 49;
            curve.labelColumn = &labelColumn;
            curve.xScale = &xScale;
            curve.yScale = &yScale;
            curve.height = reinterpret_cast<const float *>(0x006029FC);
            curve.plotProc = reinterpret_cast<const void *>(0x005691F0);
            curve.dialog = DIALOG;
            curve.labelCtrl = &LABEL;
            curve.largest = &seen;
            curve.Draw(mode == 1, mode == 0 ? &largest : nullptr);
        }
    }
    engine::IGuiEngine::Current()->UnlockOwnerImage(DIALOG, IMAGE);
    if (rescale != 0) {
        rescale = 0;
        largest = static_cast<float>(seen);
        if (seen < 10)
            largest = 10.0f;
        ((void (CC_CDECL *)())0x00569260)();
    }
}

} /* namespace game::statistics */

void CC_CDECL S4R_CLocalStatisticGraph_Draw()
{
    game::statistics::CLocalStatisticGraph::Instance().Draw();
    S4R_NO_TAIL_JUMP();
}
