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
    return ((int32_t(CC_STDCALL *)(engine::IGuiEngine *, int, int))IAT_PTR(0x005C1264))(engine, dialog, ctrl);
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
    if (GAME_VAR(const void *, 0x00A32A3C) == nullptr) {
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
