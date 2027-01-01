/**
 * @file CGameHost_SlotSwap.cpp
 * @brief CGameHost: swaps two lobby player slots (message handler 0x57B4B0, handler table slot 0x10C)
 * @details
 *   CGameHost (CGameHost.hpp): 0x57B4B0 (thiscall; the object is not read; one stack argument: the SSlotSwapRequest, the
 *   slot indexes at +0 and +8; ret 4; al = 1 on every path). Negative indexes change nothing. Otherwise, in
 *   CGameSettings::Current():
 *     - the host address (m_hostAddress) follows the swap: when it equals m_address[a] it becomes m_address[b], else when it
 *       equals m_address[b] it becomes m_address[a];
 *     - the local player index (m_localPlayerIndex, a signed byte) follows the swap, the second test reading the value the
 *       first one left (so an index equal to b ends as b);
 *     - the arrays m_playerType, m_address, m_dbPlayerId, m_slot, m_1a0, m_1ac, m_258 and m_isFreeSlot are exchanged between
 *       the two slots; m_21c of both slots becomes -1;
 *     - the names are exchanged: m_playerName[a] and m_playerName[b] (assign), and the second names through CopyPlayerName2
 *       (0x578140) and SetPlayerName2 (0x4EFF60). The first name's copy is taken before the arrays change, as in the listing.
 *   Then the lobby is redrawn (CStateLobbyGameSettings::RedrawStep, 0x57D300) on every path.
 *   The names of the fields and the handler are guesses from the lobby code; the exchange itself is read from the listing.
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/SSlotSwapRequest.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "UnwindGuard.hpp"

namespace {

/* the per-slot value exchange of one array: values[a] and values[b] swap (the listing saves a's value first) */
template <class T, unsigned N> void SwapSlotValues(T (&values)[N], int32_t a, int32_t b)
{
    const T first = values[a];
    values[a]     = values[b];
    values[b]     = first;
}

/* the body of 0x57B4B0 for two indexes that are both >= 0 */
void SwapLobbySlots(int32_t a, int32_t b)
{
    game::CGameSettings *const settings = game::CGameSettings::Current();

    /* the host address follows the swap (the first comparison wins: a host equal to a's address is moved to b's) */
    if (settings->m_hostAddress == settings->m_address[a])
        settings->m_hostAddress = settings->m_address[b];
    else if (settings->m_hostAddress == settings->m_address[b])
        settings->m_hostAddress = settings->m_address[a];

    /* the local player index follows the swap: the second test reads the value the first one may have just stored */
    if (static_cast<int8_t>(settings->m_localPlayerIndex) == b)
        settings->m_localPlayerIndex = static_cast<uint8_t>(a);
    if (static_cast<int8_t>(settings->m_localPlayerIndex) == a)
        settings->m_localPlayerIndex = static_cast<uint8_t>(b);

    /* the first name of a (the copy taken before the arrays change, released when the function ends) */
    msvc6::MsvcWString savedName;
    savedName.allocator = settings->m_playerName[a].allocator;
    savedName.ptr       = nullptr;
    savedName.len       = 0;
    savedName.res       = 0;
    savedName.Assign(settings->m_playerName[a]);
    msvc6::UnwindGuard releaseSavedName([&savedName] { savedName.ReleaseShared(); });

    /* the second name of a through CopyPlayerName2 (released when the function ends) */
    msvc6::MsvcWString savedName2;
    settings->CopyPlayerName2(&savedName2, a);
    msvc6::UnwindGuard releaseSavedName2([&savedName2] { savedName2.ReleaseShared(); });

    /* the per-slot arrays are exchanged; m_21c of both slots becomes -1 */
    SwapSlotValues(settings->m_playerType, a, b);
    SwapSlotValues(settings->m_address, a, b);
    SwapSlotValues(settings->m_dbPlayerId, a, b);
    SwapSlotValues(settings->m_slot, a, b);
    SwapSlotValues(settings->m_1a0, a, b);
    SwapSlotValues(settings->m_1ac, a, b);
    SwapSlotValues(settings->m_258, a, b);
    SwapSlotValues(settings->m_isFreeSlot, a, b);
    settings->m_21c[a] = -1;
    settings->m_21c[b] = -1;

    /* the first name: a gets b's name */
    settings->m_playerName[a].Assign(settings->m_playerName[b]);

    /* the second name: a gets b's second name (through SetPlayerName2, which stores only while m_usePlayerName2 is set) */
    {
        msvc6::MsvcWString secondNameB;
        settings->CopyPlayerName2(&secondNameB, b);
        msvc6::UnwindGuard releaseSecondNameB([&secondNameB] { secondNameB.ReleaseShared(); });
        settings->SetPlayerName2(a, secondNameB);
    }

    /* b gets the saved first name, and the saved second name of a */
    settings->m_playerName[b].Assign(savedName);
    settings->SetPlayerName2(b, savedName2);
}

} // namespace

/* 0x57B4B0 (thiscall, one stack argument: the request; ret 4; al = 1). The object is not read. */
bool game::net::CGameHost::OnSwapSlots(const void *arg)
{
    const SSlotSwapRequest *request = static_cast<const SSlotSwapRequest *>(arg);
    const int32_t           a       = request->first;
    const int32_t           b       = request->second;
    if (a >= 0 && b >= 0)
        SwapLobbySlots(a, b);
    game::states::lobby::CStateLobbyGameSettings::RedrawStep();
    return true;
}

/* hook entry point for 0x57B4B0: thiscall, one stack argument; ret 4; al = 1 */
bool CC_THISCALL S4R_CGameHost_OnSwapSlots(game::net::CGameHost *self, const void *arg)
{
    const bool result = self->OnSwapSlots(arg);
    S4R_NO_TAIL_JUMP();
    return result;
}
