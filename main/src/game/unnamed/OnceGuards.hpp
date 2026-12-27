/* game/unnamed/OnceGuards.hpp - the once-guards of static objects (no class is known for them: the names are their addresses).
 * Each guard is a cdecl function without arguments. When its bit of the guard byte is set it returns at once; otherwise it sets
 * the bit and tail-jumps to the constructor of the object, with the object in ecx. The port calls that constructor and returns
 * (the constructors end in a plain ret, as the original's own tail jump requires).
 *
 *   0x4E9BE0  guard 0x7B8E78 bit 0x01, object 0x7B8E90, constructor 0x4E9C00 (EH frame)
 *   0x4E9D40  guard 0x7B8E78 bit 0x02, object 0x7B8EB0, constructor 0x4E9C00
 *   0x4E9D90  guard 0x7B8E78 bit 0x04, object 0x7B8EA0, constructor 0x4E9C00
 *   0x501AE0  guard 0x7D2818 bit 0x01, object 0x7D2820 (CAIConfigInt), constructor 0x431300 (vtable store)
 *   0x58E4A0  guard 0xA32A91 bit 0x01, object 0xA32B30, constructor 0x58C4B0 (jump to 0x58F740)
 *   0x58E5C0  guard 0xA32A90 bit 0x01, object 0xA32AC8, constructor 0x5915C0 (EH frame)
 *   0x58E6E0  guard 0xA32A90 bit 0x02, object 0xA32A68, constructor 0x58E700
 *   0x58E8C0  guard 0xA32A92 bit 0x01, object 0xA32B08, constructor 0x58E8E0
 *   0x58EA30  guard 0xA32AC0 bit 0x01, object 0xA32A98, constructor 0x58EA50
 */
#ifndef S4R_GAME_UNNAMED_ONCEGUARDS_HPP
#define S4R_GAME_UNNAMED_ONCEGUARDS_HPP

#include "msvc6.h"

void CC_CDECL S4R_OnceGuard_4E9BE0(void);
void CC_CDECL S4R_OnceGuard_4E9D40(void);
void CC_CDECL S4R_OnceGuard_4E9D90(void);
void CC_CDECL S4R_OnceGuard_501AE0(void);
void CC_CDECL S4R_OnceGuard_58E4A0(void);
void CC_CDECL S4R_OnceGuard_58E5C0(void);
void CC_CDECL S4R_OnceGuard_58E6E0(void);
void CC_CDECL S4R_OnceGuard_58E8C0(void);
void CC_CDECL S4R_OnceGuard_58EA30(void);

#endif
