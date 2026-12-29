/* game/ecosector/CEcoSiteCandidateList.hpp - CEcoSiteCandidateList (provisional name): the VC6 vector of CEcoSiteCandidate,
   one per kind in CEcoManager's tables. Namespace game::ecosector. */
#ifndef S4R_CECOSITECANDIDATELIST_HPP
#define S4R_CECOSITECANDIDATELIST_HPP

#include "game/ecosector/CEcoSiteCandidate.hpp"
#include "msvc6_vector.h"

namespace game::ecosector {

struct CEcoSiteCandidateList {
    uint32_t unknown00;               /* +0x00: not known */
    CEcoSiteCandidate *begin;         /* +0x04 */
    CEcoSiteCandidate *end;           /* +0x08 */
    CEcoSiteCandidate *storageEnd;    /* +0x0C */
    /* the library's vector::insert(pos, count, value) (0x4FC250 in the exe) */
    void Insert(CEcoSiteCandidate *pos, uint32_t count, const CEcoSiteCandidate *value)
    {
        reinterpret_cast<msvc6::Vector<CEcoSiteCandidate> *>(this)->InsertN(pos, count, value);
    }
};
static_assert(sizeof(CEcoSiteCandidateList) == 0x10, "CEcoSiteCandidateList size");

} /* namespace game::ecosector */

#endif
