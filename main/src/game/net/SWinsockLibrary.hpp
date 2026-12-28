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
    static HMODULE &Module() { return GAME_VAR(HMODULE, EXE_ADDRESS(0x00A32598)); }

    /* the procedure pointers of the Winsock library, filled by S4R_HasWinsock2 (game/net/Winsock.cpp) and called through
       these globals by the original network code */
    static FARPROC &WSACleanup() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32450)); }
    static FARPROC &WSAGetLastError() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A31C20)); }
    static FARPROC &InetAddr() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32588)); }
    static FARPROC &Closesocket() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32470)); }
    static FARPROC &Shutdown() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32478)); }
    static FARPROC &InetNtoa() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A31C1C)); }
    static FARPROC &Socket() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32594)); }
    static FARPROC &GetSockName() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32448)); }
    static FARPROC &GetSockOpt() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A3258C)); }
    static FARPROC &SetSockOpt() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32444)); }
    static FARPROC &Bind() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A31C10)); }
    static FARPROC &Htons() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A31C18)); }
    static FARPROC &Select() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A3244C)); }
    static FARPROC &SendTo() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32590)); }
    static FARPROC &RecvFrom() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32468)); }
    static FARPROC &WSAIoctl() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A3243C)); }
    static FARPROC &WSAStartup() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A3246C)); }
    static FARPROC &GetHostName() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32474)); }
    static FARPROC &GetHostByName() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A31C14)); }
    static FARPROC &Ntohl() { return GAME_VAR(FARPROC, EXE_ADDRESS(0x00A32584)); }
};

} // namespace game::net

#endif
