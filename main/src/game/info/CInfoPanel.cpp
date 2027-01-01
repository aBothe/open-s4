/**
 * @file CInfoPanel.cpp
 * @brief CInfoPanel (namespace game::info; guess): the panel refresh functions 0x55D700, 0x55D990, 0x55CB60 and the five
 *        row writers 0x554A50, 0x555E70, 0x557D70, 0x559270, 0x55A5C0 (one shared body, the ids and the dialog differ).
 */

/* game/info/CInfoPanel.cpp - the bodies of the functions listed in CInfoPanel.hpp. */
#include "game/BuildMenuDialog.hpp"
#include "game/InGameDialogState.hpp"
#include "game/MaterialTooltip.hpp"
#include "msvc6.h"
#include "game/info/CInfoPanel.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/GuiTooltips.hpp"
#include "game/GuiKindImages.hpp"
#include "engine/GuiDialog.hpp"
#include "util/BoundedText.hpp"

namespace BuildMenuDialog = game::BuildMenuDialog;

namespace game::info {

namespace {

/* the count of the table (0x7943A0), read on every pass */

/* the tables of 5 dwords (dialog 0x1A controls) and of the entries (controls), and the slider values of the entries */
/* 0x661728: the five text controls, then (0x66173C) the five slider controls */
constexpr int32_t kSliderDialogControls[10] = {
    800, 801, 802, 803, 804,
    795, 796, 797, 798, 799,
};
const int32_t *ImageControls() { return kSliderDialogControls + 5; }
const int32_t *TextControls() { return kSliderDialogControls; }
int32_t *SliderValues() { return ::game::InGameDialogState::Instance().dialog1ASliderValues; }

/* GuiEngine2 GetSliderPosition (stdcall; this, dialog, control; returns the position) */
int32_t GetSliderPosition(engine::IGuiEngine *engine, engine::GuiDialog dialog, int32_t ctrl)
{
    return engine->GetSliderPosition(dialog, ctrl);
}

} /* namespace */

/* 0x554A50 and the four siblings (cdecl, two stack arguments: index, blank; ret). Row 'index' of SBuildingMenu has
 * three signed bytes; when blank is set, all three are 0. Each value is written as "%u" to control firstCtrl + k. */
void CInfoPanel::SetRowText(int32_t index, uint8_t blank, engine::GuiDialog dialog, int32_t firstCtrl)
{
    uint32_t values[3] = {0, 0, 0};
    if (blank == 0) {
        /* bytesC of SBuildingMenu::rows[index] (0x793FC0 + 16 index); not range checked */
        const int8_t *bytes = reinterpret_cast<const int8_t *>((SBuildingMenu::Instance().rows + 0)[index].bytesC);
        values[0] = static_cast<uint32_t>(static_cast<int32_t>(bytes[0]));
        values[1] = static_cast<uint32_t>(static_cast<int32_t>(bytes[1]));
        values[2] = static_cast<uint32_t>(static_cast<int32_t>(bytes[2]));
    }
    for (int k = 0; k < 3; ++k) {
        char buf[32];
        util::FormatText(buf, "%u", values[k]);
        engine::IGuiEngine::Current()->SetText(dialog, firstCtrl + k, buf);
    }
}

/* 0x55D700 (cdecl, no arguments; ret): see CInfoPanel.hpp */
void CInfoPanel::RefreshSliders()
{
    for (int32_t i = 0; i < ::game::info::CInfoPanel::EntryCount(); ++i) {
        int32_t value = GetSliderPosition(engine::IGuiEngine::Current(), engine::GuiDialog::Dialog1A, ImageControls()[i]);
        if (value < 0) {
            value = 0;
        }
        SliderValues()[i] = value;
        char buf[32];
        util::FormatText(buf, "%u%%", static_cast<uint32_t>(value));
        engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog1A, TextControls()[i], buf);
    }
}

/* 0x55D990 (cdecl, no arguments; ret): see CInfoPanel.hpp */
void CInfoPanel::RefreshImages()
{
    if (resources::CTextManager::Current() == nullptr) {
        return;
    }
    for (int32_t i = 0; i < 5; ++i) {
        SliderValues()[i] = 0;
        engine::IGuiEngine::Current()->SetImages(engine::GuiDialog::Dialog1A, ImageControls()[i], 0x11F, 0x151);
    }
    engine::IGuiEngine::Current()->SelectControl(engine::GuiDialog::Dialog1A, 0x308, true);
}

