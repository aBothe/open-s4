/* game/states/lobby/CStateLobbyConnect.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYCONNECT_HPP
#define S4R_CSTATELOBBYCONNECT_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The lobby connect screen (dialog 2): factory 0x4CBEF0 (the state, 0x5F4 bytes, vtable 0x5D9374), ctor 0x4CBF50,
 * deleting dtor 0x4CC110, dtor body 0x4CC210, Run 0x4CC280, Open 0x4CCE40. HandleEvent 0x4CC4A0 is NOT rebuilt: the
 * original runs through slot 2 of the vtable 0x5D9374 (the class inherits the base's HandleEvent, which the game never
 * calls because the vtable is the original's). The state keeps a list of 20 sessions (0x48 bytes each, from +0x04).
 * The list's end (+0x5A4) is the pointer g_lobbySessions. */
namespace game::states::lobby {

/* one session of the list (0x48 bytes, at this + 4 + 0x48 * index): the name (wide, +0x00), the name's file
 * (+0x10), the map file (+0x20), and the words the game settings take (+0x34, +0x40 and the flag +0x44). The element
 * ctor and dtor only handle the three strings; the other fields are written by the (original) HandleEvent. */
struct CLobbySession {
    msvc6::MsvcWString name;    /* +0x00 (wide) */
    msvc6::MsvcString  file;    /* +0x10 */
    msvc6::MsvcString  mapFile; /* +0x20 */
    uint8_t            pad30[4];
    uint32_t           word34;  /* +0x34 */
    uint8_t            pad38[8];
    uint32_t           word40;  /* +0x40 */
    uint8_t            flag44;  /* +0x44 */
    uint8_t            pad45[3];
};
static_assert(sizeof(msvc6::MsvcWString) == 0x10, "MsvcWString is the 16-byte std::wstring header");
static_assert(sizeof(CLobbySession) == 0x48, "CLobbySession is 0x48 bytes");
static_assert(offsetof(CLobbySession, file) == 0x10, "CLobbySession::file");
static_assert(offsetof(CLobbySession, mapFile) == 0x20, "CLobbySession::mapFile");
static_assert(offsetof(CLobbySession, word34) == 0x34, "CLobbySession::word34");
static_assert(offsetof(CLobbySession, word40) == 0x40, "CLobbySession::word40");
static_assert(offsetof(CLobbySession, flag44) == 0x44, "CLobbySession::flag44");

class CStateLobbyConnect : public ::game::states::CGameState {
public:
    static const int SESSION_COUNT = 20;   /* the array of 0x5A0 bytes at +0x04 (the ctor: 0x14 elements of 0x48) */
    explicit CStateLobbyConnect(int unused);   /* 0x4cbf50 (the factory passes one unused int) */
    ~CStateLobbyConnect() override;            /* 0x4cc210 (deleting: 0x4cc110) */
    bool Run() override;                       /* 0x4cc280 */
    void Open();                               /* 0x4cce40: OpenDialog(2, 0x5335F0) */
    static ::game::states::CGameState *CC_CDECL Create(int unused); /* 0x4cbef0 */

    static void InitSession(CLobbySession *s);  /* 0x4cc130: the element ctor (ecx = the session, ret) */
    static void FreeSession(CLobbySession *s);  /* 0x4cc170: the element dtor (ecx = the session, ret) */

    CLobbySession sessions[SESSION_COUNT];     /* +0x04 */
    uint8_t       tail[0x50];                  /* +0x5A4: g_lobbySessions points here; no code of this file reads it */
};
static_assert(sizeof(CStateLobbyConnect) == 0x5F4, "CStateLobbyConnect is the 0x5F4-byte object of the factory");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
::game::states::lobby::CStateLobbyConnect *CC_THISCALL S4R_CStateLobbyConnect_ctor(::game::states::lobby::CStateLobbyConnect *self, int unused); /* 0x4cbf50 */
::game::states::lobby::CStateLobbyConnect *CC_THISCALL S4R_CStateLobbyConnect_DeletingDtor(::game::states::lobby::CStateLobbyConnect *self, int flags); /* 0x4cc110 */
void CC_THISCALL S4R_CStateLobbyConnect_dtor(::game::states::lobby::CStateLobbyConnect *self);                   /* 0x4cc210 */
bool CC_THISCALL S4R_CStateLobbyConnect_Run(::game::states::lobby::CStateLobbyConnect *self);                    /* 0x4cc280 */
void CC_THISCALL S4R_CStateLobbyConnect_Open(::game::states::lobby::CStateLobbyConnect *self);                    /* 0x4cce40 */
void CC_THISCALL S4R_CStateLobbyConnect_InitSession(::game::states::lobby::CLobbySession *s);                     /* 0x4cc130 */
void CC_THISCALL S4R_CStateLobbyConnect_FreeSession(::game::states::lobby::CLobbySession *s);                     /* 0x4cc170 */

#endif
