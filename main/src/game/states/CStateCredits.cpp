/**
 * @file CStateCredits.cpp
 * @brief CStateCredits
 * @details
 *   CStateCredits, the credits: four dialogs scrolling over the music of the menus
 *
 */

/*
 * CStateCredits.cpp - CStateCredits, the credits: four dialogs scrolling over the music of the menus
 */
#include "msvc6.h"
#include "game/CGameStateHandler_Render.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CTextManager.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD.hpp"
#include "addons/CMissionCD2.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateCredits.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "engine/GuiDialog.hpp"

const game::states::menus::CStateCredits::TextRow game::states::menus::CStateCredits::kRows[158] = {
    {0xA66, 0x0, 0xA64, 60}, {0xA48, 0x0, 0xA49, 60}, {0xA2D, 0x0, 0xA2E, 60}, {0xA40, 0x0, 0xA41, 60},
    {0xA46, 0x0, 0xA47, 60}, {0xA6D, 0x0, 0xA6E, 60}, {0xA51, 0x0, 0xA52, 60}, {0xA54, 0x0, 0xA55, 60},
    {0xA70, 0x0, 0xA71, 180}, {0xA2F, 0x0, 0xA32, 60}, {0xA4F, 0x0, 0xA50, 60}, {0xA30, 0x0, 0xA31, 60},
    {0xA25, 0x0, 0xA26, 60}, {0xA4C, 0x0, 0xA4D, 60}, {0xA33, 0x0, 0xA34, 540}, {0xA4A, 0x0, 0xA4E, 90},
    {0xA2B, 0x0, 0xA2C, 120}, {0xA3C, 0x0, 0xA3D, 900}, {0xA5E, 0x0, 0xA5F, 60}, {0xA42, 0x0, 0xA43, 60},
    {0xA56, 0x0, 0xA5D, 120}, {0xA5A, 0x0, 0xA5B, 180}, {0xA3A, 0x0, 0xA3B, 180}, {0xA62, 0x0, 0xA63, 800},
    {0xC6, 0x0, 0xC4, 180}, {0xA7, 0x0, 0xA8, 60}, {0x92, 0x0, 0x93, 60}, {0xA1, 0x0, 0xA2, 60},
    {0x94, 0x0, 0x95, 60}, {0xAE, 0x0, 0xAF, 60}, {0x88, 0x0, 0x89, 60}, {0xC2, 0x0, 0xC3, 60},
    {0xA9, 0xAB, 0xAC, 60}, {0xA9, 0x0, 0xAD, 900}, {0x8A, 0x0, 0x8B, 500}, {0x96, 0x0, 0x97, 700},
    {0xA5, 0x0, 0xA6, 500}, {0x90, 0x0, 0x91, 180}, {0xA3, 0x0, 0xA4, 60}, {0x9F, 0x0, 0xA0, 60},
    {0x9D, 0x0, 0x9E, 180}, {0xB9, 0xBA, 0xBF, 60}, {0xB9, 0xB2, 0xB3, 60}, {0xB9, 0xBD, 0xBE, 80},
    {0xB9, 0xB4, 0xB5, 800}, {0xB9, 0xB4, 0xB6, 800}, {0xB9, 0x8E, 0x8F, 60}, {0xB9, 0xBB, 0xBC, 700},
    {0xB9, 0xB7, 0xB8, 60}, {0x81, 0x7F, 0x80, 90}, {0x81, 0x82, 0x83, 90}, {0x81, 0x84, 0x85, 90},
    {0x81, 0x86, 0x87, 90}, {0x8C, 0x0, 0x8D, 90}, {0x9C, 0x9A, 0x9B, 90}, {0x9C, 0x98, 0x99, 80},
    {0xC0, 0x0, 0xC1, 800}, {0xC7, 0xC8, 0xC9, 60}, {0xC7, 0xCA, 0xCB, 60}, {0xC7, 0xCC, 0xCF, 60},
    {0xC7, 0xCD, 0xCE, 60}, {0xC7, 0xB0, 0xB1, 60}, {0xC7, 0xD0, 0xD1, 180}, {0xC3F, 0x0, 0xC3D, 60},
    {0xC17, 0x0, 0xC18, 60}, {0xC04, 0x0, 0xC05, 60}, {0xC11, 0x0, 0xC12, 60}, {0xC06, 0x0, 0xC07, 60},
    {0xC24, 0x0, 0xC25, 60}, {0xBFE, 0x0, 0xBFF, 60}, {0xC3B, 0x0, 0xC3C, 60}, {0xC2F, 0xC35, 0xC36, 60},
    {0xC1D, 0xC1E, 0xC1F, 60}, {0xC1D, 0xC20, 0xC21, 60}, {0xC1D, 0xC22, 0xC23, 60}, {0xC1D, 0xC1B, 0xC1C, 60},
    {0xC1D, 0xC19, 0xC1A, 60}, {0xC00, 0x0, 0xC01, 300}, {0xC0C, 0xC0A, 0xC0B, 60}, {0xC0C, 0xC08, 0xC09, 120},
    {0xC15, 0x0, 0xC16, 480}, {0xC02, 0x0, 0xC03, 180}, {0xC13, 0x0, 0xC14, 180}, {0xC0D, 0x0, 0xC0E, 120},
    {0xC0F, 0x0, 0xC10, 120}, {0xC2F, 0xC26, 0xC27, 60}, {0xC2F, 0xC33, 0xC34, 180}, {0xC2F, 0xC28, 0xC29, 600},
    {0xC2F, 0xC28, 0xC2A, 600}, {0xC2F, 0xC28, 0xC2B, 600}, {0xC2F, 0xC28, 0xC2C, 600}, {0xC2F, 0xC30, 0xC31, 360},
    {0xC2F, 0xC30, 0xC32, 360}, {0xC2F, 0xC2D, 0xC2E, 60}, {0xC39, 0x0, 0xC3A, 120}, {0xC37, 0x0, 0xC38, 600},
    {0xC40, 0xC41, 0xC42, 60}, {0xC40, 0xC43, 0xC44, 60}, {0xC40, 0xC45, 0xC48, 60}, {0xC40, 0xC46, 0xC47, 60},
    {0xC40, 0xC49, 0xC4A, 180}, {0xC3F, 0x0, 0xC3E, 60}, {0x2DA, 0x0, 0x2DB, 60}, {0x2C5, 0x0, 0x2C6, 120},
    {0x2BF, 0x0, 0x2C0, 360}, {0x2E0, 0x2DC, 0x2DD, 60}, {0x2E0, 0x2DE, 0x2DF, 60}, {0x2E0, 0x2E1, 0x2E2, 180},
    {0x2E0, 0x2E3, 0x2E4, 120}, {0x2E0, 0x2E5, 0x2E6, 60}, {0x2E0, 0x2E7, 0x2E8, 120}, {0x2E0, 0x2E9, 0x2EA, 120},
    {0x2E0, 0x2EB, 0x2EC, 240}, {0x2E0, 0x2ED, 0x2EE, 180}, {0x2C7, 0x299, 0x29A, 60}, {0x2C7, 0x29D, 0x29E, 180},
    {0x2C7, 0x29B, 0x29C, 180}, {0x2C7, 0x29F, 0x2A0, 60}, {0x2C7, 0x2A1, 0x2A2, 300}, {0x2C7, 0x2A3, 0x2A4, 60},
    {0x2C7, 0x2A5, 0x2A6, 60}, {0x2AD, 0x2B2, 0x2B3, 60}, {0x2AD, 0x2AE, 0x2AF, 60}, {0x2AD, 0x2A9, 0x2AA, 60},
    {0x2AD, 0x2AB, 0x2AC, 60}, {0x2AD, 0x2B0, 0x2B1, 60}, {0x2F7, 0x302, 0x303, 60}, {0x2F7, 0x2F8, 0x2F9, 60},
    {0x2F7, 0x2FA, 0x2FD, 180}, {0x2F7, 0x2FB, 0x2FC, 180}, {0x2F7, 0x2FE, 0x301, 240}, {0x2F7, 0x2FF, 0x300, 240},
    {0x2C3, 0x0, 0x2C4, 120}, {0x2D6, 0x0, 0x2D7, 540}, {0x304, 0x0, 0x305, 180}, {0x2A7, 0x0, 0x2A8, 120},
    {0x2B4, 0x2B5, 0x2B6, 180}, {0x2B4, 0x2B7, 0x2B8, 360}, {0x2B4, 0x2B9, 0x2BA, 180}, {0x2F5, 0x0, 0x2F6, 60},
    {0x2D2, 0x0, 0x2D3, 240}, {0x2CE, 0x0, 0x2CF, 600}, {0x2CE, 0x0, 0x2D0, 600}, {0x2CE, 0x0, 0x2D1, 540},
    {0x2BD, 0x0, 0x2BE, 60}, {0x2C8, 0x0, 0x2C9, 120}, {0x2C8, 0x2CA, 0x2CB, 120}, {0x2EF, 0x0, 0x2F0, 60},
    {0x2D4, 0x0, 0x2D5, 60}, {0x2F1, 0x0, 0x2F2, 240}, {0x2D8, 0x0, 0x2D9, 420}, {0x308, 0x0, 0x309, 240},
    {0x306, 0x0, 0x307, 360}, {0x2C1, 0x0, 0x2C2, 120}, {0x2F3, 0x0, 0x2F4, 60}, {0x2CC, 0x0, 0x2CD, 600},
    {0x2BB, 0x0, 0x2BC, 480}, {0x0, 0x0, 0x30C, 4800},
};

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateCredits;

