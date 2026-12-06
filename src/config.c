/*
 * config.c - configuration: Config\*.cfg, the configuration variables and the game settings
 *
 * The game keeps its settings in a configuration manager (a singleton from
 * BaseLib holding a std::map of sections and keys). Values reach the game in
 * two ways:
 *
 *  - 219 global integer variables (CConfigVar<int>, e.g. ADVGAMESETTINGS /
 *    ShowVideos at 0x7B8E20, whose value field 0x7B8E28 decides whether the
 *    intro videos play). Each is a static C++ object: before WinMain the CRT
 *    calls a small initializer that constructs it with its section, key and
 *    default, which registers it with the manager, and registers its
 *    destructor with atexit. Loading a .cfg file later overwrites the values of
 *    the registered variables. The table of all 219 is configvars.inc.
 *  - ReadSettings (0x4E8490), called by WinMain, which copies command-line
 *    overrides, the player name and URLs into further globals.
 *
 * Config\Video.cfg holds section [ADVGAMESETTINGS]; LoadConfigFiles loads it with
 * that section name, which also makes it the file written back for that
 * section. The tokenizer, the map and the file writer are BaseLib library code
 * and are still the original (manager vtable 0x604EF0).
 */
#include "s4.h"

/* ------------------------------------------------------------------------ */
/* 0x5994E0 - the configuration manager singleton                            */
/* ------------------------------------------------------------------------ */

void *CC_CDECL S4R_GetConfig(void)
{
    if (g_pConfigManager)
        return g_pConfigManager;

    char *mgr = game_new(0x20);
    if (mgr) {
        *(const void **)mgr = VTBL_ConfigManagerBase;
        mgr[4]   = 0; /* empty comparator / allocator objects */
        mgr[5]   = 0;
        mgr[0xC] = 0;

        /* std::map<...> m; - VC6 trees share one nil node per type, reference counted under a lock */
        char *node     = game_new(0x24);
        char *unneeded = node;
        *(void **)(node + 4) = NULL;
        *(int *)(node + 0x20) = 1; /* black */
        char lock[4];
        MSVCP60_Lockit_ctor(lock);
        if (!g_configMapNil) {
            g_configMapNil         = node;
            *(void **)node         = NULL;
            *(void **)((char *)g_configMapNil + 8) = NULL;
            unneeded               = NULL;
        }
        g_configMapNilRefs++;
        MSVCP60_Lockit_dtor(lock);
        if (unneeded)
            game_delete(unneeded);

        char *head = game_new(0x24); /* header node: left/right point to itself, parent = nil */
        *(void **)(head + 4)    = g_configMapNil;
        *(int *)(head + 0x20)   = 0;
        *(char **)(mgr + 8)     = head;
        *(int *)(mgr + 0x10)    = 0; /* size */
        *(char **)head          = head;
        *(char **)(head + 8)    = head;
        mgr[0x14]               = 0;

        void **list = game_new(0xC); /* std::list<...> */
        list[0] = list;
        list[1] = list;
        *(void ***)(mgr + 0x18) = list;
        *(int *)(mgr + 0x1C)    = 0;
        *(const void **)mgr     = VTBL_ConfigManager;
    }
    g_pConfigManager = mgr;
    return mgr;
}

/* ------------------------------------------------------------------------ */
/* CConfigVar<int>                                                           */
/* ------------------------------------------------------------------------ */

/* 0x599320 - base class constructor: registers the variable with the manager */
ConfigVar *CC_THISCALL S4R_ConfigVarBase_ctor(ConfigVar *self, const char *section, const char *key, int a, int b)
{
    self->flag5 = (uint8_t)a;
    self->valid = 1;
    self->flag6 = (uint8_t)b;
    self->flag7 = 0;
    self->vptr  = VTBL_ConfigVarBase;
    void *cfg   = S4R_GetConfig();
    Config_Register(cfg, section, key, self);
    return self;
}

/* 0x4498C0 */
ConfigVar *CC_THISCALL S4R_ConfigVar_ctor(ConfigVar *self, const char *section, const char *key, int def)
{
    S4R_ConfigVarBase_ctor(self, section, key, 1, 1);
    self->vptr  = VTBL_ConfigVarInt;
    self->value = def;
    return self;
}

/* 0x449910 */
void CC_THISCALL S4R_ConfigVar_dtor(ConfigVar *self)
{
    self->vptr = VTBL_ConfigVarDestroyed;
}

