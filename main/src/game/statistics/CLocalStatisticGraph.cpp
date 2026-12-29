/* game/statistics/CLocalStatisticGraph.cpp - 0x5687D0: the graph of panel dialog 0x4C. The axis lines (0x568700, DrawAxisMarks) and the
   rescale redraw (0x569260, RedrawRescaled) are members; the LineDDA callback (0x5691F0, PlotPoint) is a member too, and the axis
   marks use CStatisticCurve::DrawAxisMarks. */
#include "s4.h"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/statistics/CStatisticCurve.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"

namespace game::statistics {

namespace {

/* 0x5C71E0: the float 1.0 */
const float kOneFloat = 0x1.0000000000000p+0f;
const float &ConstantOne() { return kOneFloat; }
const float &PanelGraphWidth() { return GAME_VAR(const float, 0x006029F8u); }  /* 299.0f, the width of the panel graphs */
/* 0x602A08: 1/15 as a float */
const float kLabelColumnScale = 0x1.1111120000000p-4f;
const float &LabelColumnScale() { return kLabelColumnScale; }

} /* namespace */

/* 0x5692C0 (cdecl, no arguments; ret 0). The mode 0, 1 or 2 picks the texts of the controls 0x5C6, 0x5C7 and 0x5C8 of dialog 0x4C: the
 * format 0x661570 and the literal 0x62CC10, then the text of the mode (0x39D, 0x3A0 and 0x39F, or 0x3A1 and 0x39E for modes 1 and 2:
 * the second is for control 0x5C7 and the third for 0x5C8). Then labelColumn = 15 and xScale = 299 * (1/15). */
void CLocalStatisticGraph::SetModeTexts()
{
    constexpr int DIALOG = 0x4C;
    const char *const zeroText = game::GuiStrings::Zero();
    const char *const literal = game::GuiStrings::Space();
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    resources::CTextManager *const texts = resources::CTextManager::Current();
    switch (mode) {
    case 0:
        gui->SetText(DIALOG, 0x5C6, zeroText);
        gui->SetText(DIALOG, 0x5C7, literal);
        gui->SetText(DIALOG, 0x5C8, texts->GetText(0x39D));
        break;
    case 1:
        gui->SetText(DIALOG, 0x5C6, zeroText);
        gui->SetText(DIALOG, 0x5C7, texts->GetText(0x3A0));
        gui->SetText(DIALOG, 0x5C8, texts->GetText(0x39F));
        break;
    case 2:
        gui->SetText(DIALOG, 0x5C6, zeroText);
        gui->SetText(DIALOG, 0x5C7, texts->GetText(0x3A1));
        gui->SetText(DIALOG, 0x5C8, texts->GetText(0x39E));
        break;
    default:
        return;
    }
    labelColumn = 15;
    xScale = static_cast<float>(PanelGraphWidth() * LabelColumnScale());
}

/* 0x569220 (cdecl, no arguments; ret 0): nothing when the text manager pointer at 0xA32A3C is null */
void CLocalStatisticGraph::SetHeaderTexts()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(0x4C, 0x5C5, game::GuiStrings::Zero());
    gui->SetText(0x4C, 0x5C9, game::GuiStrings::Space());
}

/* 0x568700 (cdecl, no arguments; ret 0): the axis marks, drawn with LineDDA (GDI32, IAT 0x5C10F4) through the plotter 0x5691F0 (stdcall,
 * ret 0xC). The colour is the word of ConvertRgbToHicol (50, 100, 50). Vertical lines: x = 20, 40, ... from y = 0 to (int)179, while
 * (299 + 1) > x. Horizontal lines: y = 20, 40, ... from x = 0 to (int)299, while y < 179. The entry tests are (299 + 1) > 20 and 20 < 179.
 * The three constants are integers, so the float compares are exact. */
void CLocalStatisticGraph::DrawAxisMarks()
{
    const float width = PanelGraphWidth(); /* 299 */
    CStatisticCurve::DrawAxisMarks(width, Height(), reinterpret_cast<const void *>(&S4R_CLocalStatisticGraph_PlotPoint));
}

/* 0x5691F0 (stdcall, three arguments, ret 0xC; the LineDDA callback). The pixel (x, y) gets the colour word when y > 0 (the original's
 * jle). The pitch is the locked image's, in pixels (the global at 0xA30CE0 is the pitch field, 0xA30CE4 the pixels). */
void CLocalStatisticGraph::PlotPoint(int32_t x, int32_t y, uint16_t colour)
{
    if (y <= 0)
        return;
    CLocalStatisticGraph &graph = Instance();
    graph.pixels[static_cast<int32_t>(graph.pitch) * y + x] = colour;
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
                         : "m"(Height()), "m"(ConstantOne()),
                           "m"(Instance().largest)
                         : "cc", "memory");
    char buf[0x40];
    /* ftol (truncation toward zero) of the largest value, which is at least 10 */
    const int32_t value = static_cast<int32_t>(Instance().largest);
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentD(), value);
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
            engine::IGfxEngine::Current()->GetPlayerColor(static_cast<int>(::game::CPlayerManager::Info(player).colour), rgb);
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
            curve.height = &Height();
            curve.plotProc = reinterpret_cast<const void *>(&S4R_CLocalStatisticGraph_PlotPoint);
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

/* 0x5691F0 (stdcall, three arguments, ret 0xC) */
void CC_STDCALL S4R_CLocalStatisticGraph_PlotPoint(int32_t x, int32_t y, uint16_t colour)
{
    game::statistics::CLocalStatisticGraph::PlotPoint(x, y, colour);
    S4R_NO_TAIL_JUMP();
}