#define DLG_CREDITS_1 engine::GuiDialog::Dialog0E /* dialog procedures: original (the scrolling credits) */
#define DLG_CREDITS_2 engine::GuiDialog::Dialog0F
#define DLG_CREDITS_3 engine::GuiDialog::Dialog10
#define DLG_CREDITS_4 engine::GuiDialog::Dialog11
#define CreditsDialogProc1 ((GuiDialogProc)&CStateCredits::DialogProc1)
#define CreditsDialogProc2 ((GuiDialogProc)&CStateCredits::DialogProc2)
#define CreditsDialogProc3 ((GuiDialogProc)&CStateCredits::DialogProc3)
#define CreditsDialogProc4 ((GuiDialogProc)&CStateCredits::DialogProc4)

#define EV_KEY_B       0x0B /* keyboard events: wParam = virtual key */
#define CMD_CREDITS_END 0x6D

/* 0x4C3270 */
CGameState *CC_CDECL CStateCredits::Create(int param) { return new CStateCredits(param); }

/* 0x4C32D0 */
CStateCredits::CStateCredits(int)
{
    if (!engine::IGfxEngine::Current() || !engine::IGfxEngine::Current()->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    Open();
    engine::IGuiEngine::Current()->EnableEventInput(false);
}

/* 0x4C3370: the GUI takes input again, the music stops and the four dialogs close */
CStateCredits::~CStateCredits()
{
    engine::IGuiEngine::Current()->EnableEventInput(true);
    if (resources::CSoundManager::Current())
        resources::CSoundManager::Current()->StopMusic();
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_2);
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_3);
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_4);
    engine::IGuiEngine::Current()->CloseDialog(DLG_CREDITS_1);
}

