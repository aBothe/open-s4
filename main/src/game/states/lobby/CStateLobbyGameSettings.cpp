/**
 * @file CStateLobbyGameSettings.cpp
 * @brief CStateLobbyGameSettings (0x805C bytes, vtable 0x5D9460)
 * @details
 *   `src/game/states/lobby/CStateLobbyGameSettings.cpp` (+ `.hpp`)
 *   factory 0x4CD040, Run 0x4CE330, deleting dtor 0x4CD630, slot 4 FillRecord 0x4D0EF0 (hooked); body 0x4CD690 (DtorBody) rebuilt; ctor 0x4CD0A0 stays original
 *   The network game settings screen (STATE_NETGAME). The factory allocates 0x805C bytes and runs the original ctor. Run: a frame at most every 30 ms (the lobby's RunFrame); applies and clears the eight dirty flags at +0x8054 (with a redraw after a change); the network poll when a session exists; when the settings object exists, compares the state code (0x4CF410) with the last one and calls vtable slot 3 with 1 on a change; then 0x4CE440. The deleting dtor runs the original body and frees the object. Run always returns true.
 *   FillRecord (slot 4): fills one player record (0x838 bytes, at +0x004 of this object) from CGameSettings and the string argument, then calls vtable slot 3 with 0 and returns its result.
 *   Checked against the listing: the hook bytes (read from the exe), the factory's branches and each branch of Run and FillRecord against the disassembly. Not run in the game: the screen needs the network session, and the changed-code branch needs a loaded settings object.
 */

/*
 * CStateLobbyGameSettings.cpp - CStateLobbyGameSettings, the network game settings screen (STATE_NETGAME). Rebuilt:
 * the factory 0x4CD040, Run 0x4CE330, the deleting dtor 0x4CD630, slot 4 FillRecord 0x4D0EF0, the redraw step 0x57D300 and
 * the code step 0x4CE440, the body 0x4CD690 (DtorBody) and the ctor 0x4CD0A0 (Construct, ConstructTail).
 * Slot 3 0x4CDB60 is in CStateLobbyGameSettings_Update.cpp. The state code 0x4CF410 is CGameSettings::StateCode.
 */
#include "engine/ExeImage.hpp"
#include "game/net/CGameHost.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CLineList.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "CInputProcessor.hpp"
#include "msvc6_ehvec.h"
#include "StoreVtable.hpp"
#include "game/states/CGameState.hpp"
#include "game/net/CNetGame.hpp"
#include "resources/CGfxManager.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/CStateBriefing.hpp"

using ::game::states::lobby::CStateLobbyGameSettings;
using ::game::states::lobby::RunFrame;

/* the frame clock of Run (the same pair as the lobby screens: a flag byte, and the time of the last render) */
/* the state code of the settings last seen by Run: when the code 0x4CF410 returns changes, slot 3 is called with 1 */
/* when this byte is 0, a set dirty flag calls the apply helper (0x4CEF90) before it is cleared; not decoded further */
/* the second flag of the dtor body: with CStateLobbyGameSettings::SkipApply() set, the body applies a change (0x4CEF90, args 0, 0); not decoded further */

/* the MSVCP60 append of a string (basic_string::append(const char *, size), thiscall) */
/* the MSVCP60 assign that the listing of ClearTexts calls (basic_string::_Copy(unsigned), thiscall, one argument) */
/* the library's destructor of a std::string (char), called once per string of the array at +0x41D0 (its IAT slot) */
/* boundary: the element constructor of a player record (SLobbyPlayerSlot, 0x4D0550, thiscall, ret 0; original) */
#define GS_RECORD_CTOR          ((void(CC_THISCALL *)(void *))EXE_ADDRESS(0x004D0550))
/* the MSVCP60 default constructor of std::string (0x5C14CC, the element constructor of the listing's vector construction) */
#define GS_STRING_DEFAULT_CTOR  ((void(CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C14CC)))

