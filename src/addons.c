/*
 * addons.c - detection of the installed add-ons ("extra CDs")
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
 * vtable layout (all four classes):
 *   0 scalar deleting destructor     3 ShowStartScreen(a, b)
 *   1 Reset (frees the GUI set)      4 ShowMainScreen(a, b)    (shared, 0x4e43f0)
 *   2 IsAvailable() (shared)         5 Detect()
 */
#include "s4.h"

#define VT_CEXTRACD    ((void **)0x005DC2E0)
#define VT_CMISSIONCD  ((void **)0x005DC270)
#define VT_CADDON      ((void **)0x005DC28C)
#define VT_CMISSIONCD2 ((void **)0x005DC2A8)
#define VT_CMISSIONCD3 ((void **)0x005DC2C4)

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

/* new CMissionCD etc.: operator new(12), CExtraCD::CExtraCD() (0x4e3e70), then the derived vtable */
static ExtraCD *NewExtraCD(void **vtable)
{
    ExtraCD *cd = game_new(sizeof(ExtraCD));
    if (!cd)
        return NULL;
    cd->vtable    = VT_CEXTRACD;
    cd->guiSet    = NULL;
    cd->checked   = 0;
    cd->available = 0;
    cd->vtable    = vtable;
    return cd;
}

ExtraCD *CC_CDECL S4R_NewMissionCD(void)  { return NewExtraCD(VT_CMISSIONCD); }  /* 0x4e3c70 */
ExtraCD *CC_CDECL S4R_NewAddOn(void)      { return NewExtraCD(VT_CADDON); }      /* 0x4e3cf0 */
ExtraCD *CC_CDECL S4R_NewMissionCD2(void) { return NewExtraCD(VT_CMISSIONCD2); } /* 0x4e3d70 */
ExtraCD *CC_CDECL S4R_NewMissionCD3(void) { return NewExtraCD(VT_CMISSIONCD3); } /* 0x4e3df0 */

/* ---------------------------------------------------------------------- */
/* detection                                                              */
/* ---------------------------------------------------------------------- */

/* 0x4e43d0 - CExtraCD::IsAvailable(): Detect() once, then the cached answer */
bool CC_THISCALL S4R_ExtraCD_IsAvailable(ExtraCD *self)
{
    if (!self->checked) {
        self->checked   = 1;
        self->available = ((bool (CC_THISCALL *)(ExtraCD *))VFUNC(self, 5))(self);
    }
    return self->available;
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

/* 0x4e4430 / 0x4e44d0 / 0x4e4550 / 0x4e45f0 - Detect() of each class */
bool CC_THISCALL S4R_MissionCD_Detect(ExtraCD *self)  { (void)self; return DetectExtra(FILES_MISSIONCD, "Extra1", "MissionCD"); }
bool CC_THISCALL S4R_AddOn_Detect(ExtraCD *self)      { (void)self; return DetectExtra(FILES_ADDON, "Extra2", "AddOn"); }
bool CC_THISCALL S4R_MissionCD2_Detect(ExtraCD *self) { (void)self; return DetectExtra(FILES_MISSIONCD2, "Extra3", "MissionCD2"); }
bool CC_THISCALL S4R_MissionCD3_Detect(ExtraCD *self) { (void)self; return DetectExtra(FILES_MISSIONCD3, "Extra4", "MissionCD3"); }

/* ---------------------------------------------------------------------- */
/* switching screens                                                      */
/* ---------------------------------------------------------------------- */

/* 0x4e43f0 - CExtraCD::ShowMainScreen(a, b): back to the main menu's screen set */
void CC_THISCALL S4R_ExtraCD_ShowMainScreen(ExtraCD *self, int a, int b)
{
    (void)self;
    void *mgr = FUN_00572480_GetScreenManager();
    if (FUN_005726b0_ScreenManager_Current(mgr) != 0)
        FUN_00572550_ScreenManager_Show(mgr, 0, g_pStartScreensGuiSet, a, b);
}

/* load the add-on's GUI set on first use, then show its start screen unless it is already shown */
static void ShowStartScreen(ExtraCD *self, const char *guiSetFile, int screen, bool onlyIfNotShown, bool alwaysLoad,
                            int a, int b)
{
    if (alwaysLoad || !self->guiSet)
        FUN_004e4180_ExtraCD_LoadGuiSet(self, guiSetFile);
    void *mgr = FUN_00572480_GetScreenManager();
    if (onlyIfNotShown && FUN_005726b0_ScreenManager_Current(mgr) == screen)
        return;
    FUN_00572550_ScreenManager_Show(mgr, screen, self->guiSet, a, b);
}

/* 0x4e4480 */
void CC_THISCALL S4R_MissionCD_ShowStartScreen(ExtraCD *self, int a, int b)
{
    ShowStartScreen(self, "Menu\\GuiSetMDStartscreens.dat", SCREEN_MISSIONCD, true, false, a, b);
}

/* 0x4e4520 - unlike the others, the Add-On reloads its GUI set every time and always switches */
void CC_THISCALL S4R_AddOn_ShowStartScreen(ExtraCD *self, int a, int b)
{
    ShowStartScreen(self, "Menu\\GuiSetAOStartscreens.dat", SCREEN_ADDON, false, true, a, b);
}

/* 0x4e45a0 */
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(ExtraCD *self, int a, int b)
{
    ShowStartScreen(self, "Menu\\GuiSetMD2Startscreens.dat", SCREEN_MISSIONCD2, true, false, a, b);
}

/* 0x4e4640 */
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(ExtraCD *self, int a, int b)
{
    ShowStartScreen(self, "Menu\\GuiSetXMD3Startscreens.dat", SCREEN_MISSIONCD2, true, false, a, b);
}

/* ---------------------------------------------------------------------- */
/* users of the detection                                                 */
/* ---------------------------------------------------------------------- */

/* map / save game header as far as it is used here */
typedef struct MapHeader {
    void   **vtable; /* vfunc 0 deserializes the header from an archive */
    uint32_t flags;  /* low word: header version (8); bits 16-23: required add-ons */
} MapHeader;

#define MAP_NEEDS_MISSIONCD       0x010000
#define MAP_NEEDS_MD1_AND_ADDON   0x0A0000 /* 0x020000 | 0x080000 */
#define MAP_NEEDS_ANY_ADDON       0x040000 /* Add-On, MD2 or MD3 */
#define MAP_NEEDS_MISSIONCD2      0x500000 /* 0x100000 | 0x400000 */
#define MAP_NEEDS_MD2_OR_MD3      0x200000
#define MAP_NEEDS_MISSIONCD3      0x800000

static bool Available(ExtraCD *cd) { return cd ? ExtraCD_IsAvailable(cd) : false; }

/*
 * 0x4e65f0 - read a map's / save game's header (chunk 0x82) and check that the
 * add-ons it needs are installed. Used by the map lists and when loading.
 */
bool CC_CDECL S4R_MapAddOnsAvailable(void *archive, void *header)
{
    MapHeader *h = header;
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
            (ExtraCD_IsAvailable(g_pAddOn) || ExtraCD_IsAvailable(g_pMissionCD2) || ExtraCD_IsAvailable(g_pMissionCD3))) {
            *race = crt_rand() & 3;
            if (*race == 3)
                *race = 4;
        } else {
            *race = crt_rand() % 3;
        }
    }
}