/* 0x4C3690: the credits' music and the dialogs */
void CStateCredits::Open()
{
    if (resources::CSoundManager::Current()) {
        resources::CSoundManager::Current()->StopMusic();
        resources::CSoundManager::Current()->PlayMusic(5, 5, NULL);
    }
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_1, CreditsDialogProc1);
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_4, CreditsDialogProc4);
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_3, CreditsDialogProc3);
    engine::IGuiEngine::Current()->OpenDialog(DLG_CREDITS_2, CreditsDialogProc2);
}

/* 0x534A70 (cdecl, GuiDialogProc arguments, no cleanup; ret 0): mov al,1; ret: returns true */
bool CC_CDECL CStateCredits::DialogProc2(int, int, int)
{
    return true;
}

/* 0x534A80 (cdecl; ret 0): the same listing as 0x534A70 */
bool CC_CDECL CStateCredits::DialogProc3(int, int, int)
{
    return true;
}

/* 0x534A90 (cdecl, GuiDialogProc arguments, no cleanup; ret 0): eax = the event; when it is nonzero, mov al,1 and return
   (true). When it is 0, the texts of controls 0x81C and 0x81E of dialog 0x11 are set to the blank text at 0x62CC10 (the
   original's " ", the same bytes), the dword at 0xA0AD3C becomes -1, 0x534AF0 runs (original), and it returns true. */
bool CC_CDECL CStateCredits::DialogProc4(int event, int, int)
{
    if (event == 0) {
        engine::IGuiEngine::Current()->SetText(DLG_CREDITS_4, 0x81C, " ");
        engine::IGuiEngine::Current()->SetText(DLG_CREDITS_4, 0x81E, " ");
        CStateCredits::Dialog4Reset() = -1;
        UpdateTexts();
    }
    return true;
}

/* 0x534AF0 (cdecl, no arguments; ret 0). Without a text manager nothing happens. The three IsAvailable results (of CMissionCD2,
   CAddOn and CMissionCD, in this order) choose the first row: 0 when the first is available, 0x18 when the second is, else 0x3F
   when the third is and 0x65 when not. The index 0xA0AD3C (-1 after DialogProc4) moves one row on when it is not negative,
   otherwise it starts at that row; the clamp below keeps it in the phases of the scroll. The index is stored (also before the
   clamp, as the original does), then the texts of dialog 0x11 are set from its row. */
