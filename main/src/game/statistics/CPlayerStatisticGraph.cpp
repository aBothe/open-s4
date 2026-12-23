/* game/statistics/CPlayerStatisticGraph.cpp - 0x569E20 (dialog 0x4B) and 0x56B600 (dialog 0x1C). The axis marks (0x569D50, 0x56B530),
   the LineDDA callbacks (0x56A960, 0x56C140) and the rescale redraws (0x56AE30, 0x56C4F0) stay original and are used by address. */
#include "s4.h"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/statistics/CStatisticCurve.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"

namespace game::statistics {

void CPlayerStatisticGraph::Draw(const Panel &panel)
{
    engine::IGuiEngine::Current()->EraseOwnerImage(panel.dialog, panel.image);
    int32_t rect[4];
    engine::IGuiEngine::Current()->LockOwnerImage(panel.dialog, panel.image, rect, &pixels, &pitch);
    int32_t seen = 0;
    if (pixels != nullptr) {
        pitch >>= 1;
        reinterpret_cast<void (CC_CDECL *)()>(panel.axisMarks)();
        const uint32_t white = engine::IGfxEngine::ConvertRgbToHicol(0xFF, 0xFF, 0xFF);

        CStatisticArchive &archive = CStatisticArchive::Instance();
        const int32_t shown = mode; /* the mode is read once, before the loop over the players */
        const uint8_t *table = nullptr;
        const int32_t *newest = nullptr;
        const int32_t *samples = nullptr;
        switch (shown) {
        case 0: table = archive.tableA; newest = &archive.head0C; samples = &archive.head10; break;
        case 1: table = archive.tableB; newest = &archive.head20; samples = &archive.head24; break;
        case 2: table = archive.tableC; newest = &archive.head34; samples = &archive.head38; break;
        }
        if (table != nullptr && *newest >= 0) {
            for (int32_t i = 0; i < playerCount; ++i) {
                const int32_t player = players[i];
                if (visible[i] == 0)
                    continue;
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
                curve.height = reinterpret_cast<const float *>(panel.height);
                curve.plotProc = reinterpret_cast<const void *>(panel.plotProc);
                curve.dialog = panel.dialog;
                curve.labelCtrl = reinterpret_cast<const int32_t *>(panel.labels) + 3 * i;
                curve.largest = &seen;
                curve.Draw(shown == 1, shown == 0 ? &largest : nullptr);
            }
        }
    }
    engine::IGuiEngine::Current()->UnlockOwnerImage(panel.dialog, panel.image);
    if (rescale != 0) {
        rescale = 0;
        largest = static_cast<float>(seen);
        if (seen < 10)
            largest = 10.0f;
        reinterpret_cast<void (CC_CDECL *)()>(panel.redraw)();
    }
}

/* 0x569E20 */
void CPlayerStatisticGraph::Draw4B()
{
    static const Panel panel = {0x4B, 0x5EF, 0x006617BC, 0x00602AEC, 0x00569D50, 0x0056A960, 0x0056AE30};
    Draw(panel);
}

/* 0x56B600 */
void CPlayerStatisticGraph::Draw1C()
{
    static const Panel panel = {0x1C, 0x61B, 0x0066185C, 0x00602BC8, 0x0056B530, 0x0056C140, 0x0056C4F0};
    Draw(panel);
}

} /* namespace game::statistics */

void CC_CDECL S4R_CPlayerStatisticGraph_Draw4B()
{
    game::statistics::CPlayerStatisticGraph::Panel4B().Draw4B();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CPlayerStatisticGraph_Draw1C()
{
    game::statistics::CPlayerStatisticGraph::Panel1C().Draw1C();
    S4R_NO_TAIL_JUMP();
}