namespace game::states::lobby {

using ::game::states::CGameState;

/* 0x4CD040: the factory (STATE_NETGAME): the object is allocated (game_new, 0x805C bytes), the constructor (Construct,
 * 0x4CD0A0) runs on it with the flag, and the object is returned; a failed allocation returns null. */
CGameState *CC_CDECL CStateLobbyGameSettings::Create(int flag)
{
    void *mem = util::Alloc<CStateLobbyGameSettings>();
    if (mem == nullptr)
        return nullptr;
    return static_cast<CStateLobbyGameSettings *>(mem)->Construct(flag);
}

/* 0x4CE330: a frame at most every 30 ms (the RunFrame of LobbyCommon). Then every dirty flag (+0x8054..+0x805B) is
 * applied and cleared; when one was set, the screen is redrawn once more without touching the frame clock. The network
 * poll runs when a session exists. With the settings object present, the state code is compared with the last one: a
 * change calls slot 3 (0x4CDB60) with 1 through the vtable; the code step (0x4CE440) runs either way. Always returns true. */
bool CStateLobbyGameSettings::Run()
{
    RunFrame(CStateLobbyGameSettings::FrameInit(), CStateLobbyGameSettings::LastRender());

    bool changed = false;
    for (int i = 0; i < GS_DIRTY_COUNT; ++i) {
        if (m_dirty[i] != 0) {
            if (CStateLobbyGameSettings::SkipApply() == 0)
                ApplyChange(-1, -1);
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
        S4R_CNetGame_Poll(::game::net::CNetGame::Current()); /* 0x57C860: CNetGame's per-frame poll */

    if (::game::CGameSettings::Current() != nullptr) {
        uint8_t code = ::game::CGameSettings::StateCode();
        if (code != CStateLobbyGameSettings::LastCode()) {
            CStateLobbyGameSettings::LastCode() = code;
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
 * null, gets vtable slot 3 with 1 (the object is the ecx). Then the CGameHost (0xA31BF8): when isHost is set, the
 * forwarder S4R_ListForward hands 0x403 and 0 to its sendTarget. The original has no null check on the host, so without
 * one it faults here too (kept). The eax that the last call leaves is not reproduced: the result is void. */
void CC_CDECL CStateLobbyGameSettings::RedrawStep()
{
    void *lobby = msvc6::RTDynamicCast(
        ::game::states::CGameState::Current(), 0, (const void *)EXE_ADDRESS(0x00651678), (const void *)EXE_ADDRESS(0x006525E0), 0);
    if (lobby != NULL) {
        void **vt = *(void ***)lobby;
        ((void (CC_THISCALL *)(void *, int))vt[3])(lobby, 1);
    }
    ::game::net::CGameHost *const host = ::game::net::CGameHost::Current();
    if (host->isHost != 0)
        S4R_ListForward(host->sendTarget, 0x403, 0);
}

/* 0x4CEEE0 (thiscall, two stack arguments: the name and the text; ret 8). The object in ecx is not used. The original frame is one
 * block of 0x300 bytes with three 0x100-byte buffers: the name converted to narrow text (at +0), the text converted (at +0x100)
 * and the line (at +0x200). Only the first buffer is zeroed (rep stosd of 0x40 dwords). The narrow name is cut after twelve
 * characters: when byte 12 is not 0, it becomes '.' and byte 13 becomes 0. The line is "%s: %s" of the two narrow strings and
 * goes to CLineList::AddLineShowLast (0x5392F0). Bug of the original kept: nothing checks the sizes, so a converted name or text
 * of 0x100 bytes or more runs into the next buffer, and a line of 0x100 bytes or more runs past the block (BUGS.md). The C++
 * frame has the same three buffers, but an overrun past the block is not the original's stack layout. */
void CStateLobbyGameSettings::AddNamedLine(const wchar_t *name, const wchar_t *text)
{
    char frame[0x300];
    char *nameBuf = frame;
    char *textBuf = frame + 0x100;
    char *line    = frame + 0x200;
    __builtin_memset(nameBuf, 0, 0x100);

    const int nameLen = (int)crt_wcstombs(nameBuf, name, crt_wcslen(name));
    nameBuf[nameLen]  = '\0';
    if (nameBuf[12] != '\0') {
        nameBuf[12] = '.';
        nameBuf[13] = '\0';
    }
    const int textLen = (int)crt_wcstombs(textBuf, text, crt_wcslen(text));
    textBuf[textLen]  = '\0';
    crt_sprintf(line, "%s: %s", nameBuf, textBuf);
    ::game::CLineList::AddLineShowLast(line);
}

/* 0x57D350 (cdecl, two stack arguments: the name and the text; ret 0). The current state is cast to this class (__RTDynamicCast
 * with the source type CGameState 0x651678 and the target type 0x6525E0, as RedrawStep does); when the result is not null, its
 * vtable slot 3 runs with 1. Then AddNamedLine runs; the original passes the result in ecx, which AddNamedLine does not use. */
void CC_CDECL CStateLobbyGameSettings::ShowNamedLine(const wchar_t *name, const wchar_t *text)
{
    void *lobby = msvc6::RTDynamicCast(
        ::game::states::CGameState::Current(), 0, (const void *)EXE_ADDRESS(0x00651678), (const void *)EXE_ADDRESS(0x006525E0), 0);
    if (lobby != NULL) {
        void **vt = *(void ***)lobby;
        ((void (CC_THISCALL *)(void *, int))vt[3])(lobby, 1);
    }
    AddNamedLine(name, text);
}

/* 0x4CE440 (cdecl, no arguments; ret 0). In a network game (CGameSettings +0x290 == 2) whose byte +0x294 is set, the flag at
 * 0x7B76C4 becomes 1 and the step ends. Otherwise the index from 0x4F1530 (CGameSettings::FindLocalPlayerIndex; a signed char, -1 on failure) picks a
 * record of the lobby's array (0x7B765C is this + 4, the m_records array), and the flag is set when the record's m_text24 length
 * (the string's len word at +0x2C) is not 6. */
void CC_CDECL CStateLobbyGameSettings::CodeStep()
{
    const ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    if (settings->m_gameMode == 2 && settings->m_isSavegame != 0) {
        CStateLobbyGameSettings::CodeFlag() = 1;
        return;
    }
    const int index = ::game::CGameSettings::FindLocalPlayerIndex();
    const Record *records = ::game::states::lobby::CStateLobbyGameSettings::Records();
    CStateLobbyGameSettings::CodeFlag() = records[index].m_text24.len != 6;
}

/* 0x4CD650 (thiscall, no argument; ret 0): the record destructor, called by DtorBody for each record. The listing releases the
 * wide string whose object is at element +8 (buffer pointer +0xC, length +0x10, capacity +0x14): the MSVC6 wstring release,
 * with the count byte at buffer[-1] and the block starting one wchar (2 bytes) before the buffer. NOTE: the element
 * constructor 0x4D0550 builds that string at +8, but the Record struct of the header (used by FillRecord) names a string at
 * +4; the two layouts are not reconciled. */
void CStateLobbyGameSettings::Record::Destroy()
{
    msvc6::MsvcString *text = reinterpret_cast<msvc6::MsvcString *>(reinterpret_cast<uint8_t *>(this) + 0x08);
    if (text->ptr != nullptr) {
        const uint8_t count = static_cast<uint8_t>(text->ptr[-1]);
        if (count == 0 || count == 0xFF)
            game_delete(text->ptr - 2);
        else
            text->ptr[-1] = static_cast<char>(count - 1);
    }
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
}

/* 0x4CDA80 (thiscall, no argument; ret 0): clears the 1000 strings at +0x41D0 (m_texts) to the constant text at 0x6829C4.
 * Per string (the listing's branches): a buffer with a count byte in 1..0xFE and a non-empty text gets _Copy(len) and the copy;
 * a count-0/0xFF or missing buffer with an empty text is Tidy(true); with a non-empty text the buffer is reused when its
 * capacity is at most 0x1F and at least len, else Tidy(true) and _Copy(len). An empty text with a shared buffer drops one
 * reference and clears the three words. The copy writes the text, its length and the terminator. The listing measures the
 * constant with repne scasb on every pass; here it is measured once (the bytes never change). The listing's length_error
 * check (len above npos - 2) cannot fire for this constant. Finally +0x41C8 is cleared. */
void CStateLobbyGameSettings::ClearTexts()
{
    const char *text = engine::IGuiEngine::EmptyText();
    unsigned len = 0;
    while (text[len] != '\0')
        len++;
    const int count = static_cast<int>(sizeof(m_texts) / sizeof(m_texts[0]));
    for (int i = 0; i < count; i++) {
        msvc6::MsvcString &s = m_texts[i];
        const bool shared = s.ptr != nullptr && s.ptr[-1] != 0 && static_cast<uint8_t>(s.ptr[-1]) != 0xFF;
        if (shared) {
            if (len == 0) {
                s.ptr[-1] = static_cast<char>(static_cast<uint8_t>(s.ptr[-1]) - 1);
                s.ptr = nullptr;
                s.len = 0;
                s.res = 0;
                continue;
            }
            msvcp_string_copy_buffer(&s, len);
        } else {
            if (len == 0) {
                s.Free();
                continue;
            }
            if (s.res > 0x1Fu || s.res < len) {
                s.Free();
                msvcp_string_copy_buffer(&s, len);
            }
        }
        __builtin_memcpy(s.ptr, text, len);
        s.len = len;
        s.ptr[len] = '\0';
    }
    m_41c8 = 0;
}

/* the element destructor of the record array (0x4CD650, Record::Destroy): thiscall, one argument (the record) */
static void CC_THISCALL CStateLobbyGameSettings_DestroyRecord(void *record)
{
    static_cast<CStateLobbyGameSettings::Record *>(record)->Destroy();
}

/* 0x4CD690 (thiscall, no stack argument; ret 0): the body of the deleting dtor. The original's SEH frame only cleans up while
 * unwinding, so it is not reproduced; the normal path keeps the order of the listing. The vtable of this class is stored
 * first; when the byte 0x7B7673 and the byte 0x7B76C0 are both set, the change apply (0x4CEF90, thiscall) runs with (0, 0).
 * Then the dialog m_dialog is closed (IGuiEngine::CloseDialog), the original 0x4CDA80 clears the strings, the 1000 strings at
 * +0x41D0 are destroyed last first with the library's string destructor (the element iterator of msvc6_ehvec.h), the eight
 * player records at +4 with the original record destructor 0x4CD650, and the base vtable (CGameState) is stored.
 * Note for the record destructor: 0x4CD650 clears the string whose buffer pointer is at record +0xC, while FillRecord
 * assigns m_name at record +4 (its buffer pointer at +8). Not resolved here: the original's behaviour is kept by calling it. */
void CStateLobbyGameSettings::DtorBody()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D9460)));
    if (CStateLobbyGameSettings::SkipApply() != 0 && CStateLobbyGameSettings::ApplyOnDtor() != 0)
        ApplyChange(0, 0);
    engine::IGuiEngine::Current()->CloseDialog(m_dialog);
    ClearTexts();
    msvc6::EhVectorDestructorIterator(m_texts, sizeof(m_texts[0]), (int32_t)(sizeof(m_texts) / sizeof(m_texts[0])), msvcp_string_dtor);
    msvc6::EhVectorDestructorIterator(m_records, sizeof(Record), GS_RECORD_COUNT, CStateLobbyGameSettings_DestroyRecord);
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D816C)));
}

