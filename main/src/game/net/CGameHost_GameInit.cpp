/**
 * @file CGameHost_GameInit.cpp
 * @brief CGameHost::OnGameInitFinished: the game init handshake (this machine and each client report that the game is set up)
 * @details
 *   0x57AB40 (handler table slot 0x7C; thiscall, one stack argument: null for this machine, else the message of a client;
 *   ret 4; al = 1). The name is a guess. The local's exception frame of the original (cleanup only) is not reproduced.
 *   The semi-sync sleep is the average of the human players' values (m_258) over the human count minus one; the event 0xFA7
 *   carries that average as its wParam (the CEvn_Event constructor reads the engine's current handle, as the listing does).
 */
#include "msvc6.h"
#include "util/Traces.hpp"
#include "CInputProcessor.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CClientList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CSimpleNet.hpp"
#include "Win32Imports.h"

/* 0x57AB40 (handler table slot 0x7C; thiscall, one stack argument: null for this machine, else the client's message; ret 4;
   al = 1). The notReadyStamp is set to timeGetTime() once. Null: this machine is finished (unk3C = 1). Else the sender's address
   (the engine's slot 9) is flagged in the client list. Then: when not every client is flagged, nothing more; when this machine
   is not finished, nothing more; else 0x3FB goes to every client (SendToEachClient, sendMode 1), the semi-sync sleep is set up
   from the humans' values when there is more than one other human (the event 0x0FA7 with the average as wParam), and 0x3F7 goes
   to the send target. */
bool game::net::CGameHost::OnGameInitFinished(const void *message)
{
    if (notReadyStamp == 0)
        notReadyStamp = winapi::winmm::timeGetTime();

    auto *const net = static_cast<CSimpleNet *>(engine);
    if (message == nullptr) {
        S4R_Trace("CGameHost.cpp: Game init finished!");
        unk3C = 1;
    } else {
        const uint32_t sender = net->ReturnDword17C();
        clients->SetFlagByAddress(sender, 1);
        S4R_Trace("CGameHost.cpp: Client %s is finished with game init!", net->StoreAddressAndConvert(sender));
    }

    if (!clients->AllFlagged()) {
        S4R_Trace("CGameHost.cpp: Not all clients finished with game init... !");
    } else if (unk3C == 0) {
        S4R_Trace("CGameHost.cpp: Everyone's but host (me) finished with game init... !");
    } else {
        S4R_Trace("CGameHost.cpp: Everyone's finished with game init... Now start 1st tick!");
        SendToEachClient(0x3FB, nullptr, 0, nullptr, 0, 1);

        game::CGameSettings *const settings = game::CGameSettings::Current();
        uint32_t latencySum = 0;
        int32_t  humans = 0;
        for (int32_t player = 0; player < settings->m_sessionPlayerCount; ++player) {
            if (settings->m_playerType[player] == 1) {
                latencySum += static_cast<uint32_t>(settings->m_258[player]);
                ++humans;
            }
        }
        /* the divisor is the human count minus one as an unsigned value: zero humans give 0xFFFFFFFF (the original's div) */
        const uint32_t otherHumans = static_cast<uint32_t>(humans - 1);
        if (otherHumans != 0) {
            const uint32_t sleepMilliseconds = latencySum / otherHumans;
            S4R_Trace("GameHost.cpp: Sleeping for %d ms to get in semi sync state!", sleepMilliseconds);
            engine::CEvn_Event event(0xFA7u, sleepMilliseconds, 0u);
            engine::IEventEngine::Current()->SendAMessage(event);
        }
        S4R_ListForward(sendTarget, 0x3F7u, 0u);
    }
    return true;
}

bool CC_THISCALL S4R_CGameHost_OnGameInitFinished(game::net::CGameHost *self, const void *message)
{
    const bool result = self->OnGameInitFinished(message);
    S4R_NO_TAIL_JUMP();
    return result;
}
