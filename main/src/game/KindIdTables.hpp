/* game/KindIdTables.hpp - the hook thunks of six small switch functions of S4_Main.exe that map a kind (1, 2, 4 or
 * any other value) to a game id; see KindIdTables.cpp. Free functions: no class owns them (their callers are not
 * identified yet), so they are not members. */
#ifndef S4R_GAME_KINDIDTABLES_HPP
#define S4R_GAME_KINDIDTABLES_HPP

#include "msvc6.h"

namespace game::kindids {

int32_t CC_CDECL S4R_KindId_5714D0(int32_t kind);
int32_t CC_CDECL S4R_KindFlagId_5709B0(int32_t kind, int32_t unused, uint8_t flag);
int32_t CC_CDECL S4R_KindFlagId_570E80(int32_t kind, int32_t unused, uint8_t flag);
int32_t CC_CDECL S4R_KindId_571800(int32_t kind);
int32_t CC_CDECL S4R_KindId_571830(int32_t kind);
int32_t CC_CDECL S4R_KindId_571980(int32_t kind);

} // namespace game::kindids

#endif