/* the logo directory "Logo\Current" assigned to a string: Grow (keep), copy, Eos (the listing's inline assign) */
static void AssignLogoDir(msvc6::MsvcString &s)
{
    static const char kLogoDir[] = "Logo\\Current";
    unsigned n = (unsigned)(sizeof(kLogoDir) - 1);
    if (MSVCP60_Grow(&s, n, true)) {
        memcpy(s.ptr, kLogoDir, n);
        s.len = n;
        s.ptr[n] = '\0';
    }
}

/* the inline append of the listing (0x4CEF90, the branch with a < 0 or b < 0): Grow (not keep), copy, Eos */
static void AppendInline(msvc6::MsvcString &s, const char *text, unsigned n)
{
    if (n == 0)
        return;
    unsigned len = s.len;
    if (MSVCP60_Grow(&s, len + n, false)) {
        memcpy(s.ptr + len, text, n);
        s.len = len + n;
        s.ptr[len + n] = '\0';
    }
}

/* the error dialog of a failed step of the constructor: the cursor is reset and the message box state (text 0x95E) is queued;
 * the caller writes its trace line first. The flag 0x7B93DC is set after the push, as the listing does. */
static void QueueErrorDialog()
{
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    ::game::CGameStateHandler::PushState(STATE_MESSAGE, 0x95E);
    ::game::CGameStateHandler::StateListChanged() = 1;
}

