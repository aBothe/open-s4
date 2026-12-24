/**
 * @file CInfoPanel.cpp
 * @brief CInfoPanel (namespace game::info; guess): the panel refresh functions 0x55D700, 0x55D990, 0x55CB60 and the five
 *        row writers 0x554A50, 0x555E70, 0x557D70, 0x559270, 0x55A5C0 (one shared body, the ids and the dialog differ).
 */

/* game/info/CInfoPanel.cpp - the bodies of the functions listed in CInfoPanel.hpp. */
#include "s4.h"
#include "game/info/CInfoPanel.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/GuiTooltips.hpp"

namespace game::info {

namespace {

/* the count of the table (0x7943A0), read on every pass */
int32_t EntryCount() { return GAME_VAR(int32_t, 0x007943A0); }

/* the tables of 5 dwords (dialog 0x1A controls) and of the entries (controls), and the slider values of the entries */
int32_t *ImageControls() { return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(0x0066173Cu)); }
int32_t *TextControls() { return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(0x00661728u)); }
int32_t *SliderValues() { return reinterpret_cast<int32_t *>(static_cast<uintptr_t>(0x00A1823Cu)); }

/* GuiEngine2 GetSliderPosition (stdcall; this, dialog, control; returns the position) */
int32_t GetSliderPosition(engine::IGuiEngine *engine, int32_t dialog, int32_t ctrl)
{
    return engine->GetSliderPosition(dialog, ctrl);
}

} /* namespace */

/* 0x554A50 and the four siblings (cdecl, two stack arguments: index, blank; ret). Record 'index' of the table 0x793FC0 has
 * three signed bytes; when blank is set, all three are 0. Each value is written as "%u" to control firstCtrl + k. */
void CInfoPanel::SetRowText(int32_t index, uint8_t blank, int32_t dialog, int32_t firstCtrl)
{
    uint32_t values[3] = {0, 0, 0};
    if (blank == 0) {
        const uintptr_t record = static_cast<uintptr_t>(kRecordTable) + (static_cast<uint32_t>(index) << 4);
        const int8_t *bytes = reinterpret_cast<const int8_t *>(record);
        values[0] = static_cast<uint32_t>(static_cast<int32_t>(bytes[0]));
        values[1] = static_cast<uint32_t>(static_cast<int32_t>(bytes[1]));
        values[2] = static_cast<uint32_t>(static_cast<int32_t>(bytes[2]));
    }
    for (int k = 0; k < 3; ++k) {
        char buf[32];
        wsprintfA(buf, "%u", values[k]);
        engine::IGuiEngine::Current()->SetText(dialog, firstCtrl + k, buf);
    }
}

/* 0x55D700 (cdecl, no arguments; ret): see CInfoPanel.hpp */
void CInfoPanel::RefreshSliders()
{
    for (int32_t i = 0; i < EntryCount(); ++i) {
        int32_t value = GetSliderPosition(engine::IGuiEngine::Current(), 0x1A, ImageControls()[i]);
        if (value < 0) {
            value = 0;
        }
        SliderValues()[i] = value;
        char buf[32];
        wsprintfA(buf, "%u%%", static_cast<uint32_t>(value));
        engine::IGuiEngine::Current()->SetText(0x1A, TextControls()[i], buf);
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
        engine::IGuiEngine::Current()->SetImages(0x1A, ImageControls()[i], 0x11F, 0x151);
    }
    engine::IGuiEngine::Current()->SelectControl(0x1A, 0x308, true);
}

/* 0x55CB60 (cdecl, no arguments; ret): see CInfoPanel.hpp */
void CInfoPanel::RefreshTexts()
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr) {
        return;
    }
    const char *const text = texts->GetText(0x7FA);
    engine::IGuiEngine::Current()->SetText(0x4D, 0x286, text);
    engine::IGuiEngine::Current()->SetText(0x4D, 0x29E, reinterpret_cast<const char *>(static_cast<uintptr_t>(0x00661720u)));
    engine::IGuiEngine::Current()->SetText(0x4D, 0x29F, reinterpret_cast<const char *>(static_cast<uintptr_t>(0x0066171Cu)));
}

namespace {

/* the seven rows of dialog 0x4D (CInfoPanel::RefreshCountRows): word w of row k at table + 12k + 4w, and the tooltip ids of a stat index:
   word w (0 and 1) of the 20-byte record at 0x6016A4 + 20 * index */
constexpr int32_t kCountRows = 7;
int32_t &CountRowWord(uintptr_t table, int32_t k, uint32_t w)
{
    return *reinterpret_cast<int32_t *>(table + 12u * static_cast<uint32_t>(k) + 4u * w);
}
int32_t TooltipTextId(int32_t index, uint32_t w)
{
    return *reinterpret_cast<const int32_t *>(0x006016A4u + 20u * static_cast<uint32_t>(index) + 4u * w);
}

} /* namespace */

/* 0x55CBC0 (cdecl, no arguments; ret): see CInfoPanel.hpp. The order of the calls is the original's. */
void CInfoPanel::RefreshCountRows()
{
    for (int32_t k = 0; k < kCountRows; ++k) {
        const int32_t index = CountRowWord(0x007949B8u, k, 0);
        const int32_t valueA = CountRowWord(0x007949B8u, k, 1);
        const int32_t valueB = CountRowWord(0x007949B8u, k, 2);
        const int32_t ctrlA = CountRowWord(0x006019F4u, k, 0);
        const int32_t ctrlB = CountRowWord(0x006019F4u, k, 1);
        const int32_t imageCtrl = CountRowWord(0x006019F4u, k, 2);
        const int32_t fontA = valueA > valueB ? 1 : 2;
        const int32_t fontB = valueA < valueB ? 1 : 2;

        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        gui->SetFontTemplate(0x4D, ctrlA, fontA);
        gui->SetFontTemplate(0x4D, ctrlB, fontB);
        char buf[32];
        wsprintfA(buf, "%u", static_cast<uint32_t>(valueA));
        engine::IGuiEngine::Current()->SetText(0x4D, ctrlA, buf);
        wsprintfA(buf, "%u", static_cast<uint32_t>(valueB));
        engine::IGuiEngine::Current()->SetText(0x4D, ctrlB, buf);

        /* 0x572190 (cdecl, one argument: the stat index; ret 0) gives the image id; it is not rebuilt, called at its address */
        const int32_t image = reinterpret_cast<int32_t (CC_CDECL *)(int32_t)>(static_cast<uintptr_t>(0x00572190u))(index);
        engine::IGuiEngine::Current()->SetImages(0x4D, imageCtrl, image, 0);
        engine::IGuiEngine::Current()->SetTooltipID(0x4D, imageCtrl, TooltipTextId(index, 0), TooltipTextId(index, 1));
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
    game::info::CInfoPanel::SetRowText(index, blank, 9, 0x18E);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog11(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, 0xB, 0x1CB);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog10(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, 0xA, 0x1F6);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog13(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, 0xD, 0x212);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CInfoPanel_RowDialog12(int32_t index, uint8_t blank)
{
    game::info::CInfoPanel::SetRowText(index, blank, 0xC, 0x237);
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