void CC_CDECL CStateCredits::UpdateTexts()
{
    if (!resources::CTextManager::Current())
        return;
    const bool a = addons::CMissionCD2::CallIsAvailable();
    const bool b = addons::CAddOn::CallIsAvailable();
    const bool c = addons::CMissionCD::Current()->IsAvailable();
    const int32_t start = a ? 0 : (b ? 0x18 : (c ? 0x3F : 0x65));

    int32_t row = CStateCredits::Dialog4Reset();
    row         = row >= 0 ? row + 1 : start;
    CStateCredits::Dialog4Reset() = row;
    /* the clamp, as the listing jumps between its checks (labels: L80, L85, L8A, L95, Lba5, Lbb5) */
    if (row < 0x18)
        goto L80;
    if (row >= 0x3F)
        goto L85;
    if (b)
        goto L80;
    row = 0x3F;
    CStateCredits::Dialog4Reset() = row;
    goto L8A;
L80:
    if (row < 0x3F)
        goto L95;
L85:
    if (row >= 0x65)
        goto L95;
L8A:
    if (c)
        goto L95;
    row = 0x65;
    CStateCredits::Dialog4Reset() = row;
    goto Lbb5;
L95:
    if (row != 0x3E)
        goto Lba5;
    if (!c)
        goto Lbb5;
    row = 0x3F;
    CStateCredits::Dialog4Reset() = row;
    goto Lbb5;
Lba5:
    if (row < 0x9E)
        goto Lbb5;
    row = start;
    CStateCredits::Dialog4Reset() = row;
Lbb5:
    /* the texts of dialog 0x11: 0x81D (the blank 0x81C font when its id is not positive), 0x81E, then 0x81C */
    engine::IGuiEngine *gui = engine::IGuiEngine::Current();
    /* the index is read from the global at each use, as the original does */
    if (Row(CStateCredits::Dialog4Reset()).id81D > 0) {
        gui->SetFontTemplate(DLG_CREDITS_4, 0x81C, 0xF);
        gui->SetText(DLG_CREDITS_4, 0x81D, resources::CTextManager::Current()->GetText(Row(CStateCredits::Dialog4Reset()).id81D));
    } else {
        gui->SetFontTemplate(DLG_CREDITS_4, 0x81C, 0x10);
        gui->SetText(DLG_CREDITS_4, 0x81D, engine::IGuiEngine::EmptyText());
    }
    if (Row(CStateCredits::Dialog4Reset()).id81E > 0)
        gui->SetText(DLG_CREDITS_4, 0x81E, resources::CTextManager::Current()->GetText(Row(CStateCredits::Dialog4Reset()).id81E));
    else
        gui->SetText(DLG_CREDITS_4, 0x81E, "");
    gui->SetText(DLG_CREDITS_4, 0x81C, resources::CTextManager::Current()->GetText(Row(CStateCredits::Dialog4Reset()).id81C));
}

void CC_CDECL S4R_CStateCredits_UpdateTexts()
{
    CStateCredits::UpdateTexts();
    S4R_NO_TAIL_JUMP();
}

/* 0x534CB0 (cdecl, no arguments; ret 0): one step of the scroll. While the wait counter is above zero it drops by one and the step
   ends. Otherwise the phase counter goes up: below 15 the speed is 20.0; from 15 on the speed falls by 1.3 a step and is held at
   1.0 or more (the stored float is the one compared). The speed, truncated to an int and times the direction, is added to the
   vertical position, which is held at 1 or more. At a position below 1 (set to 1), or above 0x1B8 (set to 0x1B8), and when the phase
   is not below the phase limit, the direction flips, the phase resets, the wait becomes half of the row's waitTicks (sar 1) and,
   when the position is at 0x1B8 or more, the wait becomes 20 and UpdateTexts runs. Last, dialog 0x10 is moved to (0x64, y + 0x14)
   and dialog 0x11 to (0x7B, y + 0x4A) through the GUI engine's MoveDialog import (IAT 0x5C1270, stdcall, the engine is the first
   argument). Checked: the listing against this code, label by label; the float compare uses the stored value (the original
   compares the unrounded x87 value, which gives the same stored result). Not run in game. */