/* the logo copy of the constructor, run when the first EnableGfxFile(1, 8, true, -1) failed: each of the eight strings texts[k]
 * is copied to "Logo\Current\HerFig_k.png" (CopyFileA without the no-overwrite flag); then the RTCompiler check (a non-zero
 * result is an error) and EnableGfxFile again. Returns false when an error dialog was queued. The path string is released on
 * every exit, as the listing releases it before it leaves. */
static bool CopyLogosAndCheckCompiler(const msvc6::MsvcString *texts)
{
    msvc6::MsvcString path;
    path.InitEmpty();
    msvc6::UnwindGuard releasePath([&] { path.ReleaseShared(); });
    for (int k = 0; k < 8; k++) {
        char fileName[0x40];
        crt_sprintf(fileName, "\\HerFig_%d.png", k);
        AssignLogoDir(path);
        AppendInline(path, fileName, (unsigned)strlen(fileName));
        const char *from = texts[k].CStr();
        const char *to = path.CStr();
        if (CopyFileA(from, to, FALSE) == 0) {
            S4R_Trace("::CopyFile() %s -> %s failed!", from, to);
            QueueErrorDialog();
            return false;
        }
    }
    if (CStateLobbyGameSettings::CheckRtCompiler() != 0) {
        S4R_Trace("Display Error-Dialog (No RTCompiler-Error)");
        QueueErrorDialog();
        return false;
    }
    if (!::resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1)) {
        S4R_Trace("Display Error-Dialog (Userflags compile error)");
        QueueErrorDialog();
        return false;
    }
    return true;
}

