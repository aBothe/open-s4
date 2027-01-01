/* game/net/CGameHost_Requests.cpp - the lobby's player slot requests (0x57D3B0, 0x57D3F0) */
#include "msvc6.h"
#include "CInputProcessor.hpp"
#include "game/net/CGameHost.hpp"

namespace {
constexpr uint32_t kSlotRequestMessage = 0x41C, kSlotValueRequestMessage = 0x420;

void RouteRequest(uint32_t message, const game::net::SSlotRequest *request)
{
    if (request == nullptr || request->slot < 0)
        return;
    game::net::CGameHost *const host = game::net::CGameHost::Current();
    if (host->isHost != 0)
        S4R_ListDispatch(host->sendTarget, message, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(request)));
    else
        host->SendToHostAddress(static_cast<int32_t>(message), request, sizeof(*request), nullptr, 0, 1);
}
}

void CC_CDECL game::net::CGameHost::SendSlotRequest(const SSlotRequest *request)
{
    RouteRequest(kSlotRequestMessage, request);
}

void CC_CDECL game::net::CGameHost::SendSlotValueRequest(const SSlotRequest *request)
{
    RouteRequest(kSlotValueRequestMessage, request);
}

void CC_CDECL S4R_CGameHost_SendSlotRequest(const game::net::SSlotRequest *request)
{
    game::net::CGameHost::SendSlotRequest(request);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CGameHost_SendSlotValueRequest(const game::net::SSlotRequest *request)
{
    game::net::CGameHost::SendSlotValueRequest(request);
    S4R_NO_TAIL_JUMP();
}
