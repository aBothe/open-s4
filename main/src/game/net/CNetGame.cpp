/* CNetGame.cpp - CNetGame (CNetGame.hpp): the front of the session at g_pNetGame */
#include "s4.h"

/* 0x4CA690 (ret 8) */
MsvcString *CNetGame::AddressText(MsvcString *out, unsigned addr) { return host->AddressText(out, addr); }

/* 0x57CA90 (ret 8): the event goes to the host as a network event (the vtable 0x603F70 of CNet_Event) */
void CNetGame::SendTo(CEvn_Event *ev, uint8_t mask)
{
    CEvn_Logic *src = (CEvn_Logic *)ev;
    CEvn_Logic  net(src->type, src->wParam, src->player);
    net.lParam  = src->lParam;
    net.extra   = src->extra; /* copied, not taken from the event engine as a new event does */
    net.logic18 = src->logic18;
    net.logic1c = src->logic1c;
    net.vtable  = (const void *)0x00603F70;
    host->SendAsyncMessage(&net, mask);
}

MsvcString *CC_THISCALL S4R_CNetGame_AddressText(CNetGame *self, MsvcString *out, unsigned addr) { return self->AddressText(out, addr); }
void CC_THISCALL S4R_CNetGame_SendTo(CNetGame *self, CEvn_Event *ev, uint8_t mask) { self->SendTo(ev, mask); }