void CC_CDECL CStateCredits::Scroll()
{
    if (ScrollWait() > 0) {
        --ScrollWait();
        return;
    }

    const int32_t phase = ScrollPhase() + 1;
    ScrollPhase()       = phase;
    if (phase < 15) {
        ScrollSpeed() = 20.0f;
    } else {
        const float speed = ScrollSpeed() - kScrollStep;
        ScrollSpeed()     = speed;
        if (speed < kScrollFloor)
            ScrollSpeed() = kScrollFloor;
    }

    const int32_t dir = ScrollDir();
    int32_t       y   = ScrollY() + static_cast<int32_t>(ScrollSpeed()) * dir;
    ScrollY()         = y;

    bool wrap;
    if (y < 1) {
        y         = 1;
        ScrollY() = y;
        wrap      = phase >= ScrollPhaseLimit();
    } else if (y > 0x1B8) {
        y         = 0x1B8;
        ScrollY() = y;
        wrap      = true;
    } else {
        wrap = phase >= ScrollPhaseLimit();
    }

    if (wrap) {
        ScrollDir()   = -dir;
        ScrollPhase() = 0;
        ScrollWait()  = Row(Dialog4Reset()).waitTicks >> 1;
        if (y >= 0x1B8) {
            ScrollWait() = 20;
            UpdateTexts();
        }
        y = ScrollY();
    }

    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->MoveDialog(engine::GuiDialog::Dialog10, 0x64, y + 0x14);
    gui->MoveDialog(engine::GuiDialog::Dialog11, 0x7B, ScrollY() + 0x4A);
}

void CC_CDECL S4R_CStateCredits_Scroll()
{
    CStateCredits::Scroll();
    S4R_NO_TAIL_JUMP();
}

/* 0x4C3620: render a frame (after the scroll step) and show it at most every 15 ms */
bool CStateCredits::Run()
{
    if (!CStateCredits::FrameDrawn()) {
        CStateCredits::Scroll();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        CStateCredits::FrameDrawn() = 1;
    }
    DWORD now = timeGetTime();
    if (CStateCredits::FrameDrawn() && (int)CStateCredits::LastShow() < (int)now) {
        CStateCredits::LastShow() = now + 15;
        engine::IGfxEngine::Current()->ShowFrame();
        CStateCredits::FrameDrawn() = 0;
    }
    return true;
}

/* 0x4C3410: events 8 and 0xA (mouse), and the Esc key (event 0xB) end the credits; command 0x6D goes back to
   the main menu */
bool CStateCredits::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case 8:
    case 0x0A: {
        CEvn_Event end(CMD_CREDITS_END, 0, 0);
        engine::IEventEngine::Current()->SendAMessage(end);
        return true;
    }
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != 0x1B)
            return false;
        {
            CEvn_Event end(CMD_CREDITS_END, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(end);
        }
        return true;
    case CMD_CREDITS_END:
        CGameStateHandler::PushStateInlined(&::game::states::menus::CStateMainMenu::Create, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    }
    return false;
}

S4R_STATE_THUNKS(CStateCredits)

bool CC_CDECL S4R_CStateCredits_DialogProc2(int event, int ctrl, int param)
{
    const bool result = CStateCredits::DialogProc2(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_CStateCredits_DialogProc3(int event, int ctrl, int param)
{
    const bool result = CStateCredits::DialogProc3(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_CStateCredits_DialogProc4(int event, int ctrl, int param)
{
    const bool result = CStateCredits::DialogProc4(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x534DE0 */
bool CC_CDECL game::states::menus::CStateCredits::DialogProc1(int event, int, int param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case 0: {
        ScrollWait() = 0x3C;
        Dialog4Reset() = 0;
        ScrollY() = 0x1B8;
        ScrollDir() = -2;
        ScrollPhase() = 0;
        ScrollPhaseLimit() = 0x64;
        CStateCredits::ScrollStart(); /* 0x534AE0 */
        engine::IGuiEngine::Current()->MoveDialog(engine::GuiDialog::Dialog10, 0x64, ScrollY() + 0x14);
        engine::IGuiEngine::Current()->MoveDialog(engine::GuiDialog::Dialog11, 0x7B, ScrollY() + 0x4A);
        break;
    }
    case 1:
        S4R_GuiSound((param & 0x10000) != 0 ? 1 : 0);
        break;
    case 8:
        engine::IGuiEngine::Current()->SetTooltip("");
        break;
    case 9:
        if (param == -1)
            engine::IGuiEngine::Current()->SetTooltipExt("");
        else
            engine::IGuiEngine::Current()->SetTooltipExt(resources::CTextManager::Current()->GetText(param));
        break;
    default:
        break;
    }
    return true;
}

bool CC_CDECL S4R_CStateCredits_DialogProc1(int event, int ctrl, int param)
{
    const bool result = game::states::menus::CStateCredits::DialogProc1(event, ctrl, param);
    S4R_NO_TAIL_JUMP();
    return result;
}
