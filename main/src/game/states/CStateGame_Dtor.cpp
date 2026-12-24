/**
 * @file CStateGame_Dtor.cpp
 * @brief CStateGame: the scalar deleting destructor (0x4C5230, vtable slot 0)
 * @details
 *   The listing: the body (0x4C5340, DestructBody, ported here; its EH frame is not reproduced), then operator delete
 *   (0x5AFEF6) when bit 0 of the flags is set; returns this.
 */

/* CStateGame_Dtor.cpp - CStateGame's scalar deleting destructor */
#include "s4.h"
#include "addons/SStartScreens.hpp"
#include "msvc6_ehvec.h"
#include "msvc6_string.h"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/CTutorial.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/CPlayerManager.hpp"
#include "game/MiniMapPalette.hpp"
#include "game/StateList.hpp"
#include "game/map/CFogging.hpp"
#include "engine/EvnEventType.hpp"
#include "BBSupportImports.h"
#include "UnwindGuard.hpp"

/* 0x4e5270 (cdecl, no arguments; the game run's exit, rebuilt in game/CGameRun.cpp; its bool result is not read here) */
bool CC_CDECL S4R_GameRun_Exit();

/* the element destructor of the record array (0x4C5300): releases the MsvcString at the record's start */
static void CC_THISCALL CStateGame_ReleaseRecordString(void *record)
{
    static_cast<msvc6::MsvcString *>(record)->ReleaseShared();
}

namespace {
/* not rebuilt: CGameType's constructor and destructor (0x583830, 0x4C5250), its two name getters (0x4C50F0 and 0x4C4FB0,
   thiscall, the result string as the argument; ret 4), the GUI set-up 0x4C6150 (thiscall on CStateGame; ret 0), the
   registrations 0x409770 and 0x4F5820 (cdecl) and the game load 0x4E4710 */
using GameTypeCtorFn = void (CC_THISCALL *)(::game::CGameType *);
using GameTypeDtorFn = void (CC_THISCALL *)(::game::CGameType *);
using GameTypeNameFn = msvc6::MsvcString *(CC_THISCALL *)(::game::CGameType *, msvc6::MsvcString *);
using GameGuiSetupFn = void (CC_THISCALL *)(::game::states::game::CStateGame *);
using RegisterStepFn = void (CC_CDECL *)(void);
using LoadGameRunFn = bool (CC_CDECL *)(void);
/* CFogging's vtable slot 10 (0x51A3A0), one argument; its meaning is not decoded */
using FogSlot10Fn = void (CC_THISCALL *)(::game::map::CFogging *, int);

void CallFogSlot10()
{
    ::game::map::CFogging *const fog = ::game::map::CFogging::Current();
    reinterpret_cast<FogSlot10Fn>(VFUNC(fog, 10))(fog, 1);
}
}

