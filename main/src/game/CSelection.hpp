/* game/CSelection.hpp - the selection object at 0x794B98 (a guess: no RTTI class of its own; the selection code is in
   CLogic.cpp). Its vector of the selected object ids (msvc6::Vector<uint16_t>) is at +0x70 (0x794C08: first at +0x74,
   last at +0x78). See CLogic.cpp for the selection's update. */
#ifndef S4R_CSELECTION_HPP
#define S4R_CSELECTION_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace game {

class CSelection {
public:
    /* the object's flag bits (+0x14) of the selection. 0x200: the object is in the selection; set by the add (0x4AD540, which
       refuses past kMaxSelected), cleared by RemoveId and gated on by CCart::HandleObjectReached. 0x400: cleared together with
       0x200 by RemoveId and by the death path (CMapObjectMgr_Kill); no setter is in the exe (no or/bts with 0x400 on +0x14 found). */
    static constexpr uint32_t kFieldSelected    = 0x200;
    static constexpr uint32_t kFieldSelectionAux = 0x400;
    static constexpr int      kMaxSelected      = 0x64; /* the most units one selection holds: the add (0x4AD540) returns false at this count (cmp ecx, 0x64) */

    /* the object at 0x794B98 (a singleton at a fixed address, see the Globals rule) */
    static CSelection *Instance() { return reinterpret_cast<CSelection *>(0x00794B98); }

    /* 0x4AF230 (thiscall, one argument: the object id; ret 4): removes the id from the selection. An id greater than zero
       clears the bits 0x200 and 0x400 of the object's flags (+0x14); the id is then removed from the vector (the first
       match only). When the vector becomes empty, the originals 0x4AF340 (with 0) and 0x4AF560 run. */
    void RemoveId(int id);

    uint8_t pad0[0x70];                 /* +0x00 to +0x6F: not known yet (see CLogic.cpp) */
    msvc6::Vector<uint16_t> ids;        /* +0x70: the selected object ids */
};

static_assert(offsetof(CSelection, ids) == 0x70, "ids");

}

/* the hook entry (thiscall, one stack argument: the id) */
void CC_THISCALL S4R_CSelection_RemoveId(game::CSelection *self, int id);

#endif
