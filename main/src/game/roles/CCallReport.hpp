/* game/roles/CCallReport.hpp - the object at 0x72C450 (ROLE_STAT_OBJECT; a guess: no RTTI class of its own; the report of the
   call event, see CThiefRole.cpp and CPioneerRole.cpp). */
#ifndef S4R_CCALLREPORT_HPP
#define S4R_CCALLREPORT_HPP

#include "msvc6.h"

namespace game {
namespace roles {

class CCallReport {
public:
    /* the object at 0x72C450 (a fixed address, see the Globals rule) */
    static CCallReport *Instance() { return reinterpret_cast<CCallReport *>(0x0072C450); }

    /* 0x455660 (thiscall, three arguments: the settler's id, x, y; ret 0xC): searches the cells around (x, y) for a
       free cell with a record (the neighbour offset table 0x66E6ED..0x66F68D: pairs of signed bytes, x then y). In the
       first free cell the id is stored in the cell word table (0x681E08); the settler's position (+0x18) is set to the
       cell's packed value and the settler sends its own goal (GoalTable::SendOwnGoal). Returns true when a cell was
       found, false when none is free. */
    bool Report(int id, int x, int y);
};

}
}

/* the hook entry (thiscall; ret 0xC) */
bool CC_THISCALL S4R_CCallReport_Report(game::roles::CCallReport *self, int id, int x, int y);

#endif