/* 0x4CD0A0 (thiscall, one stack argument: the flag; ret 4; returns this). The original's unwind frame has two actions: the eight
 * records (state 1) and the 1000 strings (state 2). Here they are two guards, dismissed once the whole setup has run. The base
 * vtable (CGameState 0x5D816C) is stored first, the derived one (0x5D9460) after the strings, as the listing does. The base's own
 * unwind action (0x4BD2E0, the CGameState part) has nothing to release here and is not called. */
CStateLobbyGameSettings *CStateLobbyGameSettings::Construct(int flag)
{
    const int32_t textCount = static_cast<int32_t>(sizeof(m_texts) / sizeof(m_texts[0]));
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D816C)));
    msvc6::EhVectorConstructorIterator(m_records, sizeof(Record), GS_RECORD_COUNT, GS_RECORD_CTOR, CStateLobbyGameSettings_DestroyRecord);
    msvc6::UnwindGuard destroyRecords([this] {
        msvc6::EhVectorDestructorIterator(m_records, sizeof(Record), GS_RECORD_COUNT, CStateLobbyGameSettings_DestroyRecord);
    });
    msvc6::EhVectorConstructorIterator(m_texts, sizeof(m_texts[0]), textCount, GS_STRING_DEFAULT_CTOR, msvcp_string_dtor);
    msvc6::UnwindGuard destroyTexts([this] {
        msvc6::EhVectorDestructorIterator(m_texts, sizeof(m_texts[0]), textCount, msvcp_string_dtor);
    });
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D9460)));
    ConstructTail(flag);
    destroyTexts.Dismiss();
    destroyRecords.Dismiss();
    return this;
}

