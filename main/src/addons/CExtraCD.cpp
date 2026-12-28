/**
 * @file CExtraCD.cpp
 * @brief CExtraCD (the add-on base), CScreenManager
 * @details
 *   Add-on detection (CMissionCD, CAddOn, CMissionCD2 = "Die Neue Welt", CMissionCD3), the map add-on check, random
 *   races, and the add-on's GUI set loader (CExtraCD::LoadGuiSet, 0x4E4180). The cached detection and the screen
 *   switching are the base's own code. Test switch (not in the original, off by default):
 *   `S4REBUILD_FORCE_ADDONS=MissionCD2,MissionCD3` reports the named add-ons as installed, skipping their file
 *   check, so their menus can be reached on a machine without that CD (this machine has neither "Die Neue
 *   Welt" nor "Große Feldzüge"). The files of those add-ons are then missing: the menus may show missing graphics.
 *   The log names the forced add-on.
 */

/*
 * CExtraCD.cpp - CExtraCD, the base of the add-ons ("extra CDs"): the cached detection and the screen switching
 *
 * The game knows four add-ons. Each is an object of a class derived from
 * CExtraCD (itself derived from the interface IExtraCD):
 *
 *   object      class        required files          start screens
 *   ----------  -----------  ----------------------  ------------------------------
 *   0x7B8B4C    CMissionCD   Gfx\18.*                Menu\GuiSetMDStartscreens.dat
 *   0x7B8B50    CAddOn       Gfx\18.*, 28.*, ...     Menu\GuiSetAOStartscreens.dat
 *   0x7B8B54    CMissionCD2  Gfx\40.*, 41.*          Menu\GuiSetMD2Startscreens.dat
 *   0x7B8B58    CMissionCD3  Gfx\40.*, 41.*          Menu\GuiSetXMD3Startscreens.dat
 *
 * MD2 and MD3 list the same files, so MD3 also needs its start screen GUI set (the Gold+ edition has no MD3 and no
 * such file in game.lib).
 * An add-on counts as installed when all its files exist. Changed from the original, which also requires the registry
 * key HKLM\SOFTWARE\BlueByte\Settlers4\ExtraN (N = 1..4); the rebuild does not read the registry for this.
 * The answer is computed once and cached in the object.
 *
 * Class hierarchy (from the game's RTTI): IExtraCD <- CExtraCD <- CMissionCD, CAddOn,
 * CMissionCD2, CMissionCD3. The rebuilt classes have their own vtables with the
 * original layout:
 *   0 scalar deleting destructor     3 ShowStartScreen(a, b)
 *   1 Reset (frees the GUI set)      4 ShowMainScreen(a, b)    (CExtraCD, 0x4e43f0)
 *   2 IsAvailable() (CExtraCD)       5 Detect()
 * The objects are only created here, but original code calls the shared members
 * directly as well, so those keep hooks (S4R_ExtraCD_* below).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/CScreenManager.hpp"
#include "io/CFileEx.hpp"
#include "io/FileLookup.hpp"
#include "addons/CExtraCD.hpp"
#include "addons/SStartScreens.hpp"

using game::CScreenManager;
using io::CFileEx;
using addons::CExtraCD;
using io::S4R_FileExists;

/* 0x4e3eb0: the body of the destructor: vtable CExtraCD, Reset (0x4e3f30), vtable IExtraCD. The original keeps its
 * SEH frame (handler 0x5b90d8, not read) around the body. The body has no try block and its only call (Reset) frees a
 * block and clears two flags, so the rebuilt destructor needs no unwind action of its own. */
CExtraCD::~CExtraCD() { CExtraCD::Reset(); }

/* 0x4e3e90 (slot 0; thiscall, one stack argument; ret 4): the body is the non-virtual call of 0x4e3eb0, then game_delete
 * when bit 0 of flags is set; returns this */
void *CExtraCD::DeletingDestructor(uint8_t flags)
{
    this->CExtraCD::~CExtraCD();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x4e3f30 - forget the GUI set and the cached detection result */
void CExtraCD::Reset()
{
    if (m_guiSet) {
        operator delete(m_guiSet);
        m_guiSet = NULL;
    }
    m_checked   = false;
    m_available = false;
}

/* 0x4e43d0 - Detect() once, then the cached answer */
bool CExtraCD::IsAvailable()
{
    if (!m_checked) {
        m_checked   = true;
        m_available = Detect();
    }
    return m_available;
}

/* 0x4e4150 - true if every file of the NULL-terminated list exists (checked through the game's file system) */
bool CC_CDECL S4R_AllFilesExist(const char *const *files)
{
    if (!files)
        return false;
    for (; *files; files++)
        if (!S4R_FileExists(*files))
            return false;
    return true;
}

/* test switch (not part of the original): S4REBUILD_FORCE_ADDONS=MissionCD2,MissionCD3 reports the named add-ons as installed,
 * whatever their files say, so their menus can be reached on a machine without that CD. The list is
 * comma-separated, names as in the log ("MissionCD", "AddOn", "MissionCD2", "MissionCD3"). Unset: the original detection. */
static bool ForcedByTestSwitch(const char *name)
{
    char list[0x100];
    if (!GetEnvironmentVariableA("S4REBUILD_FORCE_ADDONS", list, sizeof list))
        return false;
    const char *p = list;
    size_t n = strlen(name);
    while (*p) {
        const char *end = strchr(p, ',');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len == n && memcmp(p, name, n) == 0)
            return true;
        if (!end)
            break;
        p = end + 1;
    }
    return false;
}

