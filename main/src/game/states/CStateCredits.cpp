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
#include "engine/ExeImage.hpp"
#include "s4.h"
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

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateCredits;

#define DLG_CREDITS_1 0x0E /* dialog procedures: original (the scrolling credits) */
#define DLG_CREDITS_2 0x0F
#define DLG_CREDITS_3 0x10
#define DLG_CREDITS_4 0x11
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
    /* the game's vtable 0x005D8D00 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D8D00);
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
    gui->MoveDialog(0x10, 0x64, y + 0x14);
    gui->MoveDialog(0x11, 0x7B, ScrollY() + 0x4A);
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
        engine::IGuiEngine::Current()->MoveDialog(0x10, 0x64, ScrollY() + 0x14);
        engine::IGuiEngine::Current()->MoveDialog(0x11, 0x7B, ScrollY() + 0x4A);
        break;
    }
    case 1:
        S4R_GuiSound((param & 0x10000) != 0 ? 1 : 0);
        break;
    case 8:
        engine::IGuiEngine::Current()->SetTooltip(reinterpret_cast<const char *>(EXE_ADDRESS(0x006829C4)));
        break;
    case 9:
        if (param == -1)
            engine::IGuiEngine::Current()->SetTooltipExt(reinterpret_cast<const char *>(EXE_ADDRESS(0x006829C4)));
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
