/* game/CCameraFollow.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CCAMERAFOLLOW_HPP
#define S4R_CCAMERAFOLLOW_HPP

#include "msvc6.h"

/* CGameRun.cpp: the camera that follows an object (S4R_UpdateCamera) and the cell the view stays on when nothing is followed */
namespace game {
struct CCameraFollow {
    /* the object followed (its index in CObjectList) and its serial, 0 none (0xA18262 and 0xA18264) */
    static uint16_t &FollowId() { return GAME_VAR(uint16_t, EXE_ADDRESS(0x00A18262)); }
    static int &FollowTag() { return GAME_VAR(int, EXE_ADDRESS(0x00A18264)); }
    /* the cell the view stays on (0xA1826C and 0xA18270) */
    static int &ViewCellX() { return GAME_VAR(int, EXE_ADDRESS(0x00A1826C)); }
    static int &ViewCellY() { return GAME_VAR(int, EXE_ADDRESS(0x00A18270)); }
};
}

#endif
