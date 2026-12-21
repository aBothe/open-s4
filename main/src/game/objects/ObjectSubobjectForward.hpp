/* game/objects/ObjectSubobjectForward.hpp - six cdecl forwarders at 0x4268D0..0x426970 (ObjectSubobjectForward.cpp). Each takes
 * (a, b, id): the object of table 0x738A4C at id, its sub-object at +0x58 is the this of a thiscall to its own target with
 * (a, b). The result is the target's eax. */
#ifndef S4R_OBJECTSUBOBJECTFORWARD_HPP
#define S4R_OBJECTSUBOBJECTFORWARD_HPP

#include "s4.h"

uint32_t CC_CDECL S4R_ObjectForward4268D0(uint32_t a, uint32_t b, uint32_t id); /* 0x4268D0 -> 0x41E0B0 */
uint32_t CC_CDECL S4R_ObjectForward4268F0(uint32_t a, uint32_t b, uint32_t id); /* 0x4268F0 -> 0x436E20 */
uint32_t CC_CDECL S4R_ObjectForward426910(uint32_t a, uint32_t b, uint32_t id); /* 0x426910 -> 0x436FF0 */
uint32_t CC_CDECL S4R_ObjectForward426930(uint32_t a, uint32_t b, uint32_t id); /* 0x426930 -> 0x43D720 */
uint32_t CC_CDECL S4R_ObjectForward426950(uint32_t a, uint32_t b, uint32_t id); /* 0x426950 -> 0x43D5E0 */
uint32_t CC_CDECL S4R_ObjectForward426970(uint32_t a, uint32_t b, uint32_t id); /* 0x426970 -> 0x43A630 */

#endif
