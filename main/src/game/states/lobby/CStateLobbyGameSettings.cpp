/**
 * @file CStateLobbyGameSettings.cpp
 * @brief CStateLobbyGameSettings (0x805C bytes, vtable 0x5D9460)
 * @details
 *   `src/game/states/lobby/CStateLobbyGameSettings.cpp` (+ `.hpp`)
 *   factory 0x4CD040, Run 0x4CE330, deleting dtor 0x4CD630, slot 4 FillRecord 0x4D0EF0 (hooked); ctor 0x4CD0A0, body 0x4CD690, HandleEvent 0x4CE550, slot 3 0x4CDB60 stay original
 *   The network game settings screen (STATE_NETGAME). The factory allocates 0x805C bytes and runs the original ctor. Run: a frame at most every 30 ms (the lobby's RunFrame); applies and clears the eight dirty flags at +0x8054 (with a redraw after a change); the network poll when a session exists; when the settings object exists, compares the state code (0x4CF410) with the last one and calls vtable slot 3 with 1 on a change; then 0x4CE440. The deleting dtor runs the original body and frees the object. Run always returns true.
 *   FillRecord (slot 4): fills one player record (0x838 bytes, at +0x004 of this object) from CGameSettings and the string argument, then calls vtable slot 3 with 0 and returns its result.
 *   Checked against the listing: the hook bytes (read from the exe), the factory's branches and each branch of Run and FillRecord against the disassembly. Not run in the game: the screen needs the network session, and the changed-code branch needs a loaded settings object.
 */

/*
 * CStateLobbyGameSettings.cpp - CStateLobbyGameSettings, the network game settings screen (STATE_NETGAME). Rebuilt:
 * the factory 0x4CD040, Run 0x4CE330, the deleting dtor 0x4CD630, slot 4 FillRecord 0x4D0EF0, the redraw step 0x57D300 and
 * the code step 0x4CE440. Still original (called through the boundary defines below): the ctor 0x4CD0A0, body 0x4CD690,
 * HandleEvent 0x4CE550, slot 3 0x4CDB60 and the state code 0x4CF410.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "CInputProcessor.hpp"

using ::game::states::lobby::CStateLobbyGameSettings;
using ::game::states::lobby::RunFrame;

/* the frame clock of Run (the same pair as the lobby screens: a flag byte, and the time of the last render) */
#define g_gsFrameInit   GAME_VAR(uint8_t, 0x007B76CE) /* bit 0: the last render time is set */
#define g_gsLastRender  GAME_VAR(DWORD, 0x007B76C8)
/* the state code of the settings last seen by Run: when the code 0x4CF410 returns changes, slot 3 is called with 1 */
#define g_gsLastCode    GAME_VAR(uint8_t, 0x007B76C1)
/* when this byte is 0, a set dirty flag calls the apply helper (0x4CEF90) before it is cleared; not decoded further */
#define g_gsSkipApply   GAME_VAR(uint8_t, 0x007B7673)

/* boundary: original code called from Run and from the dtor (signatures from the call sites and the ret values) */
#define GS_APPLY_CHANGE  ((void (CC_THISCALL *)(void *, int, int))0x004CEF90) /* ret 8: the apply of one change, args -1, -1 */
#define GS_CODE          ((uint8_t (CC_THISCALL *)(void *))0x004CF410)        /* ret 0: the state code of the settings, in al */
#define g_guiSoundObject GAME_VAR(char *, 0x00A31BF8)                           /* the GUI sound object (its flag at +8, its list at +0xC) */
#define g_gsCodeFlag     GAME_VAR(uint8_t, 0x007B76C4)                           /* set by CodeStep (its name is not known) */
#define GS_BODY          ((void (CC_THISCALL *)(void *))0x004CD690)           /* ret 0: the dtor body (SEH, original) */
#define GS_CTOR          ((void *(CC_THISCALL *)(void *, int))0x004CD0A0)     /* ret 4: the ctor (SEH, original) */
#define NET_GAME_TICK    ((void (CC_THISCALL *)(void *))0x0057C860)           /* ret 0: CNetGame's per-frame poll */

