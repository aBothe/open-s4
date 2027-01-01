/**
 * @file Winsock.cpp
 * @brief -
 * @details
 *   UnloadWinsock (0x57E9A0): FreeLibrary of the Winsock handle (WS2_32.DLL or wsock32.DLL, loaded by the original HasWinsock2 0x57E5D0), called by the shutdown. Checked: build and checkrets only.
 *
 *   the Winsock loader (0x57E5D0): WS2_32.DLL or wsock32.DLL and the 20 procedures the network code calls through their globals
 */

/*
 * Winsock.cpp - the Winsock 2 (or Winsock 1) library: the start-up loads it and stores the procedures in the
 * globals below, which the original network code (BaseLib's sockets) calls through these pointers.
 * S4R_HasWinsock2 (0x57e5d0) replaces the loader; the procedures are looked up in the same order.
 */
#include "msvc6.h"
#include "game/net/CNetGame.hpp"
#include "game/net/Winsock.hpp"
#include "game/net/SWinsockLibrary.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

/* gets one procedure; a missing one is traced (level 3) and reported as false */
static bool S4R_WinsockProc(FARPROC *slot, HMODULE module, const char *name, const char *error)
{
    *slot = GetProcAddress(module, name);
    if (*slot == NULL) {
        BBSupportTracePrintF(3, error);
        return false;
    }
    return true;
}

/* 0x57e5d0 - loads WS2_32.DLL (or wsock32.DLL) and gets the procedures. Returns false when a library or one of
 * the procedures is missing. WSAIoctl is the only procedure that is optional (the original goes on without it). */
bool CC_CDECL S4R_HasWinsock2()
{
    HMODULE module = LoadLibraryA("WS2_32.DLL");
    crt_controlfp(0x000A031F, 0x030F031F);
    if (module == NULL) {
        module = LoadLibraryA("wsock32.DLL");
        crt_controlfp(0x000A031F, 0x030F031F);
        if (module == NULL) {
            BBSupportTracePrintF(3, "Error loading WS2_32.DLL or WSOCK32.DLL!");
            return false;
        }
    }
    game::net::SWinsockLibrary::Module() = module;

    using game::net::SWinsockLibrary;
    if (!S4R_WinsockProc(&SWinsockLibrary::WSACleanup(), module, "WSACleanup", "Error getting WSACleanup!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::WSAGetLastError(), module, "WSAGetLastError", "Error getting WSAGetLastError!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::InetAddr(), module, "inet_addr", "Error getting inet_addr!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Closesocket(), module, "closesocket", "Error getting closesocket!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Shutdown(), module, "shutdown", "Error getting shutdown!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::InetNtoa(), module, "inet_ntoa", "Error getting inet_ntoa!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Socket(), module, "socket", "Error getting socket!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::GetSockName(), module, "getsockname", "Error getting getsockname!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::GetSockOpt(), module, "getsockopt", "Error getting getsockopt!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::SetSockOpt(), module, "setsockopt", "Error getting setsockopt!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Bind(), module, "bind", "Error getting bind!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Htons(), module, "htons", "Error getting htons!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Select(), module, "select", "Error getting select!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::SendTo(), module, "sendto", "Error getting sendto!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::RecvFrom(), module, "recvfrom", "Error getting recvfrom!"))
        return false;
    S4R_WinsockProc(&SWinsockLibrary::WSAIoctl(), module, "WSAIoctl", "Error getting WSAIoctl!");  /* optional: the original goes on (BUGS.md) */
    if (!S4R_WinsockProc(&SWinsockLibrary::WSAStartup(), module, "WSAStartup", "Error getting WSAStartup!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::GetHostName(), module, "gethostname", "Error getting WSAStartup!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::GetHostByName(), module, "gethostbyname", "Error getting WSAStartup!"))
        return false;
    if (!S4R_WinsockProc(&SWinsockLibrary::Ntohl(), module, "ntohl", "Error getting ntohl!"))
        return false;

    return true;
}

/* 0x57e9a0 - FreeLibrary of the Winsock handle, then the handle is cleared (called by CGameStateHandler::Shutdown) */
void CC_CDECL S4R_UnloadWinsock()
{
    HMODULE &module = game::net::SWinsockLibrary::Module();
    if (module) {
        FreeLibrary(module);
        module = NULL;
    }
}