/* the rest of the constructor after the vtable and the two arrays: the dirty flags and the free slots of the map, the title of the
 * map as the summary record (FillRecord), the local player's index, the random entries, the Userflags and the logo files, and the
 * open of the dialog. The early exits are the listing's error branches, each with its dialog queued. */
void CStateLobbyGameSettings::ConstructTail(int flag)
{
    m_41c4 = (flag != 0) ? 1 : 0;
    ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    for (int i = 0; i < GS_DIRTY_COUNT; ++i) {
        m_dirty[i] = 0;
        /* slot 0 is never marked; the other slots are marked unless they are a player of type 2 or 3 with race 3 */
        if (settings == nullptr || settings->m_gameMode != 2 || settings->isHost == 0 || i == 0)
            continue;
        const int playerType = settings->m_playerType[i];
        const bool keepsSlot = (playerType == 2 || playerType == 3) && settings->m_race[i] == 3;
        if (!keepsSlot)
            settings->m_isFreeSlot[i] = 1;
    }

    {
        msvc6::MsvcString title;
        msvc6::UnwindGuard freeTitle([&] { title.Free(); });
        settings->GetMapTitle(&title);
        FillRecord(&SummaryRecord(), &title);
    }

    settings = ::game::CGameSettings::Current();
    m_localPlayerIndex = static_cast<int32_t>(static_cast<int8_t>(settings->m_localPlayerIndex));
    if (settings->m_30c == 3 && settings->m_isSavegame == 0)
        ::game::CGameSettings::RandomizeEntries();

    ::resources::CGfxManager::Current()->DisableGfxFile(1);
    ::game::states::campaigns::CStateBriefing::CopyGfx35To1();
    CheckRtCompiler();
    if (!CollectLogoFiles()) {
        S4R_Trace("Display Error-Dialog (No Userflags found)");
        QueueErrorDialog();
        return;
    }
    if (!::resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1) && !CopyLogosAndCheckCompiler(m_texts))
        return;

    Update(false);
    OpenDialog();
    ApplyChange(0, 0);
    DrawMapPreview();
    if (CursorFlag7674() == 0)
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
}

/* 0x4CEF90 (thiscall, two stack arguments a and b; ret 8): the apply of one change, called by Run with (-1, -1) and by the dtor
 * body with (0, 0). Gfx file 1 is disabled first (0x587EA0 = CGfxManager::DisableGfxFile). Then, when the settings and the network
 * object exist, the local player's index comes from FindLocalPlayerIndex (0x4F1530). With a >= 0 and b >= 0, each of the eight
 * logo indexes of the settings (+0x158) copies the logo file named by m_texts[index] to "Logo\Current\HerFig_k.png" (CopyFileA,
 * k = 0..7); otherwise only the local player's logo is copied, to "Logo\Current\HerFig_<local index>.png". A failed copy is traced
 * ("::CopyFile() %s -> %s failed!"). Then the check 0x4CF910 (its non-zero result is traced) and CGfxManager::EnableGfxFile(1, 8,
 * 1, -1) (a false result is traced) run, and the path string is released.
 * Not reproduced: the length_error checks of the inline append (they cannot fire: npos minus a short length), the SEH frame of
 * the original (it only releases the path string while unwinding). */