namespace game::states::game {

/* 0x4c4950 (thiscall, ret 4; returns this). The call of the empty method 0x4C7220 (xor al,al; ret 4) is left out. */
CStateGame *CStateGame::Construct(int)
{
    *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005D816C); /* the base class */
    msvc6::UnwindGuard baseGuard([this] { *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005D816C); });
    ::game::CGameType *const clock = static_cast<::game::CGameType *>(Session20());
    reinterpret_cast<GameTypeCtorFn>(0x00583830)(clock);
    msvc6::UnwindGuard clockGuard([clock] { reinterpret_cast<GameTypeDtorFn>(0x004C5250)(clock); });
    /* 8 records of 0x1C bytes, each starting with an empty string (element constructor 0x4C52E0) */
    for (int i = 0; i < 8; i++) {
        msvc6::MsvcString *const record = reinterpret_cast<msvc6::MsvcString *>(static_cast<char *>(Records158()) + 0x1C * i);
        record->InitEmpty();
    }
    msvc6::UnwindGuard recordGuard(
        [this] { msvc6::EhVectorDestructorIterator(Records158(), 0x1C, 8, CStateGame_ReleaseRecordString); });
    *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005D8FB0);

    ::resources::CGfxManager::Current()->SetAltLandscape(::game::CGameSettings::Current()->m_4b1 != 0);
    ::engine::IGfxEngine *const gfx = ::engine::IGfxEngine::Current();
    CurrentTick() = 0;
    GameSpeed() = 1;
    if (gfx != nullptr)
        gfx->SetCursorShape(true, 4);

    CStateGame::Current() = this;
    ::game::CGameType::Current() = clock;
    StartTime() = 0;
    SeedSyncTick() = 0;
    Field10() = 0;
    Field18() = 0;
    FieldCC() = 0;
    FieldD0() = 0;
    Tick0xDC() = 0;
    SendFA8() = 0;
    NextFrameTime() = 0;
    RenderTime() = 0;
    MinimapDragging() = 0;
    LeftButtonDown() = 0;
    RightButtonDown() = 0;
    RightDragScrolling() = 0;
    CentreScrolling() = 0;
    Started() = 0;
    CatchUp() = 0;
    Timed() = 0;
    NoTicks() = 0;
    RenderHistory() = 0;
    FieldD8() = 0;
    EndRequested() = 0;
    *(reinterpret_cast<uint8_t *>(this) + CSTATEGAME_CHEATS_ACTIVE_OFFSET) = 0;
    GuiInputEnabled() = 1;

    CStateGame::Current()->Clock24() = ::game::net::CNetGame::Current()->host->Tick();
    const int tick = ::game::net::CNetGame::Current()->host->Tick2();
    static_cast<::game::CGameType *>(CStateGame::Current()->Session20())->tick = tick;
    ::engine::IGfxEngine::Current()->SetTickCounterAdress(&Clock24());
    ::engine::IEventEngine::Current()->CurrentHandle() = reinterpret_cast<void **>(&Clock24());
    reinterpret_cast<RegisterStepFn>(0x004F5820)();
    MapH() = 0;
    MapW() = ::game::CGameSettings::Current()->m_mapSize;
    MapSize28() = ::game::CGameSettings::Current()->m_mapSize;
    reinterpret_cast<RegisterStepFn>(0x00409770)();

    if (reinterpret_cast<LoadGameRunFn>(0x004E4710)()) {
        S4R_MiniMapPalette_Initialise();
        S4R_SetGuiGfxMode(-1);
        ::engine::IGfxEngine::Current()->SetCursorShape(true, 4);
        ChatMask() = -1;
        FillOptions();
        ApplySoundOptions();
        reinterpret_cast<GameGuiSetupFn>(0x004C6150)(this);
        if (clock->IsType4())
            CTutorial::Instance().Init();
        SetupMapLayers();
        ResetViewRect();
        ::resources::CGfxManager::Current()->DisableGfxFile(1);
        ::resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1);
        {
            ::game::CGameSettings *const settings = ::game::CGameSettings::Current();
            const int player = ::game::CPlayerManager::LocalPlayer();
            CenterOn(settings->m_startX[player - 1], settings->m_startY[player - 1]);
        }
        {
            ::engine::CEvn_Event zoom(::engine::EvnEventType::kZoom, 0, static_cast<unsigned>(static_cast<long long>(ZoomScale())));
            ::engine::IEventEngine::Current()->SendAMessage(zoom);
        }

        BBSupportTracePrintF(1, "GameInfo:");
        BBSupportTracePrintF(1, "--------------------------------------------------");
        BBSupportTracePrintF(1, reinterpret_cast<const char *>(0x006829C4)); /* a text buffer used as the format */
        BBSupportTracePrintF(1, "MapName:        %s", ::game::CGameSettings::Current()->m_mapFile.CStr());
        {
            msvc6::MsvcString name;
            reinterpret_cast<GameTypeNameFn>(0x004C50F0)(clock, &name);
            msvc6::UnwindGuard freeName([&] { name.Free(); });
            BBSupportTracePrintF(1, "GameType:       %s", name.CStr());
        }
        {
            msvc6::MsvcString mode;
            reinterpret_cast<GameTypeNameFn>(0x004C4FB0)(clock, &mode);
            msvc6::UnwindGuard freeMode([&] { mode.Free(); });
            BBSupportTracePrintF(1, "GameMode:       %s", mode.CStr());
        }
        BBSupportTracePrintF(1, "Saved Game:     %s", ::game::CGameSettings::Current()->m_isSavegame ? "Yes" : "No");
        BBSupportTracePrintF(1, "Starting Tick:  %d", ::game::CGameSettings::Current()->m_298);
        BBSupportTracePrintF(1, "Time Delay:\t    %d ms", ::game::CGameSettings::Current()->m_27c);
        BBSupportTracePrintF(1, "Playercount:    %d", ::game::CPlayerManager::NumPlayers());
        BBSupportTracePrintF(1, "Network:\t\t   %s", ::game::net::CNetGame::Current()->flag04 ? "Host" : "Client");
        BBSupportTracePrintF(1, "--------------------------------------------------");

        if (Flag54() != 0 && Field70() != 5) {
            if (ResultTeam() == ::game::CPlayerManager::Team(::game::CPlayerManager::LocalPlayer())) {
                {
                    ::engine::CEvn_Event notice(::engine::EvnEventType::kShowNotice, 1, 0);
                    ::engine::IEventEngine::Current()->SendAMessage(notice);
                }
                ::game::CTextMsgHandler::ShowMessage(
                    0x8CF, static_cast<int>(::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).colour), 1);
                CallFogSlot10();
            } else {
                if (SendSync() != 0)
                    CallFogSlot10();
                {
                    ::engine::CEvn_Event notice(::engine::EvnEventType::kShowNotice, 0, 0);
                    ::engine::IEventEngine::Current()->SendAMessage(notice);
                }
                ::game::CTextMsgHandler::ShowMessage(
                    0x8CE, static_cast<int>(::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).colour), 1);
                /* players 1 to count - 1 (the last player is not visited, as the original) of another team are switched off */
                for (int i = 1; i < ::game::CPlayerManager::NumPlayers(); i++) {
                    if (::game::CPlayerManager::Team(i) != ResultTeam())
                        ::game::CPlayerManager::Info(i).active = 0;
                }
            }
        }
    } else {
        /* the game could not be loaded: two states are queued (0x4DC020 with text 0x960, then 0x4D4A40) */
        const ::GameState message = {reinterpret_cast<::GameStateFactory>(0x004DC020), 0x960};
        ::game::StateList::Instance().PushBack(&message);
        const ::GameState next = {reinterpret_cast<::GameStateFactory>(0x004D4A40), 0};
        ::game::StateList::Instance().PushBack(&next);
        ::game::CGameStateHandler::StateListChanged() = 1;
    }

    const uint32_t startTick = static_cast<uint32_t>(static_cast<::game::CGameType *>(CStateGame::Current()->Session20())->tick);
    SaveTime() = static_cast<int>(static_cast<long long>(static_cast<double>(startTick) *
                                                         static_cast<double>(GAME_VAR(const float, 0x005D6548))));
    recordGuard.Dismiss();
    clockGuard.Dismiss();
    baseGuard.Dismiss();
    return this;
}