/* 0x55CB60 (cdecl, no arguments; ret): see CInfoPanel.hpp */
void CInfoPanel::RefreshTexts()
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr) {
        return;
    }
    const char *const text = texts->GetText(0x7FA);
    engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog4D, 0x286, text);
    engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog4D, 0x29E, "I");
    engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog4D, 0x29F, "II");
}

namespace {

/* the seven rows of dialog 0x4D (CInfoPanel::RefreshCountRows): word w of row k at table + 12k + 4w, and the tooltip ids of a stat index:
   text w (0 and 1) of game::MaterialTooltip */
constexpr int32_t kCountRows = 7;
int32_t TooltipTextId(int32_t index, uint32_t w)
{
    const game::MaterialTooltip &tooltip = game::MaterialTooltip::Of(index);
    return w == 0 ? tooltip.text : tooltip.text2;
}

} /* namespace */

/* 0x55CBC0 (cdecl, no arguments; ret): see CInfoPanel.hpp. The order of the calls is the original's. */
void CInfoPanel::RefreshCountRows()
{
    for (int32_t k = 0; k < kCountRows; ++k) {
        const CEconomyGameInfo::Row &row = CEconomyGameInfo::Instance().rows[k];
        const int32_t index = static_cast<int32_t>(row.key);
        const int32_t firstValue = static_cast<int32_t>(row.sumA);
        const int32_t secondValue = static_cast<int32_t>(row.sumB);
        const CInfoPanel::CountRowControls &controls = CInfoPanel::CountRowControls::At(k);
        const int32_t ctrlA = controls.ctrlA;
        const int32_t ctrlB = controls.ctrlB;
        const int32_t imageCtrl = controls.imageCtrl;
        const int32_t fontA = firstValue > secondValue ? 1 : 2;
        const int32_t fontB = firstValue < secondValue ? 1 : 2;

        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        gui->SetFontTemplate(engine::GuiDialog::Dialog4D, ctrlA, fontA);
        gui->SetFontTemplate(engine::GuiDialog::Dialog4D, ctrlB, fontB);
        char buf[32];
        util::FormatText(buf, "%u", static_cast<uint32_t>(firstValue));
        engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog4D, ctrlA, buf);
        util::FormatText(buf, "%u", static_cast<uint32_t>(secondValue));
        engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog4D, ctrlB, buf);

        /* the image id of the stat index: GuiKindImages::MaterialImage (0x572190, cdecl, one argument) */
        const int32_t image = S4R_GuiKindImages_MaterialImage(index);
        engine::IGuiEngine::Current()->SetImages(engine::GuiDialog::Dialog4D, imageCtrl, image, 0);
        engine::IGuiEngine::Current()->SetTooltipID(engine::GuiDialog::Dialog4D, imageCtrl, TooltipTextId(index, 0), TooltipTextId(index, 1));
    }
}

/* 0x55CD00 (GuiDialogProc of dialog 0x4D; see CInfoPanel.hpp): the shared shape of RefreshingDialogProc. */
bool CInfoPanel::DialogProc(int32_t event, int32_t ctrl, int32_t param)
{
    return RefreshingDialogProc(event, ctrl, param, [] {
        RefreshTexts();
        RefreshCountRows();
    });
}

} /* namespace game::info */

/* the hook entry points: each row writer passes its own dialog and first control */
void CC_CDECL S4R_CInfoPanel_RowDialog9(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, BuildMenuDialog::Basic, 0x18E);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog11(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, BuildMenuDialog::Food, 0x1CB);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog10(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, BuildMenuDialog::Metal, 0x1F6);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog13(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, BuildMenuDialog::Military, 0x212);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog12(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, BuildMenuDialog::Transport, 0x237);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RefreshSliders()
{
    game::info::CInfoPanel::RefreshSliders();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RefreshImages()
{
    game::info::CInfoPanel::RefreshImages();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RefreshTexts()
{
    game::info::CInfoPanel::RefreshTexts();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RefreshCountRows()
{
    game::info::CInfoPanel::RefreshCountRows();
    S4R_NO_TAIL_JUMP();
}

bool CC_CDECL S4R_CInfoPanel_DialogProc(int32_t event, int32_t ctrl, int32_t param)
{
    return game::info::CInfoPanel::DialogProc(event, ctrl, param);
}
