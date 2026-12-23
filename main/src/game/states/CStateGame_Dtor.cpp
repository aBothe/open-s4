/**
 * @file CStateGame_Dtor.cpp
 * @brief CStateGame: the scalar deleting destructor (0x4C5230, vtable slot 0)
 * @details
 *   The listing: the body (0x4C5340, DestructBody, ported here; its EH frame is not reproduced), then operator delete
 *   (0x5AFEF6) when bit 0 of the flags is set; returns this.
 */

/* CStateGame_Dtor.cpp - CStateGame's scalar deleting destructor */
#include "s4.h"
#include "msvc6_ehvec.h"
#include "msvc6_string.h"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CSoundManager.hpp"

/* the calls of the body that are not rebuilt (their names are not known yet) */
#define CSTATEGAME_CALL_4E5270      ((void (CC_CDECL *)(void))0x004E5270)
#define CSTATEGAME_CALL_4BBFD0      ((void (CC_THISCALL *)(void *))0x004BBFD0) /* CTutorial object (0x7B3F98) */

/* the element destructor of the record array (0x4C5300): releases the MsvcString at the record's start */
static void CC_THISCALL CStateGame_ReleaseRecordString(void *record)
{
    static_cast<msvc6::MsvcString *>(record)->ReleaseShared();
}

namespace game::states::game {

/* 0x4c5340 (thiscall, no argument; ret 0): the destructor body. The order is the original's. The vtable is stored at the start
   (0x5D8FB0) and at the end (0x5D816C, the base class), as the original does; the EH state is not reproduced. */
void CStateGame::DestructBody()
{
    *reinterpret_cast<const void **>(this) = reinterpret_cast<const void *>(0x005D8FB0);
    ::game::CGameType::Current() = nullptr;
    Timed() = 0;
    CSTATEGAME_CALL_4E5270();
    if (static_cast<::game::CGameType *>(Session20())->IsType4())
        CSTATEGAME_CALL_4BBFD0((void *)0x007B3F98);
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
        ((bool (CC_STDCALL *)(::engine::IEventEngine *, void *))IAT_PTR(0x005C10C4))(::engine::IEventEngine::Current(), controller);
        if (controller != nullptr) {
            void **vtable = *(void ***)controller;
            ((void (CC_THISCALL *)(void *, int))vtable[1])(controller, 1);
        }
        controller = nullptr;
    }
    ::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current();
    if (gui != nullptr) {
        ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1250))(gui);
        game_delete(gui);
        ::engine::IGuiEngine::Current() = nullptr;
    }
    if (g_pStartScreensGuiSet != nullptr) {
        game_delete(g_pStartScreensGuiSet);
        g_pStartScreensGuiSet = nullptr;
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