/* shared body of the four Detect() functions. The original also requires the add-on's registry key; dropped here. */
bool CExtraCD::DetectExtra(const char *const *files, const char *name, const char *alsoNeeded)
{
    bool filesOk = S4R_AllFilesExist(files) && (!alsoNeeded || S4R_FileExists(alsoNeeded));
    if (ForcedByTestSwitch(name)) {
        S4R_Log("add-on %-11s forced by S4REBUILD_FORCE_ADDONS (files %s): available", name,
                filesOk ? "present" : "MISSING");
        return true;
    }
    /* not in the original: report the answer, it decides which menu entries are shown */
    S4R_Log("add-on %-11s files %s", name, filesOk ? "present: available" : "MISSING: not available");
    return filesOk;
}

/* 0x4e43f0 - back to the main menu's screen set */
void CExtraCD::ShowMainScreen(int a, int b)
{
    CScreenManager *mgr = CScreenManager::Get();
    if (mgr->Current() != 0)
        mgr->Show(0, addons::SStartScreens::GuiSet(), a, (GuiDialogProc)(uintptr_t)b);
}

/* 0x4e4180 - free the old GUI set, then read the file into a new block (game_new) that becomes m_guiSet.
 * The file calls are the same as in the start screen loader S4R_LoadStartScreensGuiSet (CStateMainMenu.cpp).
 * The original's C++ exception frame around these calls is not reproduced (as in that loader). */
void CExtraCD::LoadGuiSet(const char *guiSetFile)
{
    if (m_guiSet) {
        game_delete(m_guiSet);
        m_guiSet = NULL;
    }
    CFileEx f;
    FileEx_Construct(&f);
    S4R_CFileEx_OpenC(FileEx_Base(&f), guiSetFile, 6, 0, FILEEX_H, 0x5C);
    m_guiSet = game_new(S4R_CFileEx_GetSize(&f));
    S4R_CFileEx_Read(FileEx_Base(&f), m_guiSet, 1, S4R_CFileEx_GetSize(&f), FILEEX_H, 0x6E);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    FileEx_Destruct(&f);
}

void CC_THISCALL S4R_ExtraCD_LoadGuiSet(addons::CExtraCD *self, const char *guiSetFile) { self->LoadGuiSet(guiSetFile); }

/* load the add-on's GUI set on first use, then show its start screen unless it is already shown */
void CExtraCD::ShowStartScreenOf(const char *guiSetFile, int screen, bool onlyIfNotShown, bool alwaysLoad, int a, int b)
{
    if (alwaysLoad || !m_guiSet)
        LoadGuiSet(guiSetFile);
    CScreenManager *mgr = CScreenManager::Get();
    if (onlyIfNotShown && mgr->CurrentScreen() == screen)
        return;
    mgr->Show(screen, m_guiSet, a, (GuiDialogProc)(uintptr_t)b);
}

/* Entry points for the hooks on the original member functions (qualified calls, no virtual dispatch) */
bool CC_THISCALL S4R_ExtraCD_IsAvailable(addons::CExtraCD *self) { return self->CExtraCD::IsAvailable(); }
void CC_THISCALL S4R_ExtraCD_ShowMainScreen(addons::CExtraCD *self, int a, int b) { self->CExtraCD::ShowMainScreen(a, b); }

/* 0x4e3eb0 (thiscall, no arguments; ret): thunk to the destructor body */
void CC_THISCALL S4R_ExtraCD_Destructor(addons::CExtraCD *self) { self->CExtraCD::~CExtraCD(); }

/* 0x4E3E70 (thiscall, no arguments; ret 0): the constructor of the base. CExtraCD is abstract here, so the listing is written as
 * it stands: the original vptr 0x5DC2E0 (the original vtable, whose slots are hooked by their own entries), the dword at +4 zero
 * (m_guiSet), and the bytes at +8 and +9 zero (m_checked, m_available). */
void CC_THISCALL S4R_ExtraCD_Construct(addons::CExtraCD *self)
{
    uint8_t *bytes = reinterpret_cast<uint8_t *>(self);
    *reinterpret_cast<uintptr_t *>(bytes) = EXE_ADDRESS(0x005DC2E0u);
    *reinterpret_cast<uint32_t *>(bytes + 4) = 0;
    bytes[8] = 0;
    bytes[9] = 0;
    S4R_NO_TAIL_JUMP();
}

/* 0x4e3e90: thunk to CExtraCD::DeletingDestructor */
void *CC_THISCALL S4R_ExtraCD_DeletingDestructor(addons::CExtraCD *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
