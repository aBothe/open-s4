/*
 * PileRoleFactory.cpp - the pile role factory of the creation, 0x41B2D0 (PileRoleFactory.hpp). The source file of the original
 * is MapObjects\Pile\PileMgr.cpp (its internal error line is 0x1B4).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/roles/IPileRole.hpp"
#include "game/roles/piles/PileRoleFactory.hpp"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/piles/CAnyWherePileRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "BBSupportImports.h"

namespace game::roles::piles {

#define PILE_MGR_SOURCE_FILE   ((const char *)EXE_ADDRESS(0x00627A10))   /* "D:\Src\...\MapObjects\Pile\PileMgr.cpp" */
#define PILE_MGR_INTERNAL_MSG  ("Internal Error (P0)! Aborting!\nInterner Fehler (P0) aufgetreten! Programm wird beendet!")   /* "Internal Error (P0)! Aborting! ..." */
#define PILE_MGR_LINE          0x1B4                          /* the line of the internal error in PileMgr.cpp */
/* the import BB_Support.dll!BBSupportDbgReport (int, const char *, unsigned, const char *; stdcall) */

/* the eight-byte roles (no fields of their own): the allocation of 8 bytes, the word at +4 cleared, then the vtable (the
   original's order). NULL when the allocation fails. */
static IPileRole *NewEightByteRole(uintptr_t vtable)
{
    void *block = game_new(8);
    if (block == nullptr)
        return nullptr;
    IPileRole *role = static_cast<IPileRole *>(block);
    role->savedWord = 0;
    *reinterpret_cast<uintptr_t *>(block) = vtable;
    return role;
}

/* 0x41B2D0 (cdecl, one argument: the kind; ret 0): see PileRoleFactory.hpp. The kind is compared as an unsigned dword (cmp 5, ja). */
IPileRole *CreatePileRole(unsigned kind)
{
    switch (kind) {
    case 0:
        return NewEightByteRole(CProductionPileRole::kVtable);
    case 1:
        return NewEightByteRole(CDeliverPileRole::kVtable);
    case 2:
        return NewEightByteRole(CStoragePileRole::kVtable);
    case 3:
        return NewEightByteRole(CAnyWherePileRole::kVtable);
    case 4: {
        /* 0x41B3AB: 0x14 bytes, the constructor 0x41C480 (it returns this in eax, so the block is the result) */
        void *block = game_new(0x14);
        if (block == nullptr)
            return nullptr;
        CTradePileRole *role = static_cast<CTradePileRole *>(block);
        role->Construct();
        return role;
    }
    case 5:
        return NewEightByteRole(CBuildingSitePileRole::kVtable);
    default:
        /* bug of the original kept: an unknown kind reports the internal error and then runs int3 when the report answers 1,
           which stops a game without a debugger; with the report not answering 1 the factory returns NULL and the caller goes on */
        if (BBSupportDbgReport(1, PILE_MGR_SOURCE_FILE, PILE_MGR_LINE, PILE_MGR_INTERNAL_MSG) == 1)
            __asm__ volatile("int3");
        return nullptr;
    }
}

}

/* the hook entry */
game::roles::IPileRole *CC_CDECL S4R_PileRoleFactory_Create(unsigned kind)
{
    return game::roles::piles::CreatePileRole(kind);
}
