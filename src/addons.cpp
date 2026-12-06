/*
 * addons.cpp - detection of the installed add-ons ("extra CDs")
 *
 * The game knows four add-ons. Each is an object of a class derived from
 * CExtraCD (itself derived from the interface IExtraCD):
 *
 *   object      class        registry key    required files          start screens
 *   ----------  -----------  --------------  ----------------------  ------------------------------
 *   0x7B8B4C    CMissionCD   ...\Extra1      Gfx\18.*                Menu\GuiSetMDStartscreens.dat
 *   0x7B8B50    CAddOn       ...\Extra2      Gfx\18.*, 28.*, ...     Menu\GuiSetAOStartscreens.dat
 *   0x7B8B54    CMissionCD2  ...\Extra3      Gfx\40.*, 41.*          Menu\GuiSetMD2Startscreens.dat
 *   0x7B8B58    CMissionCD3  ...\Extra4      Gfx\40.*, 41.*          Menu\GuiSetXMD3Startscreens.dat
 *
 * An add-on counts as installed when all its files exist AND the registry key
 * HKLM\SOFTWARE\BlueByte\Settlers4\ExtraN exists (WOW6432Node on 64-bit Windows).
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
#include "s4.h"

/* NULL-terminated file lists in the game's data section */
#define FILES_MISSIONCD  ((const char *const *)0x00654650)
#define FILES_ADDON      ((const char *const *)0x00654668)
#define FILES_MISSIONCD2 ((const char *const *)0x006546AC)
#define FILES_MISSIONCD3 ((const char *const *)0x006546D4)

#define REGISTRY_ROOT "SOFTWARE\\BlueByte\\Settlers4\\"

/* screen ids in the screen manager */
#define SCREEN_MISSIONCD  0x12
#define SCREEN_ADDON      0x1C
#define SCREEN_MISSIONCD2 0x28 /* MD2 and MD3 use the same id */

/* ---------------------------------------------------------------------- */
/* construction                                                           */
/* ---------------------------------------------------------------------- */

/* 0x4e3c70 etc.: new CMissionCD (operator new(12), CExtraCD::CExtraCD() 0x4e3e70, derived vtable) */
IExtraCD *CC_CDECL S4R_NewMissionCD()  { return new CMissionCD; }
IExtraCD *CC_CDECL S4R_NewAddOn()      { return new CAddOn; }      /* 0x4e3cf0 */
IExtraCD *CC_CDECL S4R_NewMissionCD2() { return new CMissionCD2; } /* 0x4e3d70 */
IExtraCD *CC_CDECL S4R_NewMissionCD3() { return new CMissionCD3; } /* 0x4e3df0 */

/* 0x4e3eb0 */
CExtraCD::~CExtraCD() { CExtraCD::Reset(); }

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

/* ---------------------------------------------------------------------- */
/* detection                                                              */
/* ---------------------------------------------------------------------- */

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
        if (!FUN_004e3f60_FileExists(*files))
            return false;
    return true;
}

/* 0x4f3020 - CRegistry::KeyExists(key): can HKLM\key be opened for reading? */
bool CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key)
{
    HKEY hKey;
    (void)self;
    if (!key || !*key)
        return false;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;
    RegCloseKey(hKey);
    return true;
}

/* shared body of the four Detect() functions */
static bool DetectExtra(const char *const *files, const char *keyName, const char *name)
{
    char key[0x400];
    bool ok = false;

    bool filesOk = S4R_AllFilesExist(files);
    if (filesOk) {
        crt_snprintf(key, sizeof key, "%s%s", REGISTRY_ROOT, keyName);
        ok = ((bool (CC_THISCALL *)(void *, const char *))VFUNC(g_pRegistry, 0))(g_pRegistry, key);
    }
    /* not in the original: report the answer, it decides which menu entries are shown */
    S4R_Log("add-on %-11s files %s, registry key %s%s -> %s", name, filesOk ? "present" : "MISSING",
            REGISTRY_ROOT, keyName, filesOk ? (ok ? "found: available" : "MISSING: not available") : "not checked: not available");
    return ok;
}

bool CMissionCD::Detect()  { return DetectExtra(FILES_MISSIONCD, "Extra1", "MissionCD"); }   /* 0x4e4430 */
bool CAddOn::Detect()      { return DetectExtra(FILES_ADDON, "Extra2", "AddOn"); }           /* 0x4e44d0 */
bool CMissionCD2::Detect() { return DetectExtra(FILES_MISSIONCD2, "Extra3", "MissionCD2"); } /* 0x4e4550 */
bool CMissionCD3::Detect() { return DetectExtra(FILES_MISSIONCD3, "Extra4", "MissionCD3"); } /* 0x4e45f0 */

/* ---------------------------------------------------------------------- */
/* switching screens                                                      */
/* ---------------------------------------------------------------------- */

/* 0x4e43f0 - back to the main menu's screen set */
void CExtraCD::ShowMainScreen(int a, int b)
{
    void *mgr = FUN_00572480_GetScreenManager();
    if (FUN_005726b0_ScreenManager_Current(mgr) != 0)
        FUN_00572550_ScreenManager_Show(mgr, 0, g_pStartScreensGuiSet, a, b);
}

/* load the add-on's GUI set on first use, then show its start screen unless it is already shown */
void CExtraCD::ShowStartScreenOf(const char *guiSetFile, int screen, bool onlyIfNotShown, bool alwaysLoad, int a, int b)
{
    if (alwaysLoad || !m_guiSet)
        FUN_004e4180_ExtraCD_LoadGuiSet(this, guiSetFile);
    void *mgr = FUN_00572480_GetScreenManager();
    if (onlyIfNotShown && FUN_005726b0_ScreenManager_Current(mgr) == screen)
        return;
    FUN_00572550_ScreenManager_Show(mgr, screen, m_guiSet, a, b);
}