namespace game::states::lobby {

using ::game::states::CGameState;

/* 0x4CD040: the factory (STATE_NETGAME): the object is allocated (game_new, 0x805C bytes), the original ctor 0x4CD0A0
 * runs on it with the int, and its result is returned; a failed allocation returns null. */
CGameState *CC_CDECL CStateLobbyGameSettings::Create(int unused)
{
    void *mem = util::Alloc<CStateLobbyGameSettings>();
    if (mem == nullptr)
        return nullptr;
    return (CGameState *)GS_CTOR(mem, unused);
}

/* 0x4CE330: a frame at most every 30 ms (the RunFrame of LobbyCommon). Then every dirty flag (+0x8054..+0x805B) is
 * applied and cleared; when one was set, the screen is redrawn once more without touching the frame clock. The network
 * poll runs when a session exists. With the settings object present, the state code is compared with the last one: a
 * change calls slot 3 (0x4CDB60) with 1 through the vtable; the code step (0x4CE440) runs either way. Always returns true. */
bool CStateLobbyGameSettings::Run()
{
    RunFrame(g_gsFrameInit, g_gsLastRender);

    bool changed = false;
    for (int i = 0; i < GS_DIRTY_COUNT; ++i) {
        if (m_dirty[i] != 0) {
            if (g_gsSkipApply == 0)
                GS_APPLY_CHANGE(this, -1, -1);
            m_dirty[i] = 0;
            changed = true;
        }
    }
    if (changed) {
        RedrawStep();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }

    if (::game::net::CNetGame::Current() != nullptr)
        NET_GAME_TICK(::game::net::CNetGame::Current());

    if (::game::CGameSettings::Current() != nullptr) {
        uint8_t code = GS_CODE(this);
        if (code != g_gsLastCode) {
            g_gsLastCode = code;
            /* the original calls vtable slot 3 (0x4CDB60) with one int: the raw slot, as the listing does it */
            void **vt = *(void ***)this;
            ((void (CC_THISCALL *)(void *, int))vt[3])(this, 1);
        }
        CodeStep();
    }
    return true;
}

/* 0x57D300 (cdecl, no arguments; ret 0). Dynamic cast of the current state to this class: the original calls __RTDynamicCast
 * (0x5B03B0) with the source type CGameState (0x651678) and the target type of this class (0x6525E0); the result, when not
 * null, gets vtable slot 3 with 1 (the object is the ecx). Then the GUI sound object (0xA31BF8): the byte +8 is tested, and when
 * it is set, the forwarder S4R_ListForward appends 0x403 and 0 to the list at +0xC. The original has no null check on the sound
 * object, so a null object faults here too (kept). The eax that the last call leaves is not reproduced: the result is void. */
void CC_CDECL CStateLobbyGameSettings::RedrawStep()
{
    void *lobby = ((void *(CC_CDECL *)(void *, int, const void *, const void *, int))0x005B03B0)(
        g_pCurrentState, 0, (const void *)0x00651678, (const void *)0x006525E0, 0);
    if (lobby != NULL) {
        void **vt = *(void ***)lobby;
        ((void (CC_THISCALL *)(void *, int))vt[3])(lobby, 1);
    }
    char *sound = g_guiSoundObject;
    if (sound[8] != 0) {
        void *list = *(void **)(sound + 0x0C);
        S4R_ListForward(list, 0x403, 0);
    }
}

/* 0x4CE440 (cdecl, no arguments; ret 0). In a network game (CGameSettings +0x290 == 2) whose byte +0x294 is set, the flag at
 * 0x7B76C4 becomes 1 and the step ends. Otherwise the index from 0x4F1530 (not rebuilt; a signed char, -1 on failure) picks a
 * record of the lobby's array (0x7B765C is this + 4, the m_records array), and the flag is set when the record's m_text24 length
 * (the string's len word at +0x2C) is not 6. */
void CC_CDECL CStateLobbyGameSettings::CodeStep()
{
    const ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    if (settings->m_gameMode == 2 && settings->m_isSavegame != 0) {
        g_gsCodeFlag = 1;
        return;
    }
    const int index = ((int8_t (CC_CDECL *)(void))0x004F1530)();
    const Record *records = GAME_VAR(Record *, 0x007B765C);
    g_gsCodeFlag = records[index].m_text24.len != 6;
}

/* 0x4D0EF0 (thiscall, two stack arguments: the record and a string; ret 8). No EH frame in this function.
 * The record gets the settings' bits and strings in the listing's order; the string copies are the MSVC6
 * basic_string::assign bodies of the listing, called through the MSVCP60 wrappers (the self-assign and shared-buffer
 * branches are inside the library). "Conflict Mode" is the literal at 0x6526DC. Then vtable slot 3 of this object is
 * called with 0, and eax is returned as the call left it (the original's return value is slot 3's). */
int CStateLobbyGameSettings::FillRecord(Record *rec, const msvc6::MsvcString *name)
{
    ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    rec->m_05c = settings->m_4a7;
    rec->m_text14.Assign(*name);
    rec->m_05a = m_41c4;
    rec->m_list = m_records;
    rec->m_name.Assign(settings->m_name);
    rec->m_text34.Assign("Conflict Mode");
    rec->m_0a9 = 1;
    rec->m_0a8 = 0;
    rec->m_0ab = settings->m_isSavegame;
    rec->m_05b = (settings->m_isSinglePlayer == 0);
    rec->m_059 = (settings->m_317 == 0);
    rec->m_050 = settings->m_sessionPlayerCount;
    void **vt = *(void ***)this;
    return ((int (CC_THISCALL *)(void *, int))vt[3])(this, 0);
}

}

/* 0x4CD630: the body (original, 0x4CD690), then the object is freed (game_delete, 0x5AFEF6) when flags bit 0 is set */
::game::states::lobby::CStateLobbyGameSettings *CC_THISCALL S4R_CStateLobbyGameSettings_DeletingDtor(CStateLobbyGameSettings *self, int flags)
{
    GS_BODY(self);
    if (flags & 1)
        util::Free(self);
    return self;
}

/* hook entry point for 0x4CE440: the code step, no arguments, no result */
void CC_CDECL S4R_CStateLobbyGameSettings_CodeStep()
{
    CStateLobbyGameSettings::CodeStep();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point for 0x57D300: the redraw step, no arguments, no result */
void CC_CDECL S4R_CStateLobbyGameSettings_RedrawStep()
{
    CStateLobbyGameSettings::RedrawStep();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point: a qualified call, so the rebuilt Run is used for this class (the vtable slot still points here) */
bool CC_THISCALL S4R_CStateLobbyGameSettings_Run(CStateLobbyGameSettings *self) { return self->CStateLobbyGameSettings::Run(); }

/* hook entry point for 0x4D0EF0 (slot 4): the result of FillRecord is returned in eax */
int CC_THISCALL S4R_CStateLobbyGameSettings_FillRecord(CStateLobbyGameSettings *self, CStateLobbyGameSettings::Record *rec, const msvc6::MsvcString *name)
{
    int r = self->FillRecord(rec, name);
    S4R_NO_TAIL_JUMP();
    return r;
}
