/* game/ecosector/CEcoSiteCandidateList.hpp - CEcoSiteCandidateList (provisional name): the VC6 vector of CEcoSiteCandidate,
   one per kind in CEcoManager's tables. Namespace game::ecosector. */
#ifndef S4R_CECOSITECANDIDATELIST_HPP
#define S4R_CECOSITECANDIDATELIST_HPP

#include "engine/ExeImage.hpp"
#include "game/ecosector/CEcoSiteCandidate.hpp"

namespace game::ecosector {

struct CEcoSiteCandidateList {
    uint32_t unknown00;               /* +0x00: not known */
    CEcoSiteCandidate *begin;         /* +0x04 */
    CEcoSiteCandidate *end;           /* +0x08 */
    CEcoSiteCandidate *storageEnd;    /* +0x0C */
    /* 0x4FC250 (thiscall; ret 0xC): the library's vector::insert(pos, count, value), not rebuilt */
    void Insert(CEcoSiteCandidate *pos, uint32_t count, const CEcoSiteCandidate *value)
    {
        using CandidateFillInsertFn = void(CC_THISCALL *)(CEcoSiteCandidateList *, CEcoSiteCandidate *, uint32_t, const CEcoSiteCandidate *);
        reinterpret_cast<CandidateFillInsertFn>(EXE_ADDRESS(0x004FC250))(this, pos, count, value);
    }
};
static_assert(sizeof(CEcoSiteCandidateList) == 0x10, "CEcoSiteCandidateList size");

} /* namespace game::ecosector */

#endif
