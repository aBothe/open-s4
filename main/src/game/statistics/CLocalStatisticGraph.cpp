/* game/statistics/CLocalStatisticGraph.cpp - 0x5687D0: the graph of panel dialog 0x4C. The axis lines (0x568700, DrawAxisMarks) and the
   rescale redraw (0x569260, RedrawRescaled) are members; the LineDDA callback (0x5691F0) stays original and is used by address. */
#include "s4.h"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/statistics/CStatisticCurve.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "resources/CTextManager.hpp"

namespace game::statistics {

/* 0x5692C0 (cdecl, no arguments; ret 0). The mode 0, 1 or 2 picks the texts of the controls 0x5C6, 0x5C7 and 0x5C8 of dialog 0x4C: the
 * format 0x661570 and the literal 0x62CC10, then the text of the mode (0x39D, 0x3A0 and 0x39F, or 0x3A1 and 0x39E for modes 1 and 2:
 * the second is for control 0x5C7 and the third for 0x5C8). Then labelColumn = 15 and xScale = 299 * (1/15). */
void CLocalStatisticGraph::SetModeTexts()
{
    constexpr int DIALOG = 0x4C;
    const char *const format = reinterpret_cast<const char *>(0x00661570);
    const char *const literal = reinterpret_cast<const char *>(0x0062CC10);
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    resources::CTextManager *const texts = resources::CTextManager::Current();
    switch (mode) {
    case 0:
        gui->SetText(DIALOG, 0x5C6, format);
        gui->SetText(DIALOG, 0x5C7, literal);
        gui->SetText(DIALOG, 0x5C8, texts->GetText(0x39D));
        break;
    case 1:
        gui->SetText(DIALOG, 0x5C6, format);
        gui->SetText(DIALOG, 0x5C7, texts->GetText(0x3A0));
        gui->SetText(DIALOG, 0x5C8, texts->GetText(0x39F));
        break;
    case 2:
        gui->SetText(DIALOG, 0x5C6, format);
        gui->SetText(DIALOG, 0x5C7, texts->GetText(0x3A1));
        gui->SetText(DIALOG, 0x5C8, texts->GetText(0x39E));
        break;
    default:
        return;
    }
    labelColumn = 15;
    xScale = static_cast<float>(*reinterpret_cast<const float *>(0x006029F8) * *reinterpret_cast<const float *>(0x00602A08));
}

/* 0x569220 (cdecl, no arguments; ret 0): nothing when the text manager pointer at 0xA32A3C is null */
void CLocalStatisticGraph::SetHeaderTexts()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x4C, 0x5C5, reinterpret_cast<const char *>(0x00661570));
    gui->SetText(0x4C, 0x5C9, reinterpret_cast<const char *>(0x0062CC10));
}

/* 0x568700 (cdecl, no arguments; ret 0): the axis marks, drawn with LineDDA (GDI32, IAT 0x5C10F4) through the plotter 0x5691F0 (stdcall,
 * ret 0xC). The colour is the word of ConvertRgbToHicol (50, 100, 50). Vertical lines: x = 20, 40, ... from y = 0 to (int)179, while
 * (299 + 1) > x. Horizontal lines: y = 20, 40, ... from x = 0 to (int)299, while y < 179. The entry tests are (299 + 1) > 20 and 20 < 179.
 * The three constants are integers, so the float compares are exact. */
void CLocalStatisticGraph::DrawAxisMarks()
{
    const uint32_t colour = engine::IGfxEngine::ConvertRgbToHicol(0x32, 0x64, 0x32);
    const float width  = *reinterpret_cast<const float *>(0x006029F8u); /* 299 */
    const float height = *reinterpret_cast<const float *>(0x006029FCu); /* 179 */
    const float unit   = *reinterpret_cast<const float *>(0x005C71E0u); /* 1 */
    const float origin = *reinterpret_cast<const float *>(0x005F4CC4u); /* 20 */
    auto lineDDA = reinterpret_cast<int(CC_STDCALL *)(int, int, int, int, void *, uint32_t)>(IAT_PTR(0x005C10F4u));
    void *const plot = reinterpret_cast<void *>(0x005691F0u);
    if (width + unit > origin) {
        int x = 20;
        do {
            lineDDA(x, 0, x, static_cast<int32_t>(height), plot, colour);
            x += 20;
        } while (width + unit > static_cast<float>(x));
    }
    if (origin < height) {
        int y = 20;
        do {
            lineDDA(0, y, static_cast<int32_t>(width), y, plot, colour);
            y += 20;
        } while (static_cast<float>(y) < height);
    }
}

// Origin (inferred): compiler-generated from ordinary C++: fld/fsub/fdiv/fstp, _ftol and wsprintf in 0x569260
// Float to int: _ftol truncation
/* 0x569260 (cdecl, no arguments; ret 0): the rescale redraw. yScale = (179 - 1) / largest is computed on the x87 stack (fld, fsub, fdiv)
 * and stored as a float (fstp), as the original does; then the text (int)largest goes to control 0x5C4 of dialog 0x4C through the format
 * 0x65D96C (wsprintfA), and the graph is drawn again (0x5691E0 jumps to Draw). */
void CLocalStatisticGraph::RedrawRescaled()
{
    __asm__ __volatile__("flds %1\n\t"
                         "fsubs %2\n\t"
                         "fdivs %3\n\t"
                         "fstps %0"
                         : "=m"(Instance().yScale)
                         : "m"(*reinterpret_cast<const float *>(0x006029FCu)), "m"(*reinterpret_cast<const float *>(0x005C71E0u)),
                           "m"(Instance().largest)
                         : "cc", "memory");
    char buf[0x40];
    /* ftol (truncation toward zero) of the largest value, which is at least 10 */
    const int32_t value = static_cast<int32_t>(Instance().largest);
    ((int(CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1900u))(buf, reinterpret_cast<const char *>(0x0065D96Cu), value);
    engine::IGuiEngine::Current()->SetText(0x4C, 0x5C4, buf);
    Instance().Draw();
}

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
        DrawAxisMarks();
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
        RedrawRescaled();
    }
}

} /* namespace game::statistics */

void CC_CDECL S4R_CLocalStatisticGraph_Draw()
{
    game::statistics::CLocalStatisticGraph::Instance().Draw();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CLocalStatisticGraph_SetModeTexts()
{
    game::statistics::CLocalStatisticGraph::Instance().SetModeTexts();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CLocalStatisticGraph_SetHeaderTexts()
{
    game::statistics::CLocalStatisticGraph::SetHeaderTexts();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CLocalStatisticGraph_DrawAxisMarks()
{
    game::statistics::CLocalStatisticGraph::DrawAxisMarks();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CLocalStatisticGraph_RedrawRescaled()
{
    game::statistics::CLocalStatisticGraph::RedrawRescaled();
    S4R_NO_TAIL_JUMP();
}
