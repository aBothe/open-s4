/* SWinsockLibrary.hpp - the Winsock library handle, see s4.h and game/net/Winsock.cpp
 *
 * S4R_HasWinsock2 (0x57E5D0) loads WS2_32.DLL (or wsock32.DLL) and stores the handle here; S4R_UnloadWinsock frees it.
 * The struct has no fields: the accessor is the global at its address. The class is new (no class in the original).
 */
#ifndef S4R_GAME_NET_SWINSOCKLIBRARY_HPP
#define S4R_GAME_NET_SWINSOCKLIBRARY_HPP

#include "msvc6.h"

namespace game::net {

struct SWinsockLibrary {
    /* the Winsock library (WS2_32.DLL, or wsock32.DLL): loaded by HasWinsock2 (0x57E5D0, original), freed by S4R_UnloadWinsock */
    static HMODULE &Module() { return GAME_VAR(HMODULE, 0x00A32598); }
};

} // namespace game::net

#endif