void CStateLobbyGameSettings::ApplyChange(int a, int b)
{
    ::resources::CGfxManager::Current()->DisableGfxFile(1);
    msvc6::MsvcString path;
    path.InitEmpty();
    char buf[0x40];
    ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    if (settings == nullptr || ::game::net::CNetGame::Current() == nullptr) {
        path.Free();
        return;
    }
    int sel = ::game::CGameSettings::FindLocalPlayerIndex();
    if (::game::CGameSettings::Current() == nullptr) {
        path.Free();
        return;
    }
    if (a >= 0 && b >= 0) {
        for (int k = 0; k < 8; k++) {
            crt_sprintf(buf, "\\HerFig_%d.png", k);
            AssignLogoDir(path);
            msvcp_string_append(&path, buf, (unsigned)strlen(buf));
            const char *from = m_texts[settings->m_158[k]].CStr();
            const char *to = path.CStr();
            if (CopyFileA(from, to, FALSE) == 0)
                S4R_Trace("::CopyFile() %s -> %s failed!", from, to);
        }
    } else {
        crt_sprintf(buf, "\\HerFig_%d.png", sel);
        AssignLogoDir(path);
        AppendInline(path, buf, (unsigned)strlen(buf));
        const char *from = m_texts[settings->m_158[sel]].CStr();
        const char *to = path.CStr();
        if (CopyFileA(from, to, FALSE) == 0)
            S4R_Trace("::CopyFile() %s -> %s failed!", from, to);
    }
    if (CheckRtCompiler() != 0)
        S4R_Trace("Display Error-Dialog (No RTCompiler-Error)");
    if (!::resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1))
        S4R_Trace("Display Error-Dialog (Userflags compile error)");
    path.ReleaseShared();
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

/* 0x4CD630: the body (DtorBody, 0x4CD690), then the object is freed (game_delete, 0x5AFEF6) when flags bit 0 is set */
::game::states::lobby::CStateLobbyGameSettings *CC_THISCALL S4R_CStateLobbyGameSettings_DeletingDtor(CStateLobbyGameSettings *self, int flags)
{
    self->DtorBody();
    if (flags & 1)
        util::Free(self);
    return self;
}

/* hook entry point for 0x4CD690: the body of the dtor, no stack argument, no result */
void CC_THISCALL S4R_CStateLobbyGameSettings_DtorBody(CStateLobbyGameSettings *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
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

/* hook entry point for 0x4CEEE0: the object in ecx is not used (AddNamedLine is static) */
void CC_THISCALL S4R_CStateLobbyGameSettings_AddNamedLine(::game::states::lobby::CStateLobbyGameSettings *self, const wchar_t *name,
                                                          const wchar_t *text)
{
    (void)self;
    CStateLobbyGameSettings::AddNamedLine(name, text);
    S4R_NO_TAIL_JUMP();
}

/* hook entry point for 0x57D350: the name and the text, cdecl, no result */
void CC_CDECL S4R_CStateLobbyGameSettings_ShowNamedLine(const wchar_t *name, const wchar_t *text)
{
    CStateLobbyGameSettings::ShowNamedLine(name, text);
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

/* hook entry point for 0x4CDA80: ClearTexts, thiscall, ret 0 */
void CC_THISCALL S4R_CStateLobbyGameSettings_ClearTexts(CStateLobbyGameSettings *self)
{
    self->ClearTexts();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point for 0x4CD650: Record::Destroy, thiscall, ret 0 */
void CC_THISCALL S4R_CStateLobbyGameSettings_RecordDestroy(CStateLobbyGameSettings::Record *rec)
{
    rec->Destroy();
    S4R_NO_TAIL_JUMP();
}

/* hook entry point for 0x4CEF90: thiscall, two stack arguments (ret 8), no result */
void CC_THISCALL S4R_CStateLobbyGameSettings_ApplyChange(CStateLobbyGameSettings *self, int a, int b)
{
    self->ApplyChange(a, b);
    S4R_NO_TAIL_JUMP();
}

/* hook entry point for 0x4CD0A0: the constructor, thiscall, one stack argument (the flag), ret 4; returns this in eax */
CStateLobbyGameSettings *CC_THISCALL S4R_CStateLobbyGameSettings_Construct(CStateLobbyGameSettings *self, int flag)
{
    CStateLobbyGameSettings *result = self->Construct(flag);
    S4R_NO_TAIL_JUMP();
    return result;
}
