/**
 * @file CStateLobbyMultiplayerType.cpp
 * @brief CStateLobbyMultiplayerType (4 bytes, vtable 0x5D9724)
 * @details
 *   `src/game/states/lobby/CStateLobbyMultiplayerType.cpp` (+ `.hpp`, `LobbyCommon.cpp/.hpp`)
 *   factory 0x4D3A10, ctor 0x4D3A70, deleting dtor 0x4D3AE0, dtor 0x4D3B00, Run 0x4D4450, HandleEvent 0x4D3B50, Open 0x4D44C0, InitTexts 0x549450, DialogProc 0x549480, text copies 0x4D3D90 / 0x4D3ED0 / 0x4D4010 / 0x4D4150
 *   The multiplayer type menu (from the main menu's "Multiplayer", 630,289): Esc (0x0B key) sends 0x36, which pushes the main menu; the lobby button (0x9D9) sends 0x35 (push CStateLobbyConnect, factory 0x4CBEF0); the check (0x34) copies one of four global texts and passes it to the registry check 0x4D4290 (rebuilt, CheckRegistry). Frame every 30 ms.
 *   Checked in game against the original: the screen; the icons at 570,170 and 650,170 (same screenshots); Esc (same main menu). Not run: the check (0x34) and the lobby button (0x35), which need the network and the registry state.
 */

/*
 * CStateLobbyMultiplayerType.cpp - CStateLobbyMultiplayerType, the multiplayer type menu (dialog 1). Factory 0x4D3A10,
 * ctor 0x4D3A70, deleting dtor 0x4D3AE0, dtor 0x4D3B00, Run 0x4D4450, HandleEvent 0x4D3B50, Open 0x4D44C0, InitTexts
 * 0x549450, DialogProc 0x549480, text copies 0x4D3D90 / 0x4D3ED0 / 0x4D4010 / 0x4D4150 (all original addresses).
 * The registry check 0x4D4290 (ret 0x10: the text by value) is rebuilt as CheckRegistry, called by the 0x34 command.
 */
#include "engine/ExeImage.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "config/CConfigManager.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::lobby::CStateLobbyMultiplayerType;

#define MT_VTABLE           EXE_ADDRESS(0x005D9724)
#define MT_DIALOG           1
#define MT_PROC             ((GuiDialogProc)&CStateLobbyMultiplayerType::DialogProc) /* 0x549480 */
#define MT_TEXT_TITLE       0x809   /* the text of the button 0x9DA (InitTexts) */
#define MT_CTRL_TITLE       0x9DA
#define MT_CTRL_CHECK       0x9D8   /* click: sends MT_CMD_CHECK */
#define MT_CTRL_CONNECT     0x9D9   /* click: sends MT_CMD_CONNECT */
#define MT_CTRL_BACK        0x9DB   /* click: sends MT_CMD_BACK */
#define MT_CMD_CHECK        0x34    /* HandleEvent case 1: the check of the chosen type, then PostQuitMessage if it says so */
#define MT_CMD_CONNECT      0x35    /* HandleEvent case 2: the lobby connect screen is pushed */
#define MT_CMD_BACK         0x36    /* HandleEvent case 3: the main menu is pushed (Esc sends it too) */

namespace game::states::lobby {

/* 0x4D3A10 (the factory: the state is created with its one unused int) */
CGameState *CC_CDECL CStateLobbyMultiplayerType::Create(int unused) { return new CStateLobbyMultiplayerType(unused); }

/* 0x4D3A70: the state's vtable, the GUI mode is set when needed, the dialog is opened */
CStateLobbyMultiplayerType::CStateLobbyMultiplayerType(int)
{
    *(void **)this = (void *)MT_VTABLE;
    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    if (gfx == nullptr || !gfx->IsGuiMode())
        S4R_SetGuiGfxMode(engine::ScreenMode::kUnchanged);
    Open();
}

/* 0x4D3B00: the dialog is closed; the base class sets its vtable at the end of the destructor */
CStateLobbyMultiplayerType::~CStateLobbyMultiplayerType()
{
    *(void **)this = (void *)MT_VTABLE;
    engine::IGuiEngine::Current()->CloseDialog(MT_DIALOG);
}

/* 0x4D44C0 */
void CStateLobbyMultiplayerType::Open()
{
    engine::IGuiEngine::Current()->OpenDialog(MT_DIALOG, MT_PROC);
}

/* 0x4D4450: a frame at most every 30 ms */
bool CStateLobbyMultiplayerType::Run()
{
    return RunFrame(CStateLobbyMultiplayerType::FrameInit(), CStateLobbyMultiplayerType::LastRender());
}

/* 0x4D3B50: Esc (the key event, wParam 0x1B) sends the back command; 0x34 checks the chosen type; 0x35 pushes the lobby
 * connect screen (param 1); 0x36 pushes the main menu. Every other event is not handled. */
bool CStateLobbyMultiplayerType::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case LOBBY_EV_KEY:
        if ((ev->wParam & 0xFFFF) != LOBBY_VK_ESC)
            return false;
        S4R_SendCommand(MT_CMD_BACK);
        return true;
    case MT_CMD_CHECK: {
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        msvc6::MsvcString text;
        if (CStateLobbyMultiplayerType::Flag() != 0) {
            if (::config::CConfigManager::Language() == 1)
                CopyText_7B8C98(&text);
            else
                CopyText_7B8C38(&text);
        } else {
            if (::config::CConfigManager::Language() == 1)
                CopyText_7B8CF0(&text);
            else
                CopyText_7B8B88(&text);
        }
        /* the text is passed by value: the registry check frees it (the original does the same) */
        if (CStateLobbyMultiplayerType::CheckRegistry(text))
            PostQuitMessage(0);
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
        return true;
    }
    case MT_CMD_CONNECT:
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        ::game::CGameStateHandler::PushState(&game::states::lobby::CStateLobbyConnect::Create, 1);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    case MT_CMD_BACK:
        ::game::CGameStateHandler::PushStateInlined(&::game::states::menus::CStateMainMenu::Create, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    default:
        return false;
    }
}

