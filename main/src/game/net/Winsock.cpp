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
#include "s4.h"
#include "game/net/SWinsockLibrary.hpp"

/* the procedure pointers (the original's globals; only the network code reads them) */
#define g_ws_WSACleanup            GAME_VAR(FARPROC, 0x00A32450)
#define g_ws_WSAGetLastError       GAME_VAR(FARPROC, 0x00A31C20)
#define g_ws_inet_addr             GAME_VAR(FARPROC, 0x00A32588)
#define g_ws_closesocket           GAME_VAR(FARPROC, 0x00A32470)
#define g_ws_shutdown              GAME_VAR(FARPROC, 0x00A32478)
#define g_ws_inet_ntoa             GAME_VAR(FARPROC, 0x00A31C1C)
#define g_ws_socket                GAME_VAR(FARPROC, 0x00A32594)
#define g_ws_getsockname           GAME_VAR(FARPROC, 0x00A32448)
#define g_ws_getsockopt            GAME_VAR(FARPROC, 0x00A3258C)
#define g_ws_setsockopt            GAME_VAR(FARPROC, 0x00A32444)
#define g_ws_bind                  GAME_VAR(FARPROC, 0x00A31C10)
#define g_ws_htons                 GAME_VAR(FARPROC, 0x00A31C18)
#define g_ws_select                GAME_VAR(FARPROC, 0x00A3244C)
#define g_ws_sendto                GAME_VAR(FARPROC, 0x00A32590)
#define g_ws_recvfrom              GAME_VAR(FARPROC, 0x00A32468)
#define g_ws_WSAIoctl              GAME_VAR(FARPROC, 0x00A3243C)
#define g_ws_WSAStartup            GAME_VAR(FARPROC, 0x00A3246C)
#define g_ws_gethostname           GAME_VAR(FARPROC, 0x00A32474)
#define g_ws_gethostbyname         GAME_VAR(FARPROC, 0x00A31C14)
#define g_ws_ntohl                 GAME_VAR(FARPROC, 0x00A32584)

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

    if (!S4R_WinsockProc(&g_ws_WSACleanup, module, "WSACleanup", "Error getting WSACleanup!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_WSAGetLastError, module, "WSAGetLastError", "Error getting WSAGetLastError!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_inet_addr, module, "inet_addr", "Error getting inet_addr!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_closesocket, module, "closesocket", "Error getting closesocket!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_shutdown, module, "shutdown", "Error getting shutdown!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_inet_ntoa, module, "inet_ntoa", "Error getting inet_ntoa!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_socket, module, "socket", "Error getting socket!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_getsockname, module, "getsockname", "Error getting getsockname!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_getsockopt, module, "getsockopt", "Error getting getsockopt!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_setsockopt, module, "setsockopt", "Error getting setsockopt!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_bind, module, "bind", "Error getting bind!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_htons, module, "htons", "Error getting htons!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_select, module, "select", "Error getting select!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_sendto, module, "sendto", "Error getting sendto!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_recvfrom, module, "recvfrom", "Error getting recvfrom!"))
        return false;
    S4R_WinsockProc(&g_ws_WSAIoctl, module, "WSAIoctl", "Error getting WSAIoctl!");  /* optional: the original goes on (BUGS.md) */
    if (!S4R_WinsockProc(&g_ws_WSAStartup, module, "WSAStartup", "Error getting WSAStartup!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_gethostname, module, "gethostname", "Error getting WSAStartup!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_gethostbyname, module, "gethostbyname", "Error getting WSAStartup!"))
        return false;
    if (!S4R_WinsockProc(&g_ws_ntohl, module, "ntohl", "Error getting ntohl!"))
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
