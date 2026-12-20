/*
 * LandscapeBodyRanges.hpp - the blocks of the landscape draw body, run by the dispatcher (GfxLandscapeRun.cpp).
 * The body is split into the monolith (GfxLandscapeBody.cpp, 0x18C23568..0x18C23ADB, entered at its own labels) and
 * the range functions below (0x18C23ADB..the final ret). Each function starts at addr (a block of its range) and runs
 * the blocks of its range, using gotos for the jumps inside the range. When a jump leaves the range, it returns the
 * target address (the dispatcher runs it); when the draw returns, it sets st.result and returns 0.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPEBODYRANGES_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPEBODYRANGES_HPP

#include "engine/gfxengine/LandscapeBodyState.hpp"

namespace engine::gfxengine {

/* runs the blocks from addr until the draw returns (st.result); the dispatcher of the body */
bool S4R_GfxLandscapeRun(uint32_t addr, LandscapeBodyState &st);

/* the monolith: one block from entry (0x18C23568, 0x18C23620, 0x18C23590 or 0x18C235D7); returns the next address */
uint32_t S4R_GfxLandscapeBodyStep(uint32_t entry, LandscapeBodyState &st);

/* [0x18C23ADB, 0x18C23DB9) */
uint32_t S4R_LandscapeRangeA(uint32_t addr, LandscapeBodyState &st);
/* [0x18C23DB9, 0x18C24203) */
uint32_t S4R_LandscapeRangeB(uint32_t addr, LandscapeBodyState &st);
/* [0x18C24203, 0x18C2492B) */
uint32_t S4R_LandscapeRangeC1(uint32_t addr, LandscapeBodyState &st);
/* [0x18C2492B, 0x18C24C21) */
uint32_t S4R_LandscapeRangeC2(uint32_t addr, LandscapeBodyState &st);
/* [0x18C24C21, 0x18C255D2) */
uint32_t S4R_LandscapeRangeC3(uint32_t addr, LandscapeBodyState &st);

} // namespace engine::gfxengine

#endif
