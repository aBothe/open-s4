/**
 * @file CStateLobbyConnect_RebuildSessions.cpp
 * @brief CStateLobbyConnect::RebuildSessionList (0x57D0E0): the session list of the lobby connect screen from the game host's second list
 * @details
 *   0x57D0E0 (cdecl, no arguments, ret 0, no result). Called by CGameHost::QueueListB (0x5773C0) and CGameHost::ExpireListB
 *   (0x5774C0) after the second list changed; the callers ignore its result. Hook: S4R_CStateLobbyConnect_RebuildSessionList.
 *   Boundary (original): the RTTI cast __RTDynamicCast (0x5B03B0), the MSVCP60 string grows (0x5C154C, 0x5C1414), the CRT
 *   _splitpath and wcslen, and the dialog refresh 0x5332E0 (CStateLobbyConnect::RefreshDialog, rebuilt).
 *   Not reproduced by a test: the screen needs a multiplayer lobby with a second list.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "msvc6_runtime.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "game/states/CGameState.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/SListBRecord.hpp"
#include "game/states/lobby/CLobbySession.hpp"
#include "game/states/lobby/CStateLobbyConnect.hpp"

namespace {

const uintptr_t kRunningStateFromType = EXE_ADDRESS(0x00651678); /* RTTI type descriptor of CGameState (the source) */
const uintptr_t kLobbyConnectToType   = EXE_ADDRESS(0x00652518); /* RTTI type descriptor of CStateLobbyConnect (the target) */

/* std::string::assign(text, n) as the original inlines it: _Grow(n, true) (the import), then the copy, the length and the
 * terminator. When the grow fails the string is left as it is. */
void AssignNarrow(msvc6::MsvcString *s, const char *text, unsigned n)
{
    if (!msvcp_string_grow(s, n, true))
        return;
    __builtin_memcpy(s->ptr, text, n);
    s->len = n;
    s->ptr[n] = '\0';
}

/* std::wstring::assign(text, n) as the original inlines it (n characters of two bytes): same steps as AssignNarrow */
void AssignWide(msvc6::MsvcWString *s, const wchar_t *text, unsigned n)
{
    if (!msvcp_wstring_grow(s, n, true))
        return;
    __builtin_memcpy(s->ptr, text, n * sizeof(wchar_t));
    s->len = n;
    s->ptr[n] = L'\0';
}

} /* namespace */

namespace game::states::lobby {

/* 0x57D0E0: the running state must be this screen (the RTTI cast gives null otherwise: nothing happens). For each node of the
 * game host's second list, in order, session i (the state's array) takes the record: the pointer to the session is stored at
 * tail[i]; the map name (record +0x49) is the session's mapFile, the file name (the path's file part, by _splitpath) is its
 * file, the wide name (record +0x09) is its name; the words and flags come from the record. Then SessionCount gets the count,
 * Sessions the tail array, and RefreshDialog runs. */
void CStateLobbyConnect::RebuildSessionList()
{
    CStateLobbyConnect *const lobby = static_cast<CStateLobbyConnect *>(msvc6::RTDynamicCast(
        ::game::states::CGameState::Current(), 0, reinterpret_cast<const void *>(kRunningStateFromType),
        reinterpret_cast<const void *>(kLobbyConnectToType), 0));
    if (lobby == nullptr)
        return;

    ::game::net::CGameHost *const host = ::game::net::CGameHost::Current();
    ::game::net::CGameHost::ListBNode *const sentinel = static_cast<::game::net::CGameHost::ListBNode *>(host->listBHead);
    char **const tail = reinterpret_cast<char **>(lobby->tail);

    int count = 0;
    for (::game::net::CGameHost::ListBNode *node = sentinel->next; node != sentinel; node = node->next) {
        CLobbySession *const s = &lobby->sessions[count];
        tail[count] = reinterpret_cast<char *>(s);
        const ::game::net::SListBRecord *const rec = reinterpret_cast<const ::game::net::SListBRecord *>(&node->key);

        const char *const mapName = reinterpret_cast<const char *>(rec->mapName);
        const unsigned mapNameLen = msvc6::StringOps<char>::Length(mapName);

        s->sessionPlayerCountCopy = rec->sessionPlayerCountCopy;
        s->sessionPlayerCount = rec->sessionPlayerCount;
        s->word38 = 0;
        s->flag3C = rec->byte15A;
        s->hostAddress = rec->key;

        /* the map name's copy (with its NUL) is the path that _splitpath cuts into its parts */
        char path[0x104]; /* MAX_PATH: the listing's path buffer ends where the ext buffer starts (0x104 bytes) */
        __builtin_memcpy(path, mapName, mapNameLen + 1);
        AssignNarrow(&s->mapFile, mapName, mapNameLen);

        s->flag45 = rec->byte168;

        char drive[0x10];
        char dir[0x100];
        char fname[0x100];
        char ext[0x100];
        crt_splitpath(path, drive, dir, fname, ext);
        AssignNarrow(&s->file, fname, msvc6::StringOps<char>::Length(fname));

        const wchar_t *const wideName = reinterpret_cast<const wchar_t *>(rec->wideName);
        AssignWide(&s->name, wideName, static_cast<unsigned>(crt_wcslen(wideName)));

        s->isSavegame = rec->isSavegame;
        ++count;
    }

    SessionCount() = count;
    Sessions() = tail;
    RefreshDialog();
}

} /* namespace game::states::lobby */

void CC_CDECL S4R_CStateLobbyConnect_RebuildSessionList()
{
    game::states::lobby::CStateLobbyConnect::RebuildSessionList();
    S4R_NO_TAIL_JUMP();
}