/* 0x4D4290 (thiscall: `this` is not read, the text is passed by value and ret 0x10; the callee frees the text, as the
 * original does, and the hook thunk keeps that convention). The check looks up the default value of
 * HKLM\Software\Microsoft\Windows\CurrentVersion\App Paths\BBGChan.exe. When it is registered, ShowHtml opens that
 * program with the parameter "LobbyS4.ini". When it is not, or ShowHtml fails, ShowHtml opens the text itself with no
 * parameters. Returns the result of the last ShowHtml.
 * Bug of the original kept: the registry key is never closed (no RegCloseKey, the handle leaks on every check).
 * Not rebuilt: the original's exception frame (it frees the temporaries when a string operation throws); a throw here
 * means that memory is exhausted, and the rebuilt code does not clean up in that case. */
bool CStateLobbyMultiplayerType::CheckRegistry(msvc6::MsvcString text)
{
    static const char kAppPathKey[] = "Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\BBGChan.exe";
    static const char kParams[] = "LobbyS4.ini";
    HKEY key = nullptr;
    if (RegCreateKeyExA(HKEY_LOCAL_MACHINE, kAppPathKey, 0, nullptr, 0, KEY_READ, nullptr, &key, nullptr) == ERROR_SUCCESS) {
        /* not cleared, as in the original: the registry writes the value and its terminator */
        char path[0x104];
        DWORD type = 0;
        DWORD size = sizeof(path);
        if (RegQueryValueExA(key, nullptr, nullptr, &type, reinterpret_cast<LPBYTE>(path), &size) == ERROR_SUCCESS) {
            msvc6::MsvcString file;
            file.Init(path);
            msvc6::MsvcString params;
            params.Init(kParams);
            /* the two strings are passed by value: ShowHtml frees its copies, the locals are not released here */
            if (S4R_ShowHtml(file, params)) {
                text.ReleaseShared();
                return true;
            }
        }
    }
    /* the text itself: a copy goes to ShowHtml with the empty parameter (the original's copy shares the buffer) */
    msvc6::MsvcString file;
    file.InitEmpty();
    file.Assign(text);
    msvc6::MsvcString params;
    params.Init(""); /* the empty text at 0x6829C4 */
    const bool result = S4R_ShowHtml(file, params);
    text.ReleaseShared();
    return result;
}

/* 0x549450: the title text of the dialog (0x809 from the text manager, set on control 0x9DA) */
void CStateLobbyMultiplayerType::InitTexts()
{
    resources::CTextManager *texts = resources::CTextManager::Current();
    if (texts == nullptr)
        return;
    const char *text = texts->GetText(MT_TEXT_TITLE);
    engine::IGuiEngine::Current()->SetText(MT_DIALOG, MT_CTRL_TITLE, text);
}

/* 0x549480: dialog 1. Open: the texts. Hover: the sound (1 when the control is entered, bit 16 of ctrl). Click: the
 * click sound, then the button's command (0x9D8, 0x9D9, 0x9DB; 0x9DA sends nothing). Tooltip: the text id (param) or
 * the empty text for -1. Other events: handled (true). Without an event engine nothing happens. */
