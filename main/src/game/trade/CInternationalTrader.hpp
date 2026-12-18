/* game/trade/CInternationalTrader.hpp - the international trader (RTTI ".?AVCInternationalTrader@@", vtable 0x5D76E8). Only its
   base-part vptr store is rebuilt here. The object's layout is not decoded: the trading building role frees a vector of these
   objects in its destructor (CTradingBuildingRole.hpp, field +0x2AC). */
#ifndef S4R_CINTERNATIONALTRADER_HPP
#define S4R_CINTERNATIONALTRADER_HPP

#include "msvc6.h"

namespace game::trade {
class CInternationalTrader {
public:
    static const uint32_t kVtable = 0x005D76E8; /* CInternationalTrader's vtable, stored at +0x00 */

    /* 0x4B1180 (thiscall, no arguments; ret 0): the base-part store of the vptr, and nothing else */
    void SetVtableOnly();
};
}

/* hook thunk of CInternationalTrader::SetVtableOnly (0x4B1180) */
void CC_THISCALL S4R_CInternationalTrader_SetVtableOnly(game::trade::CInternationalTrader *self);

#endif
