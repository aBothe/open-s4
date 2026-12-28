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
    static HMODULE &Module() { return GAME_VAR(HMODULE, 0x00A32598u); }

    /* the procedure pointers of the Winsock library, filled by S4R_HasWinsock2 (game/net/Winsock.cpp) and called through
       these globals by the original network code */
    static FARPROC &WSACleanup() { return GAME_VAR(FARPROC, 0x00A32450u); }
    static FARPROC &WSAGetLastError() { return GAME_VAR(FARPROC, 0x00A31C20u); }
    static FARPROC &InetAddr() { return GAME_VAR(FARPROC, 0x00A32588u); }
    static FARPROC &Closesocket() { return GAME_VAR(FARPROC, 0x00A32470u); }
    static FARPROC &Shutdown() { return GAME_VAR(FARPROC, 0x00A32478u); }
    static FARPROC &InetNtoa() { return GAME_VAR(FARPROC, 0x00A31C1Cu); }
    static FARPROC &Socket() { return GAME_VAR(FARPROC, 0x00A32594u); }
    static FARPROC &GetSockName() { return GAME_VAR(FARPROC, 0x00A32448u); }
    static FARPROC &GetSockOpt() { return GAME_VAR(FARPROC, 0x00A3258Cu); }
    static FARPROC &SetSockOpt() { return GAME_VAR(FARPROC, 0x00A32444u); }
    static FARPROC &Bind() { return GAME_VAR(FARPROC, 0x00A31C10u); }
    static FARPROC &Htons() { return GAME_VAR(FARPROC, 0x00A31C18u); }
    static FARPROC &Select() { return GAME_VAR(FARPROC, 0x00A3244Cu); }
    static FARPROC &SendTo() { return GAME_VAR(FARPROC, 0x00A32590u); }
    static FARPROC &RecvFrom() { return GAME_VAR(FARPROC, 0x00A32468u); }
    static FARPROC &WSAIoctl() { return GAME_VAR(FARPROC, 0x00A3243Cu); }
    static FARPROC &WSAStartup() { return GAME_VAR(FARPROC, 0x00A3246Cu); }
    static FARPROC &GetHostName() { return GAME_VAR(FARPROC, 0x00A32474u); }
    static FARPROC &GetHostByName() { return GAME_VAR(FARPROC, 0x00A31C14u); }
    static FARPROC &Ntohl() { return GAME_VAR(FARPROC, 0x00A32584u); }
};

} // namespace game::net

#endif