/* 0x4c5340 (thiscall, no argument; ret 0): the destructor body. The order is the original's. The vtable is stored at the start
   (0x5D8FB0) and at the end (0x5D816C, the base class), as the original does; the EH state is not reproduced. */
void CStateGame::DestructBody()
{
    *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005D8FB0);
    ::game::CGameType::Current() = nullptr;
    Timed() = 0;
    S4R_GameRun_Exit();
    if (static_cast<::game::CGameType *>(Session20())->IsType4())
        CTutorial::Instance().Teardown();
    ReleaseGuiObjects();
    ::game::CTextMsgHandler::Clear();
    ::engine::IGfxEngine::Current()->SetTickCounterAdress(nullptr);
    ::engine::IEventEngine::Current()->CurrentHandle() = nullptr;
    ::game::net::CNetGame *net = ::game::net::CNetGame::Current();
    CStateGame::Current() = nullptr;
    if (net) {
        net->DeletingDestructor(1);
        ::game::net::CNetGame::Current() = nullptr;
    }
    if (::game::CGameSettings *settings = ::game::CGameSettings::Current()) {
        settings->~CGameSettings();
        game_delete(settings);
        ::game::CGameSettings::Current() = nullptr;
    }
    ::resources::CSoundManager::Current()->StopMusic();
    ::resources::CSoundManager::Current()->StopSounds();
    msvc6::EhVectorDestructorIterator(Records158(), 0x1C, 8, CStateGame_ReleaseRecordString);
    StringAt74().ReleaseShared();
    StringAt60().ReleaseShared();
    *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005D816C);
}

/* 0x4c6430 (cdecl, no argument; ret 0; the ecx is not read): the GUI objects of the game (see the header). The listing, in order:
 * if the controller at 0xA32A30 is set, UnRegisterHandle (IEventEngine::UnRegisterHandle, 0x5C10C4, stdcall: the event engine and the
 * handle), then the handle's slot 1 with flag 1 (its deleting destructor); the pointer is cleared. The GUI engine at 0xA32A0C: the
 * destructor (IAT 0x5C1250, thiscall) and operator delete, then cleared. The start screens' GUI set at 0x7B875C: operator delete,
 * then cleared. Each global is read again after the calls, as the listing does. */
void CStateGame::ReleaseGuiObjects()
{
    void *&controller = GAME_VAR(void *, 0x00A32A30);
    if (controller != nullptr) {
        ::engine::IEventEngine::Current()->UnRegisterHandle(controller);
        if (controller != nullptr) {
            void **vtable = *(void ***)controller;
            ((void (CC_THISCALL *)(void *, int))vtable[1])(controller, 1);
        }
        controller = nullptr;
    }
    ::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current();
    if (gui != nullptr) {
        IGuiEngine_dtor(gui);
        game_delete(gui);
        ::engine::IGuiEngine::Current() = nullptr;
    }
    if (::addons::SStartScreens::GuiSet() != nullptr) {
        game_delete(::addons::SStartScreens::GuiSet());
        ::addons::SStartScreens::GuiSet() = nullptr;
    }
}

/* 0x4c5230 (slot 0; thiscall, one stack argument; ret 4) */
void *CStateGame::DeletingDestructor(uint8_t flags)
{
    DestructBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

} /* namespace game::states::game */

/* 0x4c4950 (hook entry) */
::game::states::game::CStateGame *CC_THISCALL S4R_CStateGame_Construct(::game::states::game::CStateGame *self, int unused)
{
    ::game::states::game::CStateGame *r = self->Construct(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4c5230 (hook entry) */
void *CC_THISCALL S4R_CStateGame_DeletingDestructor(::game::states::game::CStateGame *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4c5340 (hook entry) */
void CC_THISCALL S4R_CStateGame_DestructBody(::game::states::game::CStateGame *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4c6430 (hook entry; cdecl, no arguments, ret 0) */
void CC_CDECL S4R_CStateGame_ReleaseGuiObjects()
{
    ::game::states::game::CStateGame::ReleaseGuiObjects();
    S4R_NO_TAIL_JUMP();
}