/* 0x4498F0 */
ConfigVar *CC_THISCALL S4R_ConfigVar_DeletingDtor(ConfigVar *self, int flags)
{
    S4R_ConfigVar_dtor(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* The static initializers. Per variable the original has four little functions:
 *   thunk:  call init; jmp register          (called by the CRT before WinMain)
 *   init:   var.CConfigVar(section, key, default)
 *   register: atexit(destroy)
 *   destroy:  if (!(guard & bit)) { guard |= bit; var.~CConfigVar(); }
 * Here one function replaces thunk, init and register, and a second one the destructor stub. */
typedef struct ConfigVarDef {
    ConfigVar  *var;
    const char *section;
    const char *key;
    int         def;
    uint8_t    *guard;
    uint8_t     bit;
} ConfigVarDef;

static const ConfigVarDef kConfigVars[] = {
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) \
    {(ConfigVar *)(var), section, key, def, (uint8_t *)(guard), bit},
#include "configvars.inc"
#undef CONFIG_VAR
};

static void ConfigVarDestroy(const ConfigVarDef *d)
{
    if (d->guard) {
        if (*d->guard & d->bit)
            return;
        *d->guard |= d->bit;
    }
    S4R_ConfigVar_dtor(d->var);
}

static int g_configVarsConstructed; /* diagnostics: how many of the initializers above ran */

static void ConfigVarInit(const ConfigVarDef *d, void (CC_CDECL *destroy)(void))
{
    g_configVarsConstructed++;
    S4R_ConfigVar_ctor(d->var, d->section, d->key, d->def);
    game_atexit(destroy);
}

#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit)                        \
    static void CC_CDECL ConfigVarDestroy_##n(void) { ConfigVarDestroy(&kConfigVars[n]); }    \
    void CC_CDECL S4R_ConfigVarInit_##n(void) { ConfigVarInit(&kConfigVars[n], ConfigVarDestroy_##n); }
#include "configvars.inc"
#undef CONFIG_VAR

/* ------------------------------------------------------------------------ */
/* 0x4EBEC0 / 0x4EBF70 - loading Config\*.cfg                                 */
/* ------------------------------------------------------------------------ */

/* section != NULL: the file belongs to that section (it is where the section gets saved to) */
void CC_CDECL S4R_LoadConfigFile(const char *name, const char *section)
{
    char path[0x400];
    if (!name)
        return;
    crt_snprintf(path, sizeof path - 1, "Config\\%s.cfg", name);
    path[sizeof path - 1] = '\0';
    bool ok = Config_LoadFile(g_pConfig, path, section);
    S4R_Log("config file %s%s%s: %s", path, section ? " -> " : "", section ? section : "", ok ? "loaded" : "not loaded");
}

void CC_CDECL S4R_LoadConfigFiles(void)
{
    /* read-only data */
    S4R_LoadConfigFile("AINames", NULL);
    S4R_LoadConfigFile("Animals", NULL);
    S4R_LoadConfigFile("Balancing", NULL);
    S4R_LoadConfigFile("Magic", NULL);
    S4R_LoadConfigFile("MainConfig", NULL);
    S4R_LoadConfigFile("Network", NULL);
    S4R_LoadConfigFile("SoundFX", NULL);
    S4R_LoadConfigFile("Soundtracks", NULL);
    S4R_LoadConfigFile("Transport", NULL);
    S4R_LoadConfigFile("WarningTypes", NULL);
    S4R_LoadConfigFile("Web", NULL);
    /* settings the game writes back */
    S4R_LoadConfigFile("GameSettings", "GAMESETTINGS");
    S4R_LoadConfigFile("MiscData2", "MISCDATA2");
    S4R_LoadConfigFile("Video", "ADVGAMESETTINGS");

    /* MiscData1 (language, manual and tips) is looked up through the game's file system */
    MsvcString path;
    path.allocator = 0;
    path.ptr       = NULL;
    path.len       = 0;
    path.res       = 0;
    bool found = ((bool (CC_THISCALL *)(void *, MsvcString *, const char *, int))VFUNC(g_pFileFinder, 2))(
        g_pFileFinder, &path, "Config\\MiscData1.cfg", 0x100002);
    if (found)
        Config_LoadFile(g_pConfig, path.ptr ? path.ptr : MsvcString_Nullstr, "MISCDATA1");
    MsvcString_Destroy(&path);
    S4R_Log("%d of %u config variables constructed by the rebuilt initializers; ADVGAMESETTINGS.ShowVideos = %d",
            g_configVarsConstructed, (unsigned)(sizeof kConfigVars / sizeof kConfigVars[0]), g_cfgPlayIntro);
}

/* 0x4EC0D0 */
bool CC_CDECL S4R_CreateTextManagerFromConfig(void)
{
    g_pTextManager = S4R_CreateTextManager(Config_GetInt(g_pConfig, "MISCDATA1", "Language", 0));
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x4BF870 - save Config\GameSettings.cfg                                    */
/* ------------------------------------------------------------------------ */

/* VC6's catch(...) also catches structured exceptions (access violations etc.).
 * Built like the catch handlers of winmain.c: an SEH record whose handler unwinds
 * the nested frames and resumes after the call with __builtin_longjmp. */
typedef struct CatchAllFrame {
    struct CatchAllFrame *next;
    void                 *handler;
    void                 *jmpBuf[5];
} CatchAllFrame;

static void SetSehHead(void *head) { __asm__ volatile("movl %0, %%fs:0" : : "r"(head) : "memory"); }

static void *SehHead(void)
{
    void *head;
    __asm__ volatile("movl %%fs:0, %0" : "=r"(head));
    return head;
}

EXCEPTION_DISPOSITION CC_CDECL S4R_CatchAllHandler(EXCEPTION_RECORD *rec, void *frame, CONTEXT *ctx, void *dispatcher)
{
    (void)ctx;
    (void)dispatcher;
    if (rec->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND))
        return ExceptionContinueSearch;
    __asm__ volatile("pushl %%ebx\n\t"
                     "pushl %%esi\n\t"
                     "pushl %%edi\n\t"
                     "pushl %%ebp\n\t"
                     "pushl $0\n\t"
                     "pushl %1\n\t"
                     "pushl $1f\n\t"
                     "pushl %0\n\t"
                     "call  _RtlUnwind@16\n"
                     "1:\n\t"
                     "popl  %%ebp\n\t"
                     "popl  %%edi\n\t"
                     "popl  %%esi\n\t"
                     "popl  %%ebx\n\t"
                     :
                     : "r"(frame), "r"(rec)
                     : "eax", "ecx", "edx", "memory");
    __builtin_longjmp(((CatchAllFrame *)frame)->jmpBuf, 1);
}
__asm__(".safeseh _S4R_CatchAllHandler");

void CC_CDECL __attribute__((noinline)) S4R_SaveGameSettings(void)
{
    volatile CatchAllFrame frame;
    if (__builtin_setjmp((void **)frame.jmpBuf)) {
        SetSehHead(frame.next);
        S4R_Log("saving Config\\GameSettings.cfg failed (exception caught)");
        return;
    }
    frame.handler = (void *)S4R_CatchAllHandler;
    frame.next    = SehHead();
    SetSehHead((void *)&frame);

    Config_Save(g_pConfig, "GAMESETTINGS", "Config\\GameSettings.cfg");

    SetSehHead(frame.next);
}

/* ------------------------------------------------------------------------ */
/* 0x4E8490 - ReadSettings                                                   */
/* ------------------------------------------------------------------------ */

/* 0x4E90A0 - the player name (by value; destroyed here, as the callee does in VC6) */
void CC_CDECL S4R_SetPlayerName(MsvcWString name)
{
    MSVCP60_WAssignStr(g_playerNameW, &name, 0, MSVCP60_Wnpos);

    const wchar_t *w = name.ptr ? name.ptr : MsvcWString_Nullstr;
    char           buf[256];
    size_t         n = crt_wcstombs(buf, w, crt_wcslen(w));
    buf[n]           = '\0';

    void      *entry = Config_GetEntry(g_pConfig, "GAMESETTINGS", "PlayerName");
    MsvcString value;
    MsvcString_Construct(&value, buf);
    ConfigEntry_SetString(entry, &value);
    MsvcString_Destroy(&value);

    S4R_SaveGameSettings();
    MSVCP60_WTidy(&name, true);
}

/* 0x4E9220 - names of the computer players: "(AI) " + AINAMES.Player1..9 */
void CC_CDECL S4R_LoadAINames(void)
{
    int i = 0;
    for (MsvcWString *dst = g_aiNamesW; dst < g_aiNamesWEnd; dst++) {
        char key[64];
        crt_sprintf(key, "Player%d", ++i);

        MsvcString def, name, tmp;
        MsvcString_Construct(&def, "AI Player");
        Config_GetString(g_pConfig, &name, "AINAMES", key, &def);
        MsvcString_Destroy(&def);
        game_operator_plus(&tmp, "(AI) ", &name);
        MSVCP60_AssignStr(&name, &tmp, 0, MSVCP60_npos);
        MsvcString_Destroy(&tmp);

        const char *src = name.ptr ? name.ptr : MsvcString_Nullstr;
        wchar_t     wide[64];
        size_t      n = crt_mbstowcs(wide, src, strlen(src));
        wide[n]       = 0;
        MSVCP60_WAssign(dst, wide, crt_wcslen(wide));
        MsvcString_Destroy(&name);
    }
}

/* dst = config string (default ""); trace `missing` when `checked` is empty */
static void ReadUrl(MsvcString *dst, const char *section, const char *key, const MsvcString *checked, const char *missing)
{
    MsvcString def, value, empty;
    MsvcString_Construct(&def, "");
    Config_GetString(g_pConfig, &value, section, key, &def);
    MSVCP60_AssignStr(dst, &value, 0, MSVCP60_npos);
    MsvcString_Destroy(&value);
    MsvcString_Destroy(&def);

    MsvcString_Construct(&empty, "");
    bool isEmpty = MSVCP60_EqStr(checked, &empty);
    MsvcString_Destroy(&empty);
    if (isEmpty)
        S4R_Trace(missing);
}

void CC_CDECL S4R_ReadSettings(void)
{
    /* command-line overrides of settings registered as config variables */
    g_cfgFullscreen   = Config_GetInt(g_pConfig, "COMMANDLINE", "gfxfullscreen", g_cfgFullscreen) != 0;
    g_cfgWindowWidth  = Config_GetInt(g_pConfig, "COMMANDLINE", "gfxwidth", g_cfgWindowWidth);
    g_cfgWindowHeight = Config_GetInt(g_pConfig, "COMMANDLINE", "gfxheight", g_cfgWindowHeight);
    g_cfgGfxMode      = Config_GetInt(g_pConfig, "COMMANDLINE", "gfxmode", g_cfgGfxMode);
    g_cfgBorderScroll = Config_GetInt(g_pConfig, "COMMANDLINE", "borderscroll", g_cfgBorderScroll);
    g_cfgScrollStep   = Config_GetInt(g_pConfig, "COMMANDLINE", "scrollstepvalue", g_cfgScrollStep);

    /* player name: GAMESETTINGS.PlayerName, the Windows user name instead of "Player1", -playername overrides */
    MsvcString name, def, tmp;
    MsvcString_Construct(&name, "");
    MsvcString_Construct(&def, "Player1");
    Config_GetString(g_pConfig, &tmp, "GAMESETTINGS", "PlayerName", &def);
    MSVCP60_AssignStr(&name, &tmp, 0, MSVCP60_npos);
    MsvcString_Destroy(&tmp);
    MsvcString_Destroy(&def);
    if (MSVCP60_CompareCStr(&name, 0, name.len, "Player1", 7) == 0) {
        char  user[256];
        DWORD size = sizeof user;
        memset(user, 0, sizeof user);
        GetUserNameA(user, &size);
        if (strlen(user) != 0)
            MSVCP60_Assign(&name, user, strlen(user));
    }
    Config_GetString(g_pConfig, &tmp, "COMMANDLINE", "playername", &name);
    MSVCP60_AssignStr(&name, &tmp, 0, MSVCP60_npos);
    MsvcString_Destroy(&tmp);

    const char *src = name.ptr ? name.ptr : MsvcString_Nullstr;
    wchar_t     wide[256];
    size_t      n = crt_mbstowcs(wide, src, strlen(src));
    wide[n]       = 0;
    MsvcWString wname;
    wname.allocator = 0;
    MSVCP60_WTidy(&wname, false);
    MSVCP60_WAssign(&wname, wide, crt_wcslen(wide));
    S4R_SetPlayerName(wname); /* takes ownership */

    S4R_LoadAINames();

    ReadUrl(g_helpUrlEnglish, "WEB", "HelpURLenglish", g_helpUrlEnglish,
            "GameSettings.cpp: No 'HelpURLenglish' given! Check 'Web.cfg'!");
    ReadUrl(g_normUrlEnglish, "WEB", "NormURLenglish", g_normUrlEnglish,
            "GameSettings.cpp: No 'm_strNormURLenglish' given! Check 'Web.cfg'!");
    ReadUrl(g_helpUrlGerman, "WEB", "HelpURLgerman", g_helpUrlGerman,
            "GameSettings.cpp: No 'm_strHelpURLgerman' given! Check 'Web.cfg'!");
    ReadUrl(g_normUrlGerman, "WEB", "NormURLgerman", g_normUrlGerman,
            "GameSettings.cpp: No 'm_strNormURLgerman' given! Check 'Web.cfg'!");
    ReadUrl(g_manualUrl, "MISCDATA1", "ManualURL", g_manualUrl,
            "GameSettings.cpp: No 'm_strManualURL' given! Check 'Web.cfg'!");
    /* bug of the original kept: the TipsURL check tests the manual URL */
    ReadUrl(g_tipsUrl, "MISCDATA1", "TipsURL", g_manualUrl, "GameSettings.cpp: No 'TipsURL' given! Check 'Web.cfg'!");

    S4R_SaveGameSettings();
    S4R_Log("settings read: player \"%s\", fullscreen %d, %dx%d", name.ptr ? name.ptr : "", g_cfgFullscreen,
            g_cfgWindowWidth, g_cfgWindowHeight);
    MsvcString_Destroy(&name);
}
