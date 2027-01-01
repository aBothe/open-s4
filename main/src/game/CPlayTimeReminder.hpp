/* game/CPlayTimeReminder.hpp - part of the rebuilt S4_Main.exe */
#pragma once


/* CGameRun.cpp (S4R_CheckPlayTimeReminder, 0x4CAF90): a reminder message every 1800 s of game time */
namespace game {
struct CPlayTimeReminder {
    /* the game time in seconds of the last reminder (0x7B75BC) */
    static unsigned &LastReminder() { static unsigned value{}; return value; }
};
}
