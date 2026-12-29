/* SWinsockLibrary.hpp - the Winsock library handle, see s4.h and game/net/Winsock.cpp
 *
 * S4R_HasWinsock2 (0x57E5D0) loads WS2_32.DLL (or wsock32.DLL) and stores the handle here; S4R_UnloadWinsock frees it.
 * The struct has no fields: it holds the accessors of WinsockState. The class is new (no class in the original).
 */
#ifndef S4R_GAME_NET_SWINSOCKLIBRARY_HPP
#define S4R_GAME_NET_SWINSOCKLIBRARY_HPP

#include "msvc6.h"
#include "game/net/WinsockState.hpp"

namespace game::net {

struct SWinsockLibrary {
    static WinsockState &State() { static WinsockState state{}; return state; } /* 0xA31C10 */

    /* the Winsock library (WS2_32.DLL, or wsock32.DLL): loaded by HasWinsock2 (0x57E5D0, original), freed by S4R_UnloadWinsock */
    static HMODULE &Module() { return State().module; }

    /* the procedure pointers of the Winsock library, filled by S4R_HasWinsock2 (game/net/Winsock.cpp) and called through
       these globals by the original network code */
    static FARPROC &WSACleanup() { return State().wsaCleanup; }
    static FARPROC &WSAGetLastError() { return State().wsaGetLastError; }
    static FARPROC &InetAddr() { return State().inetAddr; }
    static FARPROC &Closesocket() { return State().closesocket; }
    static FARPROC &Shutdown() { return State().shutdown; }
    static FARPROC &InetNtoa() { return State().inetNtoa; }
    static FARPROC &Socket() { return State().socket; }
    static FARPROC &GetSockName() { return State().getSockName; }
    static FARPROC &GetSockOpt() { return State().getSockOpt; }
    static FARPROC &SetSockOpt() { return State().setSockOpt; }
    static FARPROC &Bind() { return State().bind; }
    static FARPROC &Htons() { return State().htons; }
    static FARPROC &Select() { return State().select; }
    static FARPROC &SendTo() { return State().sendTo; }
    static FARPROC &RecvFrom() { return State().recvFrom; }
    static FARPROC &WSAIoctl() { return State().wsaIoctl; }
    static FARPROC &WSAStartup() { return State().wsaStartup; }
    static FARPROC &GetHostName() { return State().getHostName; }
    static FARPROC &GetHostByName() { return State().getHostByName; }
    static FARPROC &Ntohl() { return State().ntohl; }
};

} // namespace game::net

#endif
