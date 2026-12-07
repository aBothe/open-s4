/* game/net/CNetGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CNETGAME_HPP
#define S4R_CNETGAME_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/net/CGameHost.hpp"

/* CNetGame.cpp */

/* the object at g_pNetGame (the name is a guess): the session's front, its host at +8 */
namespace game::net {
class CNetGame {
public:
    char       pad0[8];
    CGameHost *host; /* +0x08 */
    MsvcString *AddressText(MsvcString *out, unsigned addr); /* 0x4ca690 (ret 8) */
    void        SendTo(CEvn_Event *ev, uint8_t mask);        /* 0x57ca90 (ret 8): to the players of the mask */
};
}

MsvcString *CC_THISCALL S4R_CNetGame_AddressText(CNetGame *self, MsvcString *out, unsigned addr);
void CC_THISCALL S4R_CNetGame_SendTo(CNetGame *self, CEvn_Event *ev, uint8_t mask);

#endif
