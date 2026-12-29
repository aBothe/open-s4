/* game/states/lobby/CStateLobbyMultiplayerType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYMULTIPLAYERTYPE_HPP
#define S4R_CSTATELOBBYMULTIPLAYERTYPE_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "config/CConfigManager.hpp"

/* The multiplayer type menu (the screen of "Multiplayer" with its three buttons): factory 0x4D3A10 (the state, 4 bytes,
 * vtable 0x5D9724). Its dialog is 1 (procedure 0x549480 original); the buttons 0x9D8, 0x9D9 and 0x9DB send the commands
 * 0x34 (the check of the chosen type), 0x35 (the lobby connect screen) and 0x36 (back to the main menu); Esc sends 0x36. */
namespace game::states::lobby {
class CStateLobbyMultiplayerType final : public ::game::states::CGameState {
public:

    static uint8_t &FrameInit() { static uint8_t value{}; return value; } /* bit 0: the last render time is set */
    static DWORD &LastRender() { static DWORD value{}; return value; }
    static int &Flag() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_WebHelpMode); } /* selects CopyText_7B8C98 / 7B8C38 (flag set) or 7B8B88 / 7B8CF0 */
    static msvc6::MsvcString &TextA() { return *::config::CConfigManager::HelpUrlEnglish(); }
    static msvc6::MsvcString &TextB() { return *::config::CConfigManager::HelpUrlGerman(); }
    static msvc6::MsvcString &TextC() { return *::config::CConfigManager::NormUrlEnglish(); }
    static msvc6::MsvcString &TextD() { return *::config::CConfigManager::NormUrlGerman(); }

    explicit CStateLobbyMultiplayerType(int unused);         /* 0x4d3a70 (the factory passes one unused int) */
    ~CStateLobbyMultiplayerType() override;                  /* 0x4d3b00 (deleting: 0x4d3ae0) */
    bool Run() override;                                     /* 0x4d4450 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d3b50 */
    void Open();                                             /* 0x4d44c0: OpenDialog(1, DialogProc) */
    static void InitTexts();                                 /* 0x549450: the text of the title button (0x9DA) */
    static bool CheckRegistry(msvc6::MsvcString text);       /* 0x4d4290: the check of the chosen text (text by value, freed here) */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x549480: dialog 1 */
    static ::game::states::CGameState *CC_CDECL Create(int unused); /* 0x4d3a10 */
};
static_assert(sizeof(CStateLobbyMultiplayerType) == 4, "CStateLobbyMultiplayerType is the 4-byte object of the factory");

/* the four copies of a global text (0x4D3D90, 0x4D3ED0, 0x4D4010, 0x4D4150) take the output by pointer (cdecl) */
msvc6::MsvcString *CC_CDECL CopyText_7B8C38(msvc6::MsvcString *out); /* 0x4d3d90 */
msvc6::MsvcString *CC_CDECL CopyText_7B8C98(msvc6::MsvcString *out); /* 0x4d3ed0 */
msvc6::MsvcString *CC_CDECL CopyText_7B8B88(msvc6::MsvcString *out); /* 0x4d4010 */
msvc6::MsvcString *CC_CDECL CopyText_7B8CF0(msvc6::MsvcString *out); /* 0x4d4150 */
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
bool CC_THISCALL S4R_CStateLobbyMultiplayerType_Run(::game::states::lobby::CStateLobbyMultiplayerType *self);
bool CC_THISCALL S4R_CStateLobbyMultiplayerType_HandleEvent(::game::states::lobby::CStateLobbyMultiplayerType *self, const engine::CEvn_Event *ev);
::game::states::lobby::CStateLobbyMultiplayerType *CC_THISCALL S4R_CStateLobbyMultiplayerType_ctor(::game::states::lobby::CStateLobbyMultiplayerType *self, int unused);
::game::states::lobby::CStateLobbyMultiplayerType *CC_THISCALL S4R_CStateLobbyMultiplayerType_DeletingDtor(::game::states::lobby::CStateLobbyMultiplayerType *self, int flags);
void CC_THISCALL S4R_CStateLobbyMultiplayerType_dtor(::game::states::lobby::CStateLobbyMultiplayerType *self);
void CC_THISCALL S4R_CStateLobbyMultiplayerType_Open(::game::states::lobby::CStateLobbyMultiplayerType *self);
void CC_CDECL S4R_CStateLobbyMultiplayerType_InitTexts();
bool CC_THISCALL S4R_CStateLobbyMultiplayerType_CheckRegistry(::game::states::lobby::CStateLobbyMultiplayerType *self, msvc6::MsvcString text);
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8C38(msvc6::MsvcString *out);
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8C98(msvc6::MsvcString *out);
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8B88(msvc6::MsvcString *out);
msvc6::MsvcString *CC_CDECL S4R_CStateLobbyMultiplayerType_CopyText_7B8CF0(msvc6::MsvcString *out);

#endif
