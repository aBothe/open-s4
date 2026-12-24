/* game/KindIdTables.cpp - rebuilt small switch functions of S4_Main.exe: a kind number to a game id.
 * Each is cdecl (no stack cleanup: "ret" with no operand) and reads its arguments from the stack exactly as the
 * original does (first at [esp+4]; the flag byte of the flag functions at [esp+0xC], the third argument).
 * Owner: none known (the callers are not identified; they reach the functions through code that is not
 * rebuilt yet). The meaning of the ids is not known: the numbers are kept as they are.
 *
 * 0x5714D0: kind 4 gives 0x271; every other kind gives 0x241.
 * 0x5709B0 and 0x570E80: kinds 1, 2 and 4 and the default, each with the flag byte (not 0 means on) adding a
 *   per-kind offset (kind 4 adds 1 for on). The second argument is not read by the original.
 * 0x571800, 0x571830, 0x571980: kinds 1, 2 and 4 and the default, no flag. The original jumps between the cases
 *   (for example 0x571800 kind 1 to 0x5717F4, 0x571980 kind 2 to 0x571930), so each case gives its own value.
 */
#include "game/KindIdTables.hpp"

namespace game::kindids {

/* 0x5714D0 */
int32_t CC_CDECL S4R_KindId_5714D0(int32_t kind)
{
    return kind == 4 ? 0x271 : 0x241;
}

/* 0x5709B0 */
int32_t CC_CDECL S4R_KindFlagId_5709B0(int32_t kind, int32_t unused, uint8_t flag)
{
    (void)unused;
    const int32_t on = flag != 0;
    switch (kind) {
    case 1:  return 0x374 + (on ? 0x40 : 0);
    case 2:  return 0x37E + (on ? 0x44 : 0);
    case 4:  return 0x387 + on;
    default: return 0x372 + (on ? 0x34 : 0);
    }
}

/* 0x570E80 */
int32_t CC_CDECL S4R_KindFlagId_570E80(int32_t kind, int32_t unused, uint8_t flag)
{
    (void)unused;
    const int32_t on = flag != 0;
    switch (kind) {
    case 1:  return 0x380 + (on ? 0x1C : 0);
    case 2:  return 0x389 + (on ? 0x1F : 0);
    case 4:  return 0x3B8 + on;
    default: return 0x38B + (on ? 0x2A : 0);
    }
}

/* 0x571800 */
int32_t CC_CDECL S4R_KindId_571800(int32_t kind)
{
    switch (kind) {
    case 1:  return 0x359;
    case 2:  return 0x358;
    case 4:  return 0x355;
    default: return 0x349;
    }
}

/* 0x571830 */
int32_t CC_CDECL S4R_KindId_571830(int32_t kind)
{
    switch (kind) {
    case 1:  return 0x35B;
    case 2:  return 0x355;
    case 4:  return 0x368;
    default: return 0x34B;
    }
}

/* 0x571980 */
int32_t CC_CDECL S4R_KindId_571980(int32_t kind)
{
    switch (kind) {
    case 1:  return 0x352;
    case 2:  return 0x361;
    case 4:  return 0x302;
    default: return 0x336;
    }
}

} // namespace game::kindids
