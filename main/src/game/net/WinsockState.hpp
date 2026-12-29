/* game/net/WinsockState.hpp - the network variables of the original from 0xA31C10 to 0xA3259C, one block: the procedure
 * pointers of the Winsock library (filled by S4R_HasWinsock2), the send record, the send address and the select set.
 * SWinsockLibrary holds the object. */
#ifndef S4R_GAME_NET_WINSOCKSTATE_HPP
#define S4R_GAME_NET_WINSOCKSTATE_HPP

#include "msvc6.h"

namespace game::net {

struct WinsockState {
    FARPROC  bind;
    FARPROC  getHostByName;
    FARPROC  htons;
    FARPROC  inetNtoa;
    FARPROC  wsaGetLastError;
    uint32_t storedAddress;        /* kept by StoreAddressAndConvert; its use is not named */
    uint8_t  sendBlock[0x814];     /* CSimpleNet::SendBlock and two bytes of padding */
    FARPROC  wsaIoctl;
    uint8_t  unknown830[4];
    FARPROC  setSockOpt;
    FARPROC  getSockName;
    FARPROC  select;
    FARPROC  wsaCleanup;
    uint8_t  unknown844[4];
    uint16_t sendAddressFamily;    /* the sockaddr of SendRecordTo, 16 bytes */
    uint16_t sendAddressPort;
    uint32_t sendAddress;
    uint8_t  sendAddressZero[8];
    FARPROC  recvFrom;
    FARPROC  wsaStartup;
    FARPROC  closesocket;
    FARPROC  getHostName;
    FARPROC  shutdown;
    uint8_t  unknown86C[4];
    uint32_t fdCount;              /* the fd_set of select */
    uint32_t fdItems[64];
    FARPROC  ntohl;
    FARPROC  inetAddr;
    FARPROC  getSockOpt;
    FARPROC  sendTo;
    FARPROC  socket;
    HMODULE  module;               /* WS2_32.DLL or wsock32.DLL */
};

static_assert(sizeof(WinsockState) == 0x98C, "WinsockState size");
static_assert(offsetof(WinsockState, sendBlock) == 0x18, "sendBlock");
static_assert(offsetof(WinsockState, wsaIoctl) == 0x82C, "wsaIoctl");
static_assert(offsetof(WinsockState, sendAddressFamily) == 0x848, "sendAddressFamily");
static_assert(offsetof(WinsockState, recvFrom) == 0x858, "recvFrom");
static_assert(offsetof(WinsockState, fdCount) == 0x870, "fdCount");
static_assert(offsetof(WinsockState, ntohl) == 0x974, "ntohl");
static_assert(offsetof(WinsockState, module) == 0x988, "module");

} // namespace game::net

#endif
