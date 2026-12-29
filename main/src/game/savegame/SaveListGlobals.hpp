/* game/savegame/SaveListGlobals.hpp - the static object of the save list (0x7B65F0 in the original), filled by S4R_BuildSaveList (SaveList.cpp) and
   read by the load and save dialogs. The name of the class is a guess. */
#ifndef S4R_SAVELISTGLOBALS_HPP
#define S4R_SAVELISTGLOBALS_HPP

#include <stddef.h>
#include "msvc6.h"

namespace game::states::menus {

struct SaveEntry;

struct SaveListGlobals {
    int info;                   /* +0x00: 5 after CGameStateHandler::Init, meaning unknown */
    SaveEntry **list;           /* +0x04: the save table (0x7B6618) once a list was built */
    int count;                  /* +0x08: the number of saves in the list */
    msvc6::MsvcString saveName; /* +0x0C: the save chosen in the list, without ".exe" */
    uint8_t isNetGame;          /* +0x1C: the current game is a network game (kind 2) */

    static SaveListGlobals &Instance()
    {
        alignas(4) static uint8_t storage[0x20]{};
        static_assert(sizeof(SaveListGlobals) == sizeof storage, "SaveListGlobals size");
        return reinterpret_cast<SaveListGlobals &>(storage);
    }

    /* 0x4CAC10 (thiscall, no argument; ret 0): the destructor, run at exit through the atexit thunk 0x4CAC00: releases saveName */
    void Destroy() { saveName.ReleaseShared(); }
};

static_assert(offsetof(SaveListGlobals, list) == 0x04, "SaveListGlobals::list");
static_assert(offsetof(SaveListGlobals, count) == 0x08, "SaveListGlobals::count");
static_assert(offsetof(SaveListGlobals, saveName) == 0x0C, "SaveListGlobals::saveName");
static_assert(offsetof(SaveListGlobals, isNetGame) == 0x1C, "SaveListGlobals::isNetGame");

}

/* the hook entry point of SaveListGlobals::Destroy */
void CC_THISCALL S4R_SaveListGlobals_dtor(game::states::menus::SaveListGlobals *self);

#endif