/* 0x4e4480 */
void CMissionCD::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetMDStartscreens.dat", SCREEN_MISSIONCD, true, false, a, b);
}

/* 0x4e4520 - unlike the others, the Add-On reloads its GUI set every time and always switches */
void CAddOn::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetAOStartscreens.dat", SCREEN_ADDON, false, true, a, b);
}

/* 0x4e45a0 */
void CMissionCD2::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetMD2Startscreens.dat", SCREEN_MISSIONCD2, true, false, a, b);
}

/* 0x4e4640 */
void CMissionCD3::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetXMD3Startscreens.dat", SCREEN_MISSIONCD2, true, false, a, b);
}

/* Entry points for the hooks on the original member functions (qualified calls, no virtual dispatch) */
bool CC_THISCALL S4R_ExtraCD_IsAvailable(CExtraCD *self) { return self->CExtraCD::IsAvailable(); }
void CC_THISCALL S4R_ExtraCD_ShowMainScreen(CExtraCD *self, int a, int b) { self->CExtraCD::ShowMainScreen(a, b); }
bool CC_THISCALL S4R_MissionCD_Detect(CMissionCD *self) { return self->CMissionCD::Detect(); }
bool CC_THISCALL S4R_AddOn_Detect(CAddOn *self) { return self->CAddOn::Detect(); }
bool CC_THISCALL S4R_MissionCD2_Detect(CMissionCD2 *self) { return self->CMissionCD2::Detect(); }
bool CC_THISCALL S4R_MissionCD3_Detect(CMissionCD3 *self) { return self->CMissionCD3::Detect(); }
void CC_THISCALL S4R_MissionCD_ShowStartScreen(CMissionCD *self, int a, int b) { self->CMissionCD::ShowStartScreen(a, b); }
void CC_THISCALL S4R_AddOn_ShowStartScreen(CAddOn *self, int a, int b) { self->CAddOn::ShowStartScreen(a, b); }
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(CMissionCD2 *self, int a, int b) { self->CMissionCD2::ShowStartScreen(a, b); }
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(CMissionCD3 *self, int a, int b) { self->CMissionCD3::ShowStartScreen(a, b); }

/* ---------------------------------------------------------------------- */
/* users of the detection                                                 */
/* ---------------------------------------------------------------------- */

/* map / save game header as far as it is used here */
struct MapHeader {
    void   **vtable; /* vfunc 0 deserializes the header from an archive */
    uint32_t flags;  /* low word: header version (8); bits 16-23: required add-ons */
};

#define MAP_NEEDS_MISSIONCD       0x010000
#define MAP_NEEDS_MD1_AND_ADDON   0x0A0000 /* 0x020000 | 0x080000 */
#define MAP_NEEDS_ANY_ADDON       0x040000 /* Add-On, MD2 or MD3 */
#define MAP_NEEDS_MISSIONCD2      0x500000 /* 0x100000 | 0x400000 */
#define MAP_NEEDS_MD2_OR_MD3      0x200000
#define MAP_NEEDS_MISSIONCD3      0x800000

static bool Available(IExtraCD *cd) { return cd ? cd->IsAvailable() : false; }

/*
 * 0x4e65f0 - read a map's / save game's header (chunk 0x82) and check that the
 * add-ons it needs are installed. Used by the map lists and when loading.
 */
bool CC_CDECL S4R_MapAddOnsAvailable(void *archive, void *header)
{
    MapHeader *h = (MapHeader *)header;
    if (!h)
        return false;
    FUN_00404ea0_Archive_Read(archive, 0x82, 0, h, 0);

    uint32_t flags = h->flags;
    if ((flags & 0xFFFF) != 8)
        return false;
    uint32_t needs = flags & 0xFF0000;
    if (!needs)
        return true;

    bool md1   = Available(g_pMissionCD);
    bool addon = Available(g_pAddOn);
    bool md2   = Available(g_pMissionCD2);
    bool md3   = Available(g_pMissionCD3);

    bool ok = true;
    if (needs & MAP_NEEDS_MISSIONCD)
        ok = md1;
    if (needs & MAP_NEEDS_MD1_AND_ADDON)
        ok = ok && addon;
    if (needs & MAP_NEEDS_ANY_ADDON)
        ok = ok && (addon || md2 || md3);
    if (needs & MAP_NEEDS_MISSIONCD2)
        ok = ok && md2;
    if (needs & MAP_NEEDS_MD2_OR_MD3)
        ok = ok && (md2 || md3);
    if (needs & MAP_NEEDS_MISSIONCD3)
        ok = ok && md3;
    return ok;
}

/*
 * 0x4ce490 - replace "random" races (5) of the game setup with a real race.
 * Races 0-2 always; with an add-on installed and setup flag 1 set, also race 4
 * (rand() & 3 picks 0..3, and 3 is turned into 4).
 */
void CC_THISCALL S4R_RandomizeRaces(void *self)
{
    if (!*((char *)self + 0x41C4))
        return;
    for (int i = 0; i < *(int *)(g_gameSettings + 0x300); i++) {
        int *race = (int *)(g_gameSettings + 0x17C) + i;
        if (*race != 5)
            continue;
        if ((*(uint8_t *)(g_gameSettings + 0x218) & 1) &&
            (g_pAddOn->IsAvailable() || g_pMissionCD2->IsAvailable() || g_pMissionCD3->IsAvailable())) {
            *race = crt_rand() & 3;
            if (*race == 3)
                *race = 4;
        } else {
            *race = crt_rand() % 3;
        }
    }
}
