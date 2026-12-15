#ifdef S4R_TESTS

#ifndef S4R_AI_AIDIFFGROUPS_HPP
#define S4R_AI_AIDIFFGROUPS_HPP

#include <stdint.h>

namespace game::ai {

/* the four groups of the differential self-test, each returns its mismatch count (AIDiffCells.cpp, AIDiffVisit.cpp, AIDiffSlot.cpp) */
int AIDiffCellPicks();
int AIDiffWrappersAndDerived(int32_t width);
int AIDiffVisitTests();
int AIDiffSlotTests();
int AIDiffDistance5080A0();
int AIDiffPath515C60();
int AIDiffRandomTable4B7280();
int AIDiffCellSearch51CAE0();

} /* namespace game::ai */

#endif
#endif