bool CC_CDECL CStateLobbyMultiplayerType::DialogProc(int event, int ctrl, int param)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        InitTexts();
        return true;
    case GUI_EVENT_HOVER:
        S4R_GuiSound((ctrl & 0x10000) ? 1 : 0);
        return true;
    case GUI_EVENT_CLICK:
        S4R_GuiSound(2);
        switch (ctrl & 0xFFFF) {
        case MT_CTRL_CHECK:   S4R_SendCommand(MT_CMD_CHECK); break;
        case MT_CTRL_CONNECT: S4R_SendCommand(MT_CMD_CONNECT); break;
        case MT_CTRL_BACK:    S4R_SendCommand(MT_CMD_BACK); break;
        default: break;
        }
        return true;
    case GUI_EVENT_TOOLTIP:
        if (param == -1) {
            engine::IGuiEngine::Current()->SetTooltip(engine::IGuiEngine::EmptyText());
        } else {
            const char *text = resources::CTextManager::Current()->GetText(param);
            engine::IGuiEngine::Current()->SetTooltip(text);
        }
        return true;
    default:
        return true;
    }
}

/* the copy of a global text into a new string: the allocator byte, then the characters (the original inlines the
 * std::string copy; the same copy is made with the MSVCP60 assign) */
/* not inlined: inlined into a choice between two of the texts, the compiler chose between their offsets (checksplit.py) */
__attribute__((noinline)) static msvc6::MsvcString *CopyGlobalText(msvc6::MsvcString *out, const msvc6::MsvcString *global)
{
    out->allocator = global->allocator;
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    out->Assign(*global);
    return out;
}

/* 0x4D3D90 (the text 0x7B8C38) */
msvc6::MsvcString *CC_CDECL CopyText_7B8C38(msvc6::MsvcString *out)
{
    return CopyGlobalText(out, &CStateLobbyMultiplayerType::TextA());
}

/* 0x4D3ED0 (the text 0x7B8C98) */
msvc6::MsvcString *CC_CDECL CopyText_7B8C98(msvc6::MsvcString *out)
{
    return CopyGlobalText(out, &CStateLobbyMultiplayerType::TextB());
}

/* 0x4D4010 (the text 0x7B8B88) */
msvc6::MsvcString *CC_CDECL CopyText_7B8B88(msvc6::MsvcString *out)
{
    return CopyGlobalText(out, &CStateLobbyMultiplayerType::TextC());
}

/* 0x4D4150 (the text 0x7B8CF0) */
msvc6::MsvcString *CC_CDECL CopyText_7B8CF0(msvc6::MsvcString *out)
{
    return CopyGlobalText(out, &CStateLobbyMultiplayerType::TextD());
}

}

/* hook entry points: qualified calls with `this` in ECX, see CGameState.hpp */
bool CC_THISCALL S4R_CStateLobbyMultiplayerType_Run(CStateLobbyMultiplayerType *self) { return self->CStateLobbyMultiplayerType::Run(); }
bool CC_THISCALL S4R_CStateLobbyMultiplayerType_HandleEvent(CStateLobbyMultiplayerType *self, const CEvn_Event *ev) { return self->CStateLobbyMultiplayerType::HandleEvent(ev); }
CStateLobbyMultiplayerType *CC_THISCALL S4R_CStateLobbyMultiplayerType_ctor(CStateLobbyMultiplayerType *self, int unused) { return new (self) CStateLobbyMultiplayerType(unused); }
CStateLobbyMultiplayerType *CC_THISCALL S4R_CStateLobbyMultiplayerType_DeletingDtor(CStateLobbyMultiplayerType *self, int flags)
{
    self->CStateLobbyMultiplayerType::~CStateLobbyMultiplayerType();
    if (flags & 1)
        operator delete(self);
    return self;
}
void CC_THISCALL S4R_CStateLobbyMultiplayerType_dtor(CStateLobbyMultiplayerType *self) { self->CStateLobbyMultiplayerType::~CStateLobbyMultiplayerType(); }
void CC_THISCALL S4R_CStateLobbyMultiplayerType_Open(CStateLobbyMultiplayerType *self) { self->CStateLobbyMultiplayerType::Open(); }
void CC_CDECL S4R_CStateLobbyMultiplayerType_InitTexts() { CStateLobbyMultiplayerType::InitTexts(); }
/* 0x4D4290: thiscall, the text by value (ret 0x10); `self` is not read by the check */
bool CC_THISCALL S4R_CStateLobbyMultiplayerType_CheckRegistry(CStateLobbyMultiplayerType *self, msvc6::MsvcString text)
{
    (void)self;
    const bool result = CStateLobbyMultiplayerType::CheckRegistry(text);
    S4R_NO_TAIL_JUMP();
    return result;
}
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8C38(msvc6::MsvcString *out) { return ::game::states::lobby::CopyText_7B8C38(out); }
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8C98(msvc6::MsvcString *out) { return ::game::states::lobby::CopyText_7B8C98(out); }
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8B88(msvc6::MsvcString *out) { return ::game::states::lobby::CopyText_7B8B88(out); }
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8CF0(msvc6::MsvcString *out) { return ::game::states::lobby::CopyText_7B8CF0(out); }
