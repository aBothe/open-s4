/*
 * s4.h - address map of S4_Main.exe (Settlers IV Gold, file timestamp 3F8BE5BB, 2003-10-14)
 *
 * Everything listed here still lives in the original executable: global
 * variables, imports, and the functions that have NOT been rebuilt (they keep
 * their Ghidra-style names, FUN_xxxxxxxx, where their purpose is unknown).
 * Interfaces of the engine DLLs and of original classes are declared as C++
 * classes whose inline members call the original code. The rebuilt classes and
 * functions are declared at the bottom.
 *
 * Class names come from the game's RTTI (".?AVCStateLocalType@@" etc.) where it
 * has them; tools\rtti.py lists them with their vtables.
 */
#ifndef S4R_S4_H
#define S4R_S4_H

#include "msvc6.h"

#define S4_MAIN_TIMESTAMP 0x3F8BE5BBu

/* ===================================================================== */
/* Imports of S4_Main.exe (IAT slots)                                     */
/* ===================================================================== */

/* MSVCRT.DLL - called through the game's IAT so the game's CRT state is used */
struct MsvcTm { int sec, min, hour, mday, mon, year, wday, yday, isdst; };
#define crt_sprintf    ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780))
#define crt_snprintf   ((int (CC_CDECL *)(char *, size_t, const char *, ...))IAT_PTR(0x005C1770))
#define crt_vsnprintf  ((int (CC_CDECL *)(char *, size_t, const char *, va_list))IAT_PTR(0x005C1774))
#define crt_splitpath  ((void (CC_CDECL *)(const char *, char *, char *, char *, char *))IAT_PTR(0x005C1748))
#define crt_controlfp  ((unsigned (CC_CDECL *)(unsigned, unsigned))IAT_PTR(0x005C1758))
#define crt_srand      ((void (CC_CDECL *)(unsigned))IAT_PTR(0x005C16E0))
#define crt_rand       ((int (CC_CDECL *)(void))IAT_PTR(0x005C1784))
#define crt_getcwd     ((char *(CC_CDECL *)(char *, int))IAT_PTR(0x005C16D8))
#define crt_chdir      ((int (CC_CDECL *)(const char *))IAT_PTR(0x005C16DC))
#define crt_stricmp    ((int (CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C161C))
#define crt_gmtime     ((MsvcTm * (CC_CDECL *)(const int32_t *))IAT_PTR(0x005C16D4))
#define crt_malloc     ((void *(CC_CDECL *)(size_t))IAT_PTR(0x005C16CC))
#define crt_free       ((void (CC_CDECL *)(void *))IAT_PTR(0x005C16D0))
#define crt_strstr     ((char *(CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C169C))
#define crt_exit       ((void (CC_CDECL *)(int))IAT_PTR(0x005C1768))
#define crt_wcstombs   ((size_t (CC_CDECL *)(char *, const wchar_t *, size_t))IAT_PTR(0x005C1728))
#define crt_mbstowcs   ((size_t (CC_CDECL *)(wchar_t *, const char *, size_t))IAT_PTR(0x005C1730))
#define crt_wcslen     ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))
/* operator new / operator delete / atexit of the game (thunks into MSVCRT); runtime.cpp routes C++ new/delete here */
#define game_new       ((void *(CC_CDECL *)(size_t))0x005B0242)
#define game_delete    ((void (CC_CDECL *)(void *))0x005AFEF6)
#define game_atexit    ((int (CC_CDECL *)(void (CC_CDECL *)(void)))0x005B0204)
#define game_purecall  ((int (CC_CDECL *)(void))0x005B037A)

/* BB_SUPPORT.DLL (Blue Byte support library: tracing, crash handling) */
#define BBSupportSetErrorHandlingMode             ((void (CC_STDCALL *)(int))IAT_PTR(0x005C1040))
#define BBSupportOpenTraceFile                    ((void (CC_STDCALL *)(int, const char *))IAT_PTR(0x005C1024))
#define BBSupportSmartOpenTraceFile               ((void (CC_STDCALL *)(const char *, const char *))IAT_PTR(0x005C1018))
#define BBSupportTracePrint                       ((void (CC_STDCALL *)(unsigned, const char *))IAT_PTR(0x005C104C))
#define BBSupportTracePrintF                      ((void (CC_CDECL *)(unsigned, const char *, ...))IAT_PTR(0x005C1064))
#define BBSupportLoadDbgHelpDll                   ((int (CC_STDCALL *)(int))IAT_PTR(0x005C101C))
#define BBSupportActivateUnhandledExceptionFilter ((void (CC_STDCALL *)(void))IAT_PTR(0x005C1020))
#define BBSupportActivateNewHandler               ((void (CC_STDCALL *)(void))IAT_PTR(0x005C1028))
#define BBSupportActivateDbgReportHook            ((void (CC_STDCALL *)(void))IAT_PTR(0x005C102C))
#define BBSupportTraceDumpModules                 ((void (CC_STDCALL *)(void))IAT_PTR(0x005C1030))
#define BBSupportIsDevelopmentMachine             ((bool (CC_STDCALL *)(void))IAT_PTR(0x005C1048))
#define BBSupportDllVersionString                 ((const char *(CC_CDECL *)(void))IAT_PTR(0x005C1034))
#define BBSupportGetModuleTimeDateStamp           ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x005C103C))

/* ===================================================================== */
/* Engine DLL interfaces (members are __stdcall with `this` pushed first)  */
/* ===================================================================== */

/* dialog procedure of GuiEngine2: bool cb(int event, int control, int param) */
typedef bool(CC_CDECL *GuiDialogProc)(int event, int ctrl, int param);

/* events GuiEngine2 sends to a dialog procedure */
#define GUI_EVENT_OPEN        0
#define GUI_EVENT_HOVER       1 /* ctrl bit 16: entering */
#define GUI_EVENT_CLICK       3 /* ctrl low word: control id; ctrl bit 16: new check state */
#define GUI_EVENT_TOOLTIP     8 /* param: text id or -1 */
#define GUI_EVENT_TOOLTIP_EXT 9
#define GUI_EVENT_WHEEL       10 /* ctrl high word: signed wheel delta */
#define GUI_EVENT_CLOSE       11

/* CEvn_Event of EventEngine.dll; its constructor is inline, so VC6 expanded it at every use */
struct CEvn_Event {
    const void *vtable;  /* CEvn_Event::`vftable' (EventEngine.dll) */
    unsigned    type;    /* message / menu command */
    unsigned    wParam;
    unsigned    lParam;
    unsigned    extra;   /* first word of the event engine's current target handle */
    uint8_t     handled;

    CEvn_Event(unsigned type, unsigned wParam, unsigned lParam);
};
class IEventEngine;


class IEventEngine {
public:
    bool    SendAMessage(CEvn_Event &ev) { return ((bool (CC_STDCALL *)(IEventEngine *, CEvn_Event *))IAT_PTR(0x005C10A4))(this, &ev); }
    bool    DispatchSystemMessages() { return ((bool (CC_STDCALL *)(IEventEngine *))IAT_PTR(0x005C10C8))(this); }
    WNDPROC GetEventFunction() { return ((WNDPROC (CC_STDCALL *)(IEventEngine *))IAT_PTR(0x005C10B4))(this); }
    void    SetGuiEventProc(void *proc) { ((void (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(0x005C10BC))(this, proc); }
    bool    RegisterHandle(void *handle) { return ((bool (CC_STDCALL *)(IEventEngine *, void *))IAT_PTR(0x005C10C0))(this, handle); }
    /* data members used by the game */
    HWND   &Window() { return *(HWND *)((char *)this + 0x0C); }
    void  **&CurrentHandle() { return *(void ***)((char *)this + 0x18); }
    char   &InputBlocked() { return *((char *)this + 0x1C); } /* also the quit flag at shutdown */
};
/* the inline constructor as the game expands it: the target handle is the event engine's current one */
inline CEvn_Event::CEvn_Event(unsigned type_, unsigned wParam_, unsigned lParam_)
    : vtable(IAT_PTR(0x005C10A8)), type(type_), wParam(wParam_), lParam(lParam_), extra(0), handled(0)
{
    IEventEngine *engine = GAME_VAR(IEventEngine *, 0x00A32A10);
    void        **target = engine ? engine->CurrentHandle() : NULL;
    extra = target ? (unsigned)(uintptr_t)*target : 0;
}
/* CEvn_Logic (vtable import 0x5C10AC): a CEvn_Event with three more fields, used for game commands.
 * The game builds it either inline (FromInline) or with the imported constructor of CEvn_Event
 * (FromImport), then switches the vtable; the destructor is inline and trivial. */
struct CEvn_Logic : CEvn_Event {
    unsigned logic18; /* +0x18 */
    uint16_t logic1c; /* +0x1c */
    uint8_t  player;  /* +0x1e: sender, the local player number for commands sent to the session */

    explicit CEvn_Logic(unsigned type_, unsigned wParam_ = 0, uint8_t player_ = 0)
        : CEvn_Event(type_, wParam_, 0), logic18(0), logic1c(0), player(player_)
    {
        vtable = IAT_PTR(0x005C10AC);
    }
    static void FromImport(CEvn_Logic *ev, unsigned type_, unsigned wParam_, uint8_t player_);
};
/* ??0CEvn_Event@@QAE@IIIE@Z (EventEngine.dll): CEvn_Event(type, wParam, lParam, flag) */
#define CEvn_Event_ctor ((CEvn_Event * (CC_THISCALL *)(CEvn_Event *, unsigned, unsigned, unsigned, uint8_t))IAT_PTR(0x005C10B0))
inline void CEvn_Logic::FromImport(CEvn_Logic *ev, unsigned type_, unsigned wParam_, uint8_t player_)
{
    CEvn_Event_ctor(ev, type_, wParam_, 0, 0);
    ev->vtable  = IAT_PTR(0x005C10AC);
    ev->player  = player_;
    ev->logic18 = 0;
    ev->logic1c = 0;
}
#define GetEvnInterfaceVersion        ((int (CC_STDCALL *)(void))IAT_PTR(0x005C1098))
#define IEventEngine_ctor             ((void *(CC_THISCALL *)(void *))IAT_PTR(0x005C10B8))
#define CEvn_Event_vftable            IAT_PTR(0x005C10A8)
#define EVENTENGINE_INTERFACE_VERSION 5

/* SGfxRenderConfiguration of GfxEngine.dll, passed by value; the game keeps it at 0x7B9398 (render.cpp) */
struct SGfxRenderConfiguration {
    uint8_t  f00;        /* always 0 */
    bool     fullscreen;
    bool     guiMode;    /* the 800x600 menus (no game running) */
    bool     isNT4;
    uint32_t flags;      /* GFX_CFG_* */
    int      mode;       /* resolution index into g_resolutions */
    HWND     hwnd;
    int      width, height;
    int      x, y;       /* client origin on the screen */
    int      f20, f24;   /* always 0 */
};
static_assert(sizeof(SGfxRenderConfiguration) == 0x28, "SGfxRenderConfiguration");
#define GFX_CFG_LANDSCAPE_HW 0x01
#define GFX_CFG_OBJECT_HW    0x02
#define GFX_CFG_TEXTURE_HQ   0x04
#define GFX_CFG_FILTERING    0x08
#define GFX_CFG_PURE_SW      0x10
#define GFX_CFG_FORCE_BLIT   0x20
struct SGfxColor;
struct SGfxObjectInfo;
typedef SGfxObjectInfo *(CC_FASTCALL *GfxObjectInfoProc)(unsigned id, int unused);
typedef SGfxColor *(CC_FASTCALL *GfxMiniMapColorProc)(unsigned cell);
typedef void(CC_FASTCALL *GfxIconSelectProc)(int list);
typedef uint8_t(CC_FASTCALL *GfxIconGetProc)(unsigned key);
typedef int(CC_FASTCALL *GfxOwnerIdProc)(int cell);
typedef void *(CC_STDCALL *GfxReloadProc)(int what, bool a, bool b);

class IGfxEngine {
public:
    bool InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &swError, int &hwError, int &hwInfo)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration, bool, int *, int *, int *))IAT_PTR(0x005C11D4))(
            this, cfg, mmx, &swError, &hwError, &hwInfo);
    }
    bool RebuildRenderEnvironment(SGfxRenderConfiguration cfg)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration))IAT_PTR(0x005C118C))(this, cfg);
    }
    bool CheckRenderConfiguration(SGfxRenderConfiguration cfg)
    {
        return ((bool (CC_STDCALL *)(IGfxEngine *, SGfxRenderConfiguration))IAT_PTR(0x005C11C8))(this, cfg);
    }
    int  GetGfxMode() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C113C))(this); }
    void SetTriangleSize(int size) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(0x005C1140))(this, size); }
    void SetCameraMode(int mode) { ((void (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(0x005C1138))(this, mode); }
    void SetScrollOffsets(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(0x005C1144))(this, x, y); }
    int  GetRenderHeight(int height) { return ((int (CC_STDCALL *)(IGfxEngine *, int))IAT_PTR(0x005C119C))(this, height); }
    void SetCameraViewPosition(int x, int y) { ((void (CC_STDCALL *)(IGfxEngine *, int, int))IAT_PTR(0x005C1200))(this, x, y); }
    bool EnableMiniMap(bool on, int a, int b, HWND wnd) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool, int, int, HWND))IAT_PTR(0x005C1134))(this, on, a, b, wnd); }
    void SetGfxLayerAccess(int mapSize, void *landscape) { ((void (CC_STDCALL *)(IGfxEngine *, int, void *))IAT_PTR(0x005C1154))(this, mapSize, landscape); }
    void SetObjectLayerAccess(GfxObjectInfoProc proc, uint16_t *objects, uint16_t *layer2)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, GfxObjectInfoProc, uint16_t *, uint16_t *))IAT_PTR(0x005C1158))(this, proc, objects, layer2);
    }
    void SetMiniMapColorCallback(GfxMiniMapColorProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxMiniMapColorProc))IAT_PTR(0x005C115C))(this, proc); }
    void SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get)
    {
        ((void (CC_STDCALL *)(IGfxEngine *, GfxIconSelectProc, GfxIconGetProc))IAT_PTR(0x005C1160))(this, select, get);
    }
    void EnableIconLayer(bool on) { ((void (CC_STDCALL *)(IGfxEngine *, bool))IAT_PTR(0x005C1234))(this, on); }
    void SetReloadCallback(GfxReloadProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxReloadProc))IAT_PTR(0x005C11CC))(this, proc); }
    void SetOwnerIDCallback(GfxOwnerIdProc proc) { ((void (CC_STDCALL *)(IGfxEngine *, GfxOwnerIdProc))IAT_PTR(0x005C11D0))(this, proc); }
    bool IsGuiMode() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C11E0))(this); }
    void SetCursorShape(bool show, int shape) { ((void (CC_STDCALL *)(IGfxEngine *, bool, int))IAT_PTR(0x005C11A4))(this, show, shape); }
    bool RenderFrame(bool a, bool b) { return ((bool (CC_STDCALL *)(IGfxEngine *, bool, bool))IAT_PTR(0x005C1168))(this, a, b); }
    bool ShowFrame() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C116C))(this); }
    bool IsGfxEngineRebuilded() { return ((bool (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C11EC))(this); }
    int  GetCursorShape() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C11A8))(this); }
    void FixCursor(bool fix, bool hide) { ((void (CC_STDCALL *)(IGfxEngine *, bool, bool))IAT_PTR(0x005C1148))(this, fix, hide); }
    void DrawRectangle(RECT *rect, uint16_t color) { ((void (CC_STDCALL *)(IGfxEngine *, RECT *, uint16_t))IAT_PTR(0x005C114C))(this, rect, color); }
    int  GetOutputWidth() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C1218))(this); }
    int  GetOutputHeight() { return ((int (CC_STDCALL *)(IGfxEngine *))IAT_PTR(0x005C122C))(this); }
    int  GetClosestMapPoint(int x, int y, int &mapX, int &mapY)
    {
        return ((int (CC_STDCALL *)(IGfxEngine *, int, int, int *, int *))IAT_PTR(0x005C1224))(this, x, y, &mapX, &mapY);
    }
    static uint16_t ConvertRgbToHicol(int r, int g, int b) { return ((uint16_t (CC_STDCALL *)(int, int, int))IAT_PTR(0x005C1150))(r, g, b); }
};
#define IGfxEngine_dtor ((void (CC_THISCALL *)(IGfxEngine *))IAT_PTR(0x005C11E8))
#define IGfxEngine_ctor ((IGfxEngine * (CC_THISCALL *)(void *))IAT_PTR(0x005C11DC))
#define GetGfxInterfaceVersion ((unsigned (CC_STDCALL *)(void))IAT_PTR(0x005C11D8))
#define GFX_INTERFACE_VERSION 0xE5

class IGuiEngine {
public:
    bool Init(IGfxEngine *gfx, void *gfxManager, void *guiSet, int dialog, GuiDialogProc proc, int language)
    {
        return ((bool (CC_STDCALL *)(IGuiEngine *, IGfxEngine *, void *, void *, int, GuiDialogProc, int))IAT_PTR(0x005C12A8))(
            this, gfx, gfxManager, guiSet, dialog, proc, language);
    }
    void Resize(int x, int y, int w, int h) { ((void (CC_STDCALL *)(IGuiEngine *, int, int, int, int))IAT_PTR(0x005C12BC))(this, x, y, w, h); }
    bool RenderGui() { return ((bool (CC_STDCALL *)(IGuiEngine *))IAT_PTR(0x005C12A0))(this); }
    bool OpenDialog(int dialog, GuiDialogProc proc) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, GuiDialogProc))IAT_PTR(0x005C12AC))(this, dialog, proc); }
    bool CloseDialog(int dialog) { return ((bool (CC_STDCALL *)(IGuiEngine *, int))IAT_PTR(0x005C12B4))(this, dialog); }
    bool SetText(int dialog, int ctrl, const char *text) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, const char *))IAT_PTR(0x005C127C))(this, dialog, ctrl, text); }
    bool SetControlVisibility(int dialog, int ctrl, bool visible) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(0x005C124C))(this, dialog, ctrl, visible); }
    bool SetImages(int dialog, int ctrl, int image, int image2) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int, int))IAT_PTR(0x005C1294))(this, dialog, ctrl, image, image2); }
    bool EnableControl(int dialog, int ctrl, bool enable) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(0x005C1298))(this, dialog, ctrl, enable); }
    bool SelectControl(int dialog, int ctrl, bool select) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(0x005C12B8))(this, dialog, ctrl, select); }
    bool ResetRadioGroup(int dialog, int ctrl) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(0x005C1290))(this, dialog, ctrl); }
    bool SetEditProperties(int dialog, int ctrl, uint8_t a, uint8_t b) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, uint8_t, uint8_t))IAT_PTR(0x005C1278))(this, dialog, ctrl, a, b); }
    bool SetTooltip(const char *text) { return ((bool (CC_STDCALL *)(IGuiEngine *, const char *))IAT_PTR(0x005C1284))(this, text); }
    bool SetTooltipExt(const char *text) { return ((bool (CC_STDCALL *)(IGuiEngine *, const char *))IAT_PTR(0x005C1280))(this, text); }
    void EnableEventInput(bool enable) { ((void (CC_STDCALL *)(IGuiEngine *, bool))IAT_PTR(0x005C12A4))(this, enable); }
    const char *GetText(int dialog, int ctrl) { return ((const char *(CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(0x005C1274))(this, dialog, ctrl); }
    bool EraseOwnerImage(int dialog, int ctrl) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(0x005C1254))(this, dialog, ctrl); }
    /* SGuiRect &rect, unsigned short *&pixels, unsigned &pitch */
    bool LockOwnerImage(int dialog, int ctrl, void *rect, uint16_t **pixels, unsigned *pitch)
    {
        return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, void *, uint16_t **, unsigned *))IAT_PTR(0x005C1244))(
            this, dialog, ctrl, rect, pixels, pitch);
    }
    bool UnlockOwnerImage(int dialog, int ctrl) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(0x005C1240))(this, dialog, ctrl); }
};
#define GetGuiInterfaceVersion ((unsigned (CC_STDCALL *)(void))IAT_PTR(0x005C129C))
#define IGuiEngine_ctor        ((IGuiEngine * (CC_THISCALL *)(void *))IAT_PTR(0x005C123C))
#define IGuiEngine_dtor        ((void (CC_THISCALL *)(IGuiEngine *))IAT_PTR(0x005C1250))
#define GuiEngine2_EventProc   IAT_PTR(0x005C125C) /* bool __stdcall (SEventStruct&) */
#define g_emptyText            ((const char *)0x006829C4) /* "" in the game's data */

/* SoundEngine.dll (Miles based): music streams in playlists, samples from memory, speech files, voice chat */
class ISoundEngine {
public:
    bool Init(const char *path, int rate, bool stereo, int bits, int channels, int a)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, const char *, int, bool, int, int, int))IAT_PTR(0x005C1820))(
            this, path, rate, stereo, bits, channels, a);
    }
    bool VCStart(IEventEngine *events, int a) { return ((bool (CC_STDCALL *)(ISoundEngine *, IEventEngine *, int))IAT_PTR(0x005C1804))(this, events, a); }
    void SetTimerInterval(int ms) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1800))(this, ms); }
    void Perform() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C1864))(this); }
    void StopPlayback() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C1818))(this); }
    /* loop is a bool in the DLL; the game passes its callers' dword on unchanged */
    unsigned PlaySoundFromMemory(const void *data, const char *ext, unsigned size, int volume, int pan, int a, int loop)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const void *, const char *, unsigned, int, int, int, int))IAT_PTR(0x005C181C))(
            this, data, ext, size, volume, pan, a, loop);
    }
    unsigned PlaySoundFile(const char *file, int volume, int a)
    {
        return ((unsigned (CC_STDCALL *)(ISoundEngine *, const char *, int, int))IAT_PTR(0x005C185C))(this, file, volume, a);
    }
    void ChangeStreamVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1860))(this, v); }
    void ChangeSoundVolume(int v) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1868))(this, v); }
    void CreatePlaylists(int n) { ((void (CC_STDCALL *)(ISoundEngine *, int))IAT_PTR(0x005C1830))(this, n); }
    void InitPlaylist(int list, int a) { ((void (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(0x005C182C))(this, list, a); }
    bool AddTitleToPlaylist(int list, MsvcString *file, int fadeTime)
    {
        return ((bool (CC_STDCALL *)(ISoundEngine *, int, MsvcString *, int))IAT_PTR(0x005C1828))(this, list, file, fadeTime);
    }
    unsigned StartPlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(0x005C1834))(this, list, volume); }
    unsigned ChangePlaylist(int list, int volume) { return ((unsigned (CC_STDCALL *)(ISoundEngine *, int, int))IAT_PTR(0x005C1844))(this, list, volume); }
    void StopStreams() { ((void (CC_STDCALL *)(ISoundEngine *))IAT_PTR(0x005C1838))(this); }
    bool IsRunning(unsigned h) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(0x005C183C))(this, h); }
    void StopSample(unsigned h) { ((void (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(0x005C1840))(this, h); }
    bool Fade(unsigned h, int volume, int ms) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int, int))IAT_PTR(0x005C1848))(this, h, volume, ms); }
    bool ChangeVolume(unsigned h, int v) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))IAT_PTR(0x005C1850))(this, h, v); }
    bool ChangePan(unsigned h, int pan) { return ((bool (CC_STDCALL *)(ISoundEngine *, unsigned, int))IAT_PTR(0x005C1854))(this, h, pan); }
    int  GetVolume(unsigned h) { return ((int (CC_STDCALL *)(ISoundEngine *, unsigned))IAT_PTR(0x005C1858))(this, h); }
};
#define GetSoundInterfaceVersion  ((unsigned (CC_STDCALL *)(void))IAT_PTR(0x005C1810))
#define ISoundEngine_ctor         ((ISoundEngine * (CC_THISCALL *)(void *))IAT_PTR(0x005C1824))
#define VTBL_SoundEngine          ((const void *)0x005E879C) /* S4_Main's vtable of ISoundEngine (deleting destructor 0x4EC8E0) */
#define SOUND_INTERFACE_VERSION   0x97
#define ISoundEngine_Perform(e)   ((ISoundEngine *)(e))->Perform()

/* ===================================================================== */
/* Original classes still used (members call the original code)           */
/* ===================================================================== */

/* language text table: vfunc 1 = text of a text id */
class CTextManager {
public:
    const char *GetText(int id) { return ((const char *(CC_THISCALL *)(CTextManager *, int))VFUNC(this, 1))(this, id); }
};
#define FUN_004f4ed0_CTextManager_ctor ((CTextManager * (CC_THISCALL *)(void *, int))0x004F4ED0)

/* BaseLib configuration manager (singleton behind GetConfig 0x5994E0, vtable 0x604EF0) */
class CConfigManager {
public:
    void SetCommandLine(const char *sec, unsigned argc, char **argv)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const char *, unsigned, char **))VFUNC(this, 2))(this, sec, argc, argv);
    }
    int GetInt(const char *sec, const char *key, int def)
    {
        return ((int (CC_THISCALL *)(CConfigManager *, const char *, const char *, int))VFUNC(this, 3))(this, sec, key, def);
    }
    /* returns std::string: hidden out pointer first */
    MsvcString *GetString(MsvcString *ret, const char *sec, const char *key, const MsvcString *def)
    {
        return ((MsvcString * (CC_THISCALL *)(CConfigManager *, MsvcString *, const char *, const char *, const MsvcString *))
                    VFUNC(this, 5))(this, ret, sec, key, def);
    }
    /* number of keys of a section (the playlist loader, sound.cpp, takes it as the number of entries) */
    int GetKeyCount(const char *sec) { return ((int (CC_THISCALL *)(CConfigManager *, const char *))VFUNC(this, 10))(this, sec); }
    void *GetEntry(const char *sec, const char *key)
    {
        return ((void *(CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 6))(this, sec, key);
    }
    void RegisterTable(const void *table, int count)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const void *, int))VFUNC(this, 7))(this, table, count);
    }
    void Save(const char *sec, const char *path)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 9))(this, sec, path);
    }
    void Register(const char *sec, const char *key, void *var)
    {
        ((void (CC_THISCALL *)(CConfigManager *, const char *, const char *, void *))VFUNC(this, 12))(this, sec, key, var);
    }
    bool LoadFile(const char *path, const char *sec)
    {
        return ((bool (CC_THISCALL *)(CConfigManager *, const char *, const char *))VFUNC(this, 16))(this, path, sec);
    }
};
/* config entry: vfunc 5 = set from a std::string */
#define ConfigEntry_SetString(e, s) ((void (CC_THISCALL *)(void *, const MsvcString *))VFUNC(e, 5))(e, s)

/* object at 0x7B89B0 (pointer at 0x65380C): vfunc 1 = start-up check, vfunc 2 = find a file through the game's file system */
class CFileSystem {
public:
    bool StartupCheck(int a) { return ((bool (CC_THISCALL *)(CFileSystem *, int))VFUNC(this, 1))(this, a); }
    /* std::string out; returns whether a file matching `pattern` was found */
    bool FindFile(MsvcString *out, const char *pattern, int flags)
    {
        return ((bool (CC_THISCALL *)(CFileSystem *, MsvcString *, const char *, int))VFUNC(this, 2))(this, out, pattern, flags);
    }
};

/* BaseLib CFile / CFileEx (classes from ..\BaseLib\Include\File.h and FileEx.h, inlined by the compiler).
 * They keep the original vtables; their out-of-line member functions are rebuilt in file.cpp. */
struct CFile {                  /* CFile : IFile, 0x30 bytes (RTTI ".?AVCFile@@") */
    const void *vptr;              /* +0x00 */
    MsvcString  name;              /* +0x04 */
    int         field14;           /* +0x14 */
    MsvcString  delimiters;        /* +0x18 */
    int         field28;           /* +0x28 */
    int         field2c;           /* +0x2c */
};
struct CFileEx {                /* CFileEx : CFile, virtual IFileEx, 0x54 bytes */
    CFile    file;              /* +0x00 */
    const int  *vbptr;             /* +0x30 */
    int         field34;           /* +0x34 */
    uint8_t     flag38, flag39;    /* +0x38 */
    uint8_t     pad3a[2];
    int         field3c;           /* +0x3c */
    int         field40, field44, field48;
    int         vtordisp;          /* +0x4c */
    const void *vbaseVptr;         /* +0x50: the virtual base IFileEx */
};
#define VTBL_IFile_base     ((const void *)0x005C1B48)
#define VTBL_CFile          ((const void *)0x005C1B68)
#define VTBL_CFileEx        ((const void *)0x005C1C94)
#define VTBL_CFileEx_IFileEx ((const void *)0x005C1C68)
#define VTBL_IFileEx        ((const void *)0x005C1CB4)
#define VBTBL_CFileEx       ((const int *)0x005C1CDC)
#define FILE_H              "..\\BaseLib\\Include\\File.h"
#define FILEEX_H            "..\\BaseLib\\Include\\FileEx.h"
/* file.cpp: CFile (this = the CFile) */
void   CC_THISCALL S4R_CFile_Open(CFile *self, const MsvcString *name, int mode, const char *file, int line);
void   CC_THISCALL S4R_CFile_OpenC(CFile *self, const char *name, int mode, const char *file, int line);
size_t CC_THISCALL S4R_CFile_Read(CFile *self, void *buf, size_t size, size_t count, const char *file, int line);
size_t CC_THISCALL S4R_CFile_Write(CFile *self, const void *buf, size_t size, size_t count, const char *file, int line);
int    CC_THISCALL S4R_CFile_Seek(CFile *self, long offset, int origin, const char *file, int line);
long   CC_THISCALL S4R_CFile_Tell(CFile *self, const char *file, int line);
long   CC_THISCALL S4R_CFile_GetSize(CFile *self);
int    CC_THISCALL S4R_CFile_IsEof(CFile *self);
int    CC_THISCALL S4R_CFile_Close(CFile *self, const char *file, int line);
CFile *CC_THISCALL S4R_CFile_ctor(CFile *self); /* 0x407280: the CFile part of a CFileEx built with new */
void   CC_THISCALL S4R_CFile_dtor(CFile *self);
/* file.cpp: CFileEx (base = the IFileEx subobject at +0x50, as FileEx_Base gives it) */
void     CC_THISCALL S4R_CFileEx_Open(void *base, const MsvcString *name, int mode, bool map, const char *file, int line);
void     CC_THISCALL S4R_CFileEx_OpenC(void *base, const char *name, int mode, bool map, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Read(void *base, void *buf, int size, int count, const char *file, int line);
size_t   CC_THISCALL S4R_CFileEx_Write(void *base, const void *buf, size_t size, size_t count, const char *file, int line);
long     CC_THISCALL S4R_CFileEx_GetSize(CFileEx *f);
int      CC_THISCALL S4R_CFileEx_Close(void *base, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Seek(void *base, long offset, int origin, const char *file, int line);
bool     CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line);
uint8_t *CC_THISCALL S4R_CFileEx_GetData(void *base);
void     CC_THISCALL S4R_CFileEx_Delete(void *base);
void     CC_THISCALL S4R_CFileEx_dtor(CFileEx *f);
extern "C" void CC_CDECL S4R_FileTrace(const char *format, const char *file, int line, ...);
/* the inlined constructor and destructor of CFileEx (menustate.cpp), and its virtual base IFileEx */
void  FileEx_Construct(CFileEx *f);
void  FileEx_Destruct(CFileEx *f);
void *FileEx_Base(CFileEx *f);
#define CBBFILEEXCEPTION_TYPE ".?AVCBBFileException@@" /* what BaseLib's file functions throw */

/* "scalar deleting destructor" virtual call of an object of the original code: obj->~T(); operator delete(obj) */
#define CppDeleteObject(obj, slot) ((void (CC_THISCALL *)(void *, int))VFUNC(obj, slot))(obj, 1)

/* ===================================================================== */
/* Rebuilt classes shared between files                                    */
/* ===================================================================== */

/* Add-ons ("extra CDs"), addons.cpp. Layout as in the original (12 bytes). */
class IExtraCD {
public:
    virtual ~IExtraCD() {}
    virtual void Reset() = 0;
    virtual bool IsAvailable() = 0;
    virtual void ShowStartScreen(int a, int b) = 0;
    virtual void ShowMainScreen(int a, int b) = 0;
    virtual bool Detect() = 0;
};

class CExtraCD : public IExtraCD {
public:
    CExtraCD() : m_guiSet(NULL), m_checked(false), m_available(false) {}
    ~CExtraCD() override;
    void Reset() override;                         /* 0x4e3f30 */
    bool IsAvailable() override;                   /* 0x4e43d0 */
    void ShowMainScreen(int a, int b) override;    /* 0x4e43f0 */

    void *m_guiSet;    /* +4: GUI set with the add-on's start screens, loaded on first use */
    bool  m_checked;   /* +8: IsAvailable() result is cached */
    bool  m_available; /* +9 */

protected:
    void ShowStartScreenOf(const char *guiSetFile, int screen, bool onlyIfNotShown, bool alwaysLoad, int a, int b);
};

class CMissionCD : public CExtraCD {   /* Extra1: Mission CD */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4480 */
    bool Detect() override;                      /* 0x4e4430 */
};
class CAddOn : public CExtraCD {       /* Extra2: Add-On (Trojans) */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4520 */
    bool Detect() override;                      /* 0x4e44d0 */
};
class CMissionCD2 : public CExtraCD {  /* Extra3: Mission CD 2 ("Die Neue Welt") */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e45a0 */
    bool Detect() override;                      /* 0x4e4550 */
};
class CMissionCD3 : public CExtraCD {  /* Extra4: Mission CD 3 */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4640 */
    bool Detect() override;                      /* 0x4e45f0 */
};

/* Configuration variables (BaseLib). Static objects of the game; they keep the original vtables
 * because the configuration manager (original code) calls their virtual functions, so these
 * classes declare no virtual functions of their own. config.cpp */
class CConfigVar {               /* 8 bytes; RTTI ".?AVCConfigVar@@" (vtable 0x5C5A40) */
public:
    CConfigVar(const char *section, const char *key, int a, int b); /* 0x599320: registers itself */
    const void *m_vptr;
    uint8_t     m_valid;         /* +4: set to 1 by the constructor */
    uint8_t     m_flag5, m_flag6; /* +5, +6: constructor arguments, both 1 for every variable of the game */
    uint8_t     m_flag7;         /* +7: 0 */
};
class CStaticConfigVarInt : public CConfigVar { /* 0xC bytes; vtable 0x5C6E78 */
public:
    CStaticConfigVarInt(const char *section, const char *key, int def); /* 0x4498c0 */
    ~CStaticConfigVarInt();                                             /* 0x449910 */
    int m_value;                 /* +8: what the game reads, e.g. g_cfgPlayIntro is ShowVideos.m_value */
};
CConfigVar *CC_THISCALL S4R_ConfigVarBase_ctor(CConfigVar *self, const char *section, const char *key, int a, int b);
CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_ctor(CStaticConfigVarInt *self, const char *section, const char *key, int def);
CStaticConfigVarInt *CC_THISCALL S4R_ConfigVar_DeletingDtor(CStaticConfigVarInt *self, int flags);
void CC_THISCALL S4R_ConfigVar_dtor(CStaticConfigVarInt *self);

/* hook entry points on the original members (addons.cpp) */
bool CC_THISCALL S4R_ExtraCD_IsAvailable(CExtraCD *self);                      /* 0x4e43d0 */
void CC_THISCALL S4R_ExtraCD_ShowMainScreen(CExtraCD *self, int a, int b);      /* 0x4e43f0 */
bool CC_THISCALL S4R_MissionCD_Detect(CMissionCD *self);                        /* 0x4e4430 */
bool CC_THISCALL S4R_AddOn_Detect(CAddOn *self);                                /* 0x4e44d0 */
bool CC_THISCALL S4R_MissionCD2_Detect(CMissionCD2 *self);                      /* 0x4e4550 */
bool CC_THISCALL S4R_MissionCD3_Detect(CMissionCD3 *self);                      /* 0x4e45f0 */
void CC_THISCALL S4R_MissionCD_ShowStartScreen(CMissionCD *self, int a, int b);   /* 0x4e4480 */
void CC_THISCALL S4R_AddOn_ShowStartScreen(CAddOn *self, int a, int b);           /* 0x4e4520 */
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(CMissionCD2 *self, int a, int b); /* 0x4e45a0 */
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(CMissionCD3 *self, int a, int b); /* 0x4e4640 */

/* Game states (CGameState, vtable 0x5D816C in the original): created by a factory
 * function stored in the state list, run once per main-loop tick, receive the menu commands. */
class CGameState {
public:
    virtual ~CGameState() {}
    virtual bool Run() { return false; }                                   /* 0x4bca10 */
    virtual bool HandleEvent(const CEvn_Event *ev) { (void)ev; return false; } /* 0x4bca20 */
};

/* The running game (state factory 0x4C4850, vtable 0x5D8FB0). Still original except the function that
 * ends the game (ingame.cpp); the members are reached through their offsets. Never constructed here. */
class CStateGame : public CGameState {
public:
    bool Run() override; /* 0x4c54a0: one frame (ingame.cpp) */
    void OnGameEnd();    /* 0x4c5b90, called by Run */
    bool DrawGame();       /* 0x4c6110: render the frame of the game (render.cpp) */
    void SetupMapLayers(); /* 0x4c64b0: give GfxEngine the map and the callbacks (render.cpp) */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c75f0: input and session events (gameinput.cpp) */

    /* members used by Run */
    DWORD    &NextFrameTime() { return *(DWORD *)((char *)this + 0x04); }    /* when the next game tick is due */
    DWORD    &RenderTime() { return *(DWORD *)((char *)this + 0x08); }       /* ms the last DrawGame took (render.cpp) */
    unsigned &RenderHistory() { return *(unsigned *)((char *)this + 0x0C); } /* shift register, bit 31 = rendered */
    int      &Field10() { return *(int *)((char *)this + 0x10); }
    unsigned &SeedSyncTick() { return *(unsigned *)((char *)this + 0x14); }
    int      &Field18() { return *(int *)((char *)this + 0x18); }
    uint8_t  &CatchUp() { return *((uint8_t *)this + 0x1C); }  /* run up to 840 ticks in one frame */
    uint8_t  &Timed() { return *((uint8_t *)this + 0x1D); }    /* 0: render only, no game ticks */
    uint8_t  &NoTicks() { return *((uint8_t *)this + 0x1E); }  /* 1: timed rendering, but no game ticks */
    int      &Field70() { return *(int *)((char *)this + 0x70); }
    uint8_t  &SendSync() { return *((uint8_t *)this + 0x84); } /* send the random seed and the 0xFA6 value */
    uint8_t  &FrameDrawn() { return *((uint8_t *)this + 0x85); } /* set by DrawGame */
    uint8_t  &Started() { return *((uint8_t *)this + 0xD9); }  /* the first frame has run */
    unsigned &Tick0xDC() { return *(unsigned *)((char *)this + 0xDC); }
    uint8_t  &SendFA8() { return *((uint8_t *)this + 0xE0); }

    void    *Session20() { return (char *)this + 0x20; }       /* object tested by 0x5839F0 */
    int     &ResultTeam() { return *(int *)((char *)this + 0x58); } /* compared with the local player's team */
    uint8_t &EndRequested() { return *((uint8_t *)this + 0xDB); } /* set by HandleEvent on event 0x17 */
};
void CC_THISCALL S4R_CStateGame_OnGameEnd(CStateGame *self);
bool CC_THISCALL S4R_CStateGame_Run(CStateGame *self);
bool CC_THISCALL S4R_CStateGame_HandleEvent(CStateGame *self, const CEvn_Event *ev);
bool CC_THISCALL S4R_CStateGame_DrawGame(CStateGame *self);
void CC_THISCALL S4R_CStateGame_SetupMapLayers(CStateGame *self);

/* main menu, menustate.cpp; 0x10 bytes, vtable 0x5D9904 in the original */
class CStateMainMenu : public CGameState {
public:
    explicit CStateMainMenu(int param);                /* 0x4d4aa0 */
    ~CStateMainMenu() override;                        /* 0x4d5150 (deleting: 0x4d5130) */
    bool Run() override;                               /* 0x4d5940 */
    bool HandleEvent(const CEvn_Event *ev) override;   /* 0x4d51a0 */
    static CGameState *CC_CDECL Create(int param);     /* 0x4d4a40: the state factory */

    int     m_param;       /* +4: sub-menu to open right away (0 = main screen) */
    uint8_t m_leave;       /* +8: Run() returns false when set */
    int     m_keySequence; /* +0xc: progress of the installation-check key combination */
};
CStateMainMenu *CC_THISCALL S4R_MainMenuState_ctor(CStateMainMenu *self, int param);
CStateMainMenu *CC_THISCALL S4R_MainMenuState_DeletingDtor(CStateMainMenu *self, int flags);
void CC_THISCALL S4R_MainMenuState_dtor(CStateMainMenu *self);
bool CC_THISCALL S4R_MainMenuState_HandleEvent(CStateMainMenu *self, const CEvn_Event *ev);
bool CC_THISCALL S4R_MainMenuState_Run(CStateMainMenu *self);

/* The single-player states of singleplayer.cpp. Each is created by its factory (the address the
 * state list stores, hooked), keeps the size of the original and has its own vtable. */
class CStateLocalType : public CGameState {      /* "Single Player" screen (dialog 7); 4 bytes, vtable 0x5D9808 */
public:
    explicit CStateLocalType(int param);           /* 0x4d45c0 */
    ~CStateLocalType() override;                   /* 0x4d4650 (deleting: 0x4d4630) */
    bool Run() override;                           /* 0x4d4930 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4d46a0 */
    void Open();                                   /* 0x4d49a0 */
    static CGameState *CC_CDECL Create(int param); /* 0x4d4560 */
};
class CStateCampaign3X3 : public CGameState {    /* "The Three Races Campaign" (dialog 8); 4 bytes, vtable 0x5D8B38 */
public:
    explicit CStateCampaign3X3(int param);         /* 0x4c2a70 */
    ~CStateCampaign3X3() override;                 /* 0x4c2b10 (deleting: 0x4c2af0) */
    bool Run() override;                           /* 0x4c2ce0 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c2b60 */
    void Open();                                   /* 0x4c2d50 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c2a10 */
};
class CStateBriefing : public CGameState {       /* mission briefing (dialog 0xA); 0x10 bytes, vtable 0x5D8A54 */
public:
    explicit CStateBriefing(int param);            /* 0x4c1310: param = mission << 16 | campaign */
    ~CStateBriefing() override;                    /* 0x4c15f0 (deleting: 0x4c15d0) */
    bool Run() override;                           /* 0x4c1ee0 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c1640 */
    void ShowPreview(bool show);                   /* 0x4c1f70 */
    void Open();                                   /* 0x4c2030 */
    bool CreateGui(void *guiSet);                  /* 0x4c22d0 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c0eb0 */
    static void CC_CDECL SetTexts(int campaign, int mission); /* 0x4c2420 */

    int     m_campaign;     /* +4: 0 = no campaign (map chosen elsewhere), 1 Romans, 2 Vikings, 3 Mayas, 4 Dark Tribe */
    int     m_mission;      /* +8: 0-based */
    uint8_t m_previewShown; /* +0xc: minimap drawn into the preview image */
};
class CStateEndStatistic : public CGameState {   /* statistics after a game (dialog 0xD); 4 bytes, vtable 0x5D8EC8 */
public:
    explicit CStateEndStatistic(int param);        /* 0x4c3f30 */
    ~CStateEndStatistic() override;                /* 0x4c4050 (deleting: 0x4c4030) */
    bool Run() override;                           /* 0x4c4370 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c40a0 */
    void Open();                                   /* 0x4c43e0 */
    bool CreateGui(void *guiSet);                  /* 0x4c4680 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c3ed0 */
};

/* hook entry points on the original members of a state class C (qualified calls, no virtual dispatch) */
#define S4R_STATE_HOOKS(C)                                                     \
    C   *CC_THISCALL S4R_##C##_ctor(C *self, int param);                       \
    C   *CC_THISCALL S4R_##C##_DeletingDtor(C *self, int flags);               \
    void CC_THISCALL S4R_##C##_dtor(C *self);                                  \
    bool CC_THISCALL S4R_##C##_Run(C *self);                                   \
    bool CC_THISCALL S4R_##C##_HandleEvent(C *self, const CEvn_Event *ev);     \
    void CC_THISCALL S4R_##C##_Open(C *self);
S4R_STATE_HOOKS(CStateLocalType)
S4R_STATE_HOOKS(CStateCampaign3X3)
S4R_STATE_HOOKS(CStateBriefing)
S4R_STATE_HOOKS(CStateEndStatistic)
void CC_THISCALL S4R_CStateBriefing_ShowPreview(CStateBriefing *self, bool show);
bool CC_THISCALL S4R_CStateBriefing_CreateGui(CStateBriefing *self, void *guiSet);
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(CStateEndStatistic *self, void *guiSet);

/* ===================================================================== */
/* Global variables                                                       */
/* ===================================================================== */
#define g_hInstance             GAME_VAR(HINSTANCE, 0x00A325A8)
#define g_versionString         ((char *)0x00A325B0)          /* char[100] */
#define g_serialNumber          ((char *)0x00A32618)          /* char[100], HKLM ...\Settlers4\SerialNumber */
#define g_argv                  GAME_VAR(char **, 0x00A3267C)
#define g_buildDate             ((char *)0x00A32680)          /* char[16], "MMDDhhmm" from PE timestamp */
#define g_argc                  GAME_VAR(unsigned, 0x00A32690)
#define g_versionMajor          GAME_VAR(unsigned, 0x00A32694)
#define g_versionMinor          GAME_VAR(unsigned, 0x00A32698)
#define g_versionBuild          GAME_VAR(unsigned, 0x00A3269C)
#define g_displayValue0         GAME_VAR(int, 0x00A326A4)     /* queried from g_pDisplayInfo, meaning unknown */
#define g_displayValue1         GAME_VAR(int, 0x00A326A0)
#define g_displayValue2         GAME_VAR(int, 0x00A326A8)
#define g_hMainWnd              GAME_VAR(HWND, 0x00A326AC)
#define g_fileVersionMS         GAME_VAR(DWORD, 0x00A326B0)
#define g_fileVersionLS         GAME_VAR(DWORD, 0x00A326B4)
#define g_hInstanceMutex        GAME_VAR(HANDLE, 0x00A326B8)

class CSoundManager;
#define g_pGfxEngine            GAME_VAR(IGfxEngine *, 0x00A32A08)
#define g_pGuiEngine            GAME_VAR(IGuiEngine *, 0x00A32A0C)
#define g_pEventEngine          GAME_VAR(IEventEngine *, 0x00A32A10) /* IEventEngine (EventEngine.dll) */
#define g_pSoundEngine          GAME_VAR(ISoundEngine *, 0x00A32A14)
class CGfxManager;
#define g_pGfxManager           GAME_VAR(CGfxManager *, 0x00A32A1C) /* gfxmanager.cpp */
#define g_pMusic                GAME_VAR(CSoundManager *, 0x00A32A20) /* sound.cpp */
#define g_pConfig               GAME_VAR(CConfigManager *, 0x00A32A34)
#define g_pNetGame              GAME_VAR(void *, 0x00A32A38)  /* network / local game session object */
#define g_pTextManager          GAME_VAR(CTextManager *, 0x00A32A3C)
#define g_libraryManager        ((void *)0x00A32D10)

/* System information filled in by CheckSystem (struct of 0x17 dwords at 0x7B8AD8) */
#define g_sysInfo               ((void *)0x007B8AD8)
#define g_sysInfo_osType        GAME_VAR(int, 0x007B8AD8)     /* 10 = Windows NT 4.0 */
#define g_sysInfo_hasMMX        GAME_VAR(char, 0x007B8AFC)
#define g_hasWinsock2           GAME_VAR(char, 0x007B8B30)

/* Add-on objects created by CGameStateHandler::Init */
#define g_pMissionCD            GAME_VAR(IExtraCD *, 0x007B8B4C) /* Extra1: Mission CD */
#define g_pAddOn                GAME_VAR(IExtraCD *, 0x007B8B50) /* Extra2: Add-On (Trojans) */
#define g_pMissionCD2           GAME_VAR(IExtraCD *, 0x007B8B54) /* Extra3: Mission CD 2 */
#define g_pMissionCD3           GAME_VAR(IExtraCD *, 0x007B8B58) /* Extra4: Mission CD 3 */

/* Settings (configuration variables and ReadSettings, config.cpp) */
#define g_cfgTextureQuality     GAME_VAR(int, 0x007B8B80)     /* GAMESETTINGS.TextureQuality */
#define g_cfgWindowHeight       GAME_VAR(int, 0x007B8CB0)
#define g_cfgLandscapeHw        GAME_VAR(int, 0x007B8D28)     /* GAMESETTINGS.LandscapeHardware */
#define g_cfgLanguage           GAME_VAR(int, 0x007B8D48)     /* 1 = German */
#define g_cfgFullscreen         GAME_VAR(int, 0x007B8D98)     /* "gfxfullscreen" */
#define g_cfgObjectHw           GAME_VAR(int, 0x007B8DB8)     /* GAMESETTINGS.ObjectHardware */
#define g_cfgPureSoftware       GAME_VAR(int, 0x007B8E08)     /* ADVGAMESETTINGS.PureSoftwareMode */
#define g_cfgForceBlit          GAME_VAR(int, 0x007B8D68)     /* ADVGAMESETTINGS.ForceBlit */
#define g_cfgWindowWidth        GAME_VAR(int, 0x007B8DC8)
#define g_cfgAILevel            GAME_VAR(int, 0x007B8DF8)     /* GAMESETTINGS.AILevel */
#define g_cfgPlayIntro          GAME_VAR(int, 0x007B8E28)     /* ADVGAMESETTINGS.ShowVideos */
#define g_cfgFiltering          GAME_VAR(int, 0x007B8E68)     /* GAMESETTINGS.Filtering */
#define g_cfgMusicOn            GAME_VAR(int, 0x007B8CC8)
#define g_cfgMusicVolume        GAME_VAR(int, 0x007B8E48)
#define g_cfgSound2On           GAME_VAR(int, 0x007B8C50)
#define g_cfgSound2Volume       GAME_VAR(int, 0x007B8CD8)
#define g_cfgGfxMode            GAME_VAR(int, 0x007B8D88)     /* GAMESETTINGS.Screenmode: resolution index */
#define g_cfgBorderScroll       GAME_VAR(int, 0x007B8E38)
#define g_cfgScrollStep         GAME_VAR(int, 0x007B8D78)

/* Objects reached through global pointers */
#define g_pFileSystem           GAME_VAR(CFileSystem *, 0x0065380C) /* -> object at 0x7B89B0 */
#define g_pDisplayInfo          GAME_VAR(void *, 0x00653B1C)  /* -> object at 0x7B89EC */
#define g_pRegistry             GAME_VAR(void *, 0x0065D728)  /* CRegistry, -> object at 0x7D20A0, vfunc 0 = KeyExists */
#define g_pObj_65D6D0           GAME_VAR(void *, 0x0065D6D0)

/* Game state machine (CGameStateHandler): std::list<GameState> of states still to come */
typedef CGameState *(CC_CDECL *GameStateFactory)(int param);
struct GameState { GameStateFactory factory; int param; };
struct StateNode { StateNode *next, *prev; GameState value; };
#define g_stateList             ((void *)0x007B93C8)          /* std::list<GameState> */
#define g_stateListHead         GAME_VAR(StateNode *, 0x007B93CC)
#define g_stateCount            GAME_VAR(int, 0x007B93D0)
#define g_pCurrentState         GAME_VAR(CGameState *, 0x007B93D4)
#define g_lastMouseTick         GAME_VAR(DWORD, 0x007B93D8)
#define g_stateListChanged      GAME_VAR(char, 0x007B93DC)
#define g_quitRequested         GAME_VAR(char, 0x007B93DD)
#define g_hStateModule          GAME_VAR(HMODULE, 0x007B93E0)
#define g_screenshotRequested   GAME_VAR(char, 0x007B93E4)
#define g_stateModuleAux        GAME_VAR(int, 0x007B93E8)
#define g_pSystemEventHandler   GAME_VAR(void *, 0x007B8EC8)  /* CGameStateEventHandle (IEvn_Handle) */
#define g_netValue_7B65F0       GAME_VAR(int, 0x007B65F0)
#define g_netTable_7B6618       ((int *)0x007B6618)           /* int[1000] */
#define g_pStartScreensGuiSet   GAME_VAR(void *, 0x007B875C)  /* "Menu\\GUISetStartscreens.dat" */

/* The settings of the game to be started (CGameSettings? object of 0x4C4 bytes) */
#define g_gameSettings          GAME_VAR(char *, 0x007B65C0)
#define GS_INT(off)             (*(int *)(g_gameSettings + (off)))
#define g_pGameSettings         ((CGameSettings *)g_gameSettings) /* gamesettings.cpp */

/* State factories of states that are still original (the state list stores these functions) */
#define STATE_MAIN_MENU         ((GameStateFactory)0x004D4A40) /* CStateMainMenu (rebuilt, the address is hooked) */
#define STATE_STARTUP           ((GameStateFactory)0x004DC8E0)
#define STATE_VIDEO             ((GameStateFactory)0x004DDE70) /* param = video index */
#define STATE_GAME              ((GameStateFactory)0x004C4850) /* CStateGame */
#define STATE_MESSAGE           ((GameStateFactory)0x004DC020) /* CStateMessageBox, param = text id */
#define STATE_MULTIPLAYER       ((GameStateFactory)0x004D3A10)
#define STATE_LOAD_GAME         ((GameStateFactory)0x004CB930)
#define STATE_TUTORIAL          ((GameStateFactory)0x004DD060)
#define STATE_CREDITS           ((GameStateFactory)0x004C3270)
#define STATE_MENU_MISSIONCD    ((GameStateFactory)0x004D9DB0)
#define STATE_MENU_ADDON        ((GameStateFactory)0x004BF450)
#define STATE_MENU_MISSIONCD2   ((GameStateFactory)0x004D77F0)
#define STATE_MENU_MISSIONCD3   ((GameStateFactory)0x004DF860)
#define STATE_NETGAME_LOBBY     ((GameStateFactory)0x004D1120)
#define STATE_NETGAME           ((GameStateFactory)0x004CD040)
#define STATE_CAMPAIGN_DARK     ((GameStateFactory)0x004C2DF0) /* CStateCampaignDark */
#define STATE_LOBBY_MAP_SETTINGS ((GameStateFactory)0x004D18F0) /* CStateLobbyMapSettings */
/* rebuilt states: their factories (hooked, so the original addresses can stay in the list) */
#define STATE_LOCAL_TYPE        ((GameStateFactory)0x004D4560) /* CStateLocalType */
#define STATE_CAMPAIGN_3X3      ((GameStateFactory)0x004C2A10) /* CStateCampaign3X3 */
#define STATE_BRIEFING          ((GameStateFactory)0x004C0EB0) /* CStateBriefing */
#define STATE_END_STATISTIC     ((GameStateFactory)0x004C3ED0) /* CStateEndStatistic */

/* S4_Main's vtable of IEventEngine (RTTI name ".?AVIEventEngine@@") */
#define VTBL_IEventEngine     ((void *)0x00604958)

/* Main screen menu table built by S4R_BuildMainScreen: [button row][add-on combination] */
struct MenuEntry { int command; int textId; uint8_t visible; uint8_t pad[3]; };
#define g_mainMenu              ((MenuEntry (*)[16])0x00A158A8) /* [12][16] */
#define g_mainMenuCombo         GAME_VAR(int, 0x00A161A8)     /* 1 MD1 | 2 AddOn | 4 MD2 | 8 MD3 */

/* main menu dialogs */
#define g_networkErrorText      ((MsvcString *)0x00A15890)   /* std::string shown by the error dialog (0x14) */
#define g_currentDialog         GAME_VAR(int, 0x007B774C)
#define g_setupFlags            GAME_VAR(uint8_t, 0x00A15880) /* bit 0: add-on content available */
#define g_lobbyScroll           GAME_VAR(int, 0x00A0A538)
#define g_lobbySessionCount     GAME_VAR(int, 0x007B75DC)
#define g_lobbySessions         GAME_VAR(char **, 0x007B75E4)
#define g_lobbyRows             ((const int (*)[5])0x005FD62C)  /* [8][5] control ids per session row */
#define g_menuRenderInit        GAME_VAR(uint8_t, 0x007B8754)  /* function-static guard of CStateMainMenu::Run */
#define g_menuLastRender        GAME_VAR(DWORD, 0x007B8758)

/* ===================================================================== */
/* Original functions that are still called (not rebuilt)                 */
/* ===================================================================== */
#define FUN_00582300_ShowVersionTxt         ((void (CC_CDECL *)(void))0x00582300)   /* uses C++ try/catch */
#define FUN_005824d0_ShowFatalError         ((void (CC_CDECL *)(const char *))0x005824D0)
#define FUN_004e2d70_CheckOS                ((bool (CC_CDECL *)(void))0x004E2D70)
#define FUN_004e2f80_CheckCPU               ((bool (CC_CDECL *)(void))0x004E2F80)
#define FUN_004e3080_CheckMemory            ((bool (CC_CDECL *)(void))0x004E3080)
#define FUN_004e2b90_TraceSystemInfo        ((void (CC_CDECL *)(void))0x004E2B90)
#define FUN_004e2b60_IsSupportedOS          ((bool (CC_CDECL *)(void))0x004E2B60)
#define FUN_0057e5d0_HasWinsock2            ((bool (CC_CDECL *)(void))0x0057E5D0)
#define FUN_004e30d0                        ((void (CC_CDECL *)(void))0x004E30D0)
#define FUN_0059cf60_LoadLibrary            ((void (CC_THISCALL *)(void *, const char *, int))0x0059CF60)
/* shutdown */
#define FUN_0059b3d0                        ((void *(CC_CDECL *)(void))0x0059B3D0)
#define FUN_0059b4c0                        ((void (CC_THISCALL *)(void *))0x0059B4C0)
#define FUN_004cb520                        ((void (CC_CDECL *)(void))0x004CB520)
#define FUN_0057e9a0                        ((void (CC_CDECL *)(void))0x0057E9A0)
/* CGameStateHandler */
#define FUN_004ed850_StateList_Erase        ((StateNode **(CC_THISCALL *)(void *, StateNode **, StateNode *, StateNode *))0x004ED850)
#define FUN_004be800_StateList_Insert       ((StateNode **(CC_THISCALL *)(void *, StateNode **, StateNode *, const GameState *))0x004BE800)
#define FUN_004bf960_StateList_PushBack     ((void (CC_THISCALL *)(void *, const GameState *))0x004BF960)
#define FUN_004c0230_GameState_Copy         ((void (CC_CDECL *)(GameState *, const GameState *))0x004C0230)
#define FUN_004e3f60_FileExists             ((bool (CC_CDECL *)(const char *))0x004E3F60)          /* via the game's file system */
#define FUN_004e4180_ExtraCD_LoadGuiSet     ((void (CC_THISCALL *)(IExtraCD *, const char *))0x004E4180)
#define FUN_00572480_GetScreenManager       ((void *(CC_CDECL *)(void))0x00572480)
#define FUN_005726b0_ScreenManager_Current  ((int (CC_THISCALL *)(void *))0x005726B0)
#define FUN_00572550_ScreenManager_Show     ((void (CC_THISCALL *)(void *, int, void *, int, int))0x00572550)
#define FUN_00404ea0_Archive_Read           ((bool (CC_THISCALL *)(void *, int, int, void *, int))0x00404EA0)
#define FUN_004e0660_SaveScreenshot         ((void (CC_CDECL *)(void))0x004E0660)
#define FUN_004e9060                        ((void (CC_CDECL *)(void))0x004E9060)
#define FUN_004eca70_InitRTCompiler         ((bool (CC_CDECL *)(void))0x004ECA70)
#define FUN_004e9f00_SystemHandler_ctor     ((void *(CC_THISCALL *)(void *))0x004E9F00)
#define FUN_004eb620                        ((bool (CC_CDECL *)(void))0x004EB620)
#define FUN_0057c6b0_NetGame_ctor           ((void *(CC_THISCALL *)(void *, int))0x0057C6B0)
#define FUN_0057c730_NetGame_Start          ((bool (CC_THISCALL *)(void *, int, int, int, const char *))0x0057C730)
#define FUN_0057d390                        ((void (CC_CDECL *)(int, int))0x0057D390)
/* menu helpers */
#define FUN_004d56c0_GetManualPath          ((MsvcString * (CC_CDECL *)(MsvcString *))0x004D56C0)  /* returns std::string */
#define FUN_004d5800_GetTipsPath            ((MsvcString * (CC_CDECL *)(MsvcString *))0x004D5800)
#define MainScreenErrorDialogProc           ((GuiDialogProc)0x0053EF70) /* dialog 0x14 */

/* configuration manager internals (config.cpp) */
#define VTBL_ConfigManagerBase  ((const void *)0x00604EAC)
#define VTBL_ConfigManager      ((const void *)0x00604EF0)
#define VTBL_StaticConfigVarInt ((const void *)0x005C6E78) /* CStaticConfigVarInt (CConfigVar<int>) */
#define VTBL_ConfigVarBase      ((const void *)0x00604F5C) /* base class during construction */
#define VTBL_ConfigVar          ((const void *)0x005C5A40) /* CConfigVar: set by the destructor */
#define g_pConfigManager        GAME_VAR(CConfigManager *, 0x00A32B6C)   /* singleton behind GetConfig / g_pConfig */
#define g_configMapNil          GAME_VAR(void *, 0x00779884)   /* shared nil node of std::map<...> (VC6 _Tree) */
#define g_configMapNilRefs      GAME_VAR(int, 0x00779880)
#define g_playerNameW           ((MsvcWString *)0x007B8D00)
#define g_aiNamesW              ((MsvcWString *)0x007B8BA8)    /* [9]: "(AI) " + AINAMES.Player1..9 */
#define g_aiNamesWEnd           ((MsvcWString *)0x007B8C38)
#define g_helpUrlEnglish        ((MsvcString *)0x007B8C38)
#define g_normUrlEnglish        ((MsvcString *)0x007B8B88)
#define g_helpUrlGerman         ((MsvcString *)0x007B8C98)
#define g_normUrlGerman         ((MsvcString *)0x007B8CF0)
#define g_manualUrl             ((MsvcString *)0x007B8E10)
#define g_tipsUrl               ((MsvcString *)0x007B8E50)
#define game_operator_plus      ((MsvcString * (CC_CDECL *)(MsvcString *, const char *, const MsvcString *))0x005B013C)

/* ===================================================================== */
/* Rebuilt functions                                                      */
/* ===================================================================== */
#define S4R_STATIC_PUSH_STATE

/* startup.cpp */
extern "C" void CC_CDECL S4R_Trace(const char *fmt, ...);                                    /* 0x4f69b0 */
bool  CC_FASTCALL S4R_GetFileVersion(const char *path, DWORD *pMS, DWORD *pLS);              /* 0x583710 */
bool  CC_CDECL    S4R_IsDirectory(const char *path);                                          /* 0x5836e0 */
void  CC_CDECL    S4R_FixupWorkingDirectory();                                                /* 0x583500 */
void  CC_CDECL    S4R_FormatModuleBuildDate(char *buf, int size, HMODULE module);             /* 0x583650 */
void  CC_CDECL    S4R_ReadSerialNumber();                                                     /* 0x583480 */
bool  CC_CDECL    S4R_ParseCommandLine(bool keepProgramName);                                 /* 0x583280 */
int   CC_CDECL    S4R_CountCommandLineArgs(const char *cmdLine);                              /* 0x5833c0 */
void  CC_CDECL    S4R_FreeCommandLine();                                                      /* 0x583440 */
bool  CC_CDECL    S4R_CheckSystem(bool traceInfo);                                            /* 0x4e2a70 */
void  CC_CDECL    S4R_ClearReadOnly(const char *dir, const char *pattern);                    /* 0x583090 */
void  CC_CDECL    S4R_ClearReadOnlyGfxFiles();                                                /* 0x583060 */
void  CC_CDECL    S4R_CreateEventEngine();                                                    /* 0x583170 */
int   CC_CDECL    S4R_GetSystemLanguage();                                                    /* 0x5825a0 */
bool  CC_CDECL    S4R_RegisterLibraries();                                                    /* 0x4ec100 */
CTextManager *CC_CDECL S4R_CreateTextManager(int language);                                   /* 0x4f5650 */
ATOM  CC_CDECL    S4R_RegisterWindowClass(HINSTANCE hInstance);                               /* 0x581c00 */
bool  CC_CDECL    S4R_RegisterConfigTables();                                                 /* 0x4ebd70 */
void  CC_CDECL    S4R_ApplyConfigOverrides();                                                 /* 0x4e8ff0 */

/* winmain.cpp */
int   CC_STDCALL  S4R_WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int nShow); /* 0x582800 */

/* gamestate.cpp: CGameStateHandler (static members; the original keeps its data in globals) */
class CGameStateHandler {
public:
    static bool CC_CDECL Init();                                         /* 0x4eadf0 */
    static void CC_CDECL Shutdown();                                     /* 0x4eb4c0 */
    static void CC_CDECL Cleanup();                                      /* 0x583250 */
    static bool CC_CDECL Tick();                                         /* 0x4eab90 */
    static void PushState(GameStateFactory factory, int param);          /* g_stateList.insert(end(), {factory, param}) */
    static void PushStateInlined(GameStateFactory factory, int param);   /* the same, as the compiler inlined it */
};

/* addons.cpp */
IExtraCD *CC_CDECL S4R_NewMissionCD();                                                        /* 0x4e3c70 */
IExtraCD *CC_CDECL S4R_NewAddOn();                                                            /* 0x4e3cf0 */
IExtraCD *CC_CDECL S4R_NewMissionCD2();                                                       /* 0x4e3d70 */
IExtraCD *CC_CDECL S4R_NewMissionCD3();                                                       /* 0x4e3df0 */
bool  CC_CDECL    S4R_AllFilesExist(const char *const *files);                                /* 0x4e4150 */
bool  CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key);                        /* 0x4f3020 */
bool  CC_CDECL    S4R_MapAddOnsAvailable(void *archive, void *header);                        /* 0x4e65f0 */
void  CC_THISCALL S4R_RandomizeRaces(void *self);                                             /* 0x4ce490 */

/* mainmenu.cpp */
void  CC_CDECL    S4R_BuildMainScreen();                                                      /* 0x53f1d0 */
bool  CC_CDECL    S4R_CreateGuiEngine(void *guiSet);                                          /* 0x4d6050 */
bool  S4R_CreateGuiEngineWith(void *guiSet, int dialog, GuiDialogProc proc);                  /* shared body */
void  S4R_LoadStartScreensGuiSet();                                                           /* shared by 0x4d59c0, 0x4c2030, 0x4c43e0 */

/* config.cpp */
CConfigManager *CC_CDECL S4R_GetConfig();                                                     /* 0x5994e0 */
void  CC_CDECL    S4R_LoadConfigFile(const char *name, const char *section);                  /* 0x4ebec0 */
void  CC_CDECL    S4R_LoadConfigFiles();                                                      /* 0x4ebf70 */
bool  CC_CDECL    S4R_CreateTextManagerFromConfig();                                          /* 0x4ec0d0 */
void  CC_CDECL    S4R_SaveGameSettings();                                                     /* 0x4bf870 */
void  CC_CDECL    S4R_ReadSettings();                                                         /* 0x4e8490 */
void  CC_CDECL    S4R_SetPlayerName(MsvcWString name);                                        /* 0x4e90a0 */
void  CC_CDECL    S4R_LoadAINames();                                                          /* 0x4e9220 */
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) void CC_CDECL S4R_ConfigVarInit_##n();
#include "configvars.inc"
#undef CONFIG_VAR

/* menustate.cpp */
void  CC_CDECL    S4R_OpenStartScreens();                                                     /* 0x4d59c0 */
void  S4R_OpenStartScreensWith(int dialog, GuiDialogProc proc);                               /* 0x4d59c0 and its copies */
bool  CC_CDECL    S4R_MainScreenDialogProc(int event, int ctrl, int param);                   /* 0x540420 */
void  CC_CDECL    S4R_InitGameSetupDialog();                                                  /* 0x53d8f0 */
void  CC_CDECL    S4R_UpdateLobbyList();                                                      /* 0x532e70 */

/* gamestate.cpp: send a menu command to the current state (CEvn_Event built like the game's inline code) */
void S4R_SendCommand(unsigned type, unsigned wParam = 0, unsigned lParam = 0);

/* singleplayer.cpp */
int   CC_CDECL    S4R_GetCampaignProgress(int campaign);                                      /* 0x4e9470 */
bool  CC_CDECL    S4R_LocalTypeDialogProc(int event, int ctrl, int param);                    /* 0x53cad0 */
void  CC_CDECL    S4R_InitLocalTypeDialog();                                                  /* 0x53ca30 */
bool  CC_CDECL    S4R_Campaign3X3DialogProc(int event, int ctrl, int param);                  /* 0x533de0 */
void  CC_CDECL    S4R_InitCampaign3X3Dialog();                                                /* 0x533bf0 */
bool  CC_CDECL    S4R_BriefingDialogProc(int event, int ctrl, int param);                     /* 0x534570 */
void  CC_CDECL    S4R_InitBriefingDialog();                                                   /* 0x534460 */
bool  CC_CDECL    S4R_EndStatisticDialogProc(int event, int ctrl, int param);                 /* 0x541980 */

/* logic.cpp: CLogic, the object at *0xA32A28 (its other members are original) */
class CLogic {
public:
    void Update();             /* 0x4b2860: the logic step of a tick */
    void SpreadLevels();       /* 0x4b2de0 */
    void UpdateCursor();       /* 0x4b2a20 */
    void UpdateAmbientSound(); /* 0x4b2d00 */
};
void CC_THISCALL S4R_CLogic_Update(CLogic *self);
void CC_THISCALL S4R_CLogic_SpreadLevels(CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateCursor(CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateAmbientSound(CLogic *self);
int CC_CDECL     S4R_NeighbourX(int x, int dir); /* 0x4b2980 */
int CC_CDECL     S4R_NeighbourY(int y, int dir); /* 0x4b29b0 */
int CC_CDECL     S4R_RandomDirection();          /* 0x4b29e0 */

/* savegame.cpp */
bool  CC_CDECL    S4R_WriteSave(const MsvcString *name); /* 0x4e5d10 */

/* gamerun.cpp */
bool  CC_CDECL    S4R_GameRun_Run();                                                          /* 0x4e5030: one game tick */
void  CC_CDECL    S4R_UpdateCamera();                     /* 0x4e4bd0 */
bool  CC_CDECL    S4R_CheckPlayTimeReminder();            /* 0x4caf90 */
void  CC_THISCALL S4R_EcoSectors_Update(char *self);      /* 0x49fee0 */
void  CC_CDECL    S4R_UpdatePlayerColors();               /* 0x4f0bc0 */
void  CC_THISCALL S4R_Statistic_Update(char *self);       /* 0x4ba120 */
void  CC_THISCALL S4R_Statistic_UpdateLand(char *self);   /* 0x4ba0b0 */
void  CC_THISCALL S4R_Statistic_UpdateValues(char *self); /* 0x4ba070 */
void  CC_THISCALL S4R_Statistic_UpdatePlayers(char *self); /* 0x4ba040 */

/* ingame.cpp */
bool  CC_CDECL    S4R_ExtrasDialogProc(int event, int ctrl, int param);                       /* 0x56f1d0 */
bool  CC_CDECL    S4R_QuitDialogProc(int event, int ctrl, int param);                         /* 0x564390 */
void  CC_CDECL    S4R_InitQuitDialog();                                                       /* 0x564360 */

/* sound.cpp: CSoundManager (SoundManager.cpp of the original), the object at g_pMusic: music playlists,
   sound effects from snd\0.snd, speech files and the ambient sounds of the map; all through ISoundEngine */
struct SoundSample {    /* an entry of snd\0.snd: type 1 = WAV data */
    int      type;
    unsigned size;
    uint8_t  data[1];
};
class CSoundManager {   /* 0x1D8 bytes */
public:
    CSoundManager();                                               /* 0x4f3380 */
    ~CSoundManager();                                              /* 0x4f3410 */
    bool     OpenSoundFiles();                                     /* 0x4f4690 */
    int      CalcVolume(int a, int b, int c);                      /* 0x4f35b0 */
    void     CalcPosition(int x, int y, int *volume, int *pan);    /* 0x4f4b20 */
    unsigned PlaySoundFX(unsigned id, int volume, int pan, int a, int loop); /* 0x4f3680 */
    unsigned PlaySoundFXAt(unsigned id, int x, int y, int loop);   /* 0x4f35f0 */
    unsigned PlayGuiSound(unsigned id);                            /* 0x4f3640 */
    unsigned PlaySpeech(const char *file, int volume, int a);      /* 0x4f37a0 */
    void     SetMusicVolume(int v);                                /* 0x4f37d0 */
    void     SetSoundVolume(int v);                                /* 0x4f3840 */
    unsigned PlayMusic(int race, int start, const char *dir);      /* 0x4f43d0 */
    unsigned PlayMusicDir(const char *dir);                        /* 0x4f38b0 */
    void     StopMusic();                                          /* 0x4f4450 */
    void     StopSounds();                                         /* 0x4f4470 */
    void     StopSample(unsigned h);                               /* 0x4f44d0 */
    bool     IsRunning(unsigned h);                                /* 0x4f4b00 */
    unsigned ChangePlaylist(int list);                             /* 0x4f44f0 */
    void     Update();                                             /* 0x4f4c60: ambient sounds, once per game tick */
    bool     LoadDirPlaylist(const char *dir);                     /* 0x4f38d0 */
    bool     LoadPlaylists(int race, const char *dir);             /* 0x4f3c10 */
    bool     LoadRacePlaylists(int race, const char *dir);         /* 0x4f3c80 */

    int           m_pan;            /* +0x00: pan of GUI sounds (0x40 = centre) */
    int           m_musicLevel;     /* +0x04: music volume as given to the engine, 0..127 */
    int           m_soundLevel;     /* +0x08: sound volume as given to the engine, 0..127 */
    int           m_race;           /* +0x0C: playlists loaded for: race 0..5, -1 a folder, -2 none */
    int           m_musicVolume;    /* +0x10: 0..100 */
    int           m_soundVolume;    /* +0x14: 0..100 */
    int           m_masterVolume;   /* +0x18: 100 */
    SoundSample **m_samples;        /* +0x1C: per sample, inside m_sndData */
    int          *m_sampleVolumes;  /* +0x20: [SOUND_VOLUMES], indexed by sample but read by sound id */
    unsigned      m_sampleCount;    /* +0x24 */
    float         m_levels[101];    /* +0x28: i / 100, not read by the sound manager */
    MsvcString    m_str;            /* +0x1BC: never assigned */
    uint32_t     *m_silData;        /* +0x1CC: snd\0.sil: 0x14-byte header, then the offset of each sample */
    CFileEx      *m_sndFile;        /* +0x1D0: snd\0.snd, kept open */
    uint8_t      *m_sndData;        /* +0x1D4: its data */
};
static_assert(sizeof(CSoundManager) == 0x1D8, "CSoundManager");

/* CGfxManager (gfxmanager.cpp, GfxManager.cpp of the original; the object at g_pGfxManager): the graphics
 * files Gfx\<n>.* of the game and the GUI. File n consists of the images (.gfx, memory-mapped), four index
 * lists read into memory - .gil (image offsets), .dil (direction -> first image), .jil (job -> first
 * direction), .sil (settler/sequence -> first job) - a palette (.p2x/.pax, mapped) and the palette offset
 * of each image (.pil/.pi2). An index list is a 0x14-byte header and one dword per entry; on loading the
 * entries are turned from file offsets into pointers into the next level. */
#define GFX_FILES 42
struct GfxMapped {              /* a memory-mapped file */
    uint8_t  *data;             /* +0 */
    uint8_t   mapped;           /* +4: data is the CFileEx's mapping (else a heap block) */
    uint8_t   pad[3];
    CFileEx  *file;             /* +8 */
    unsigned  size;             /* +0xC */
};
struct GfxIndexList {           /* an index list read into memory */
    uintptr_t *data;            /* data[5 + i]: entry i */
    unsigned   count;
};
class CGfxManager {             /* 0xCA8 bytes, vtable 0x604B0C (two GUI image getters) */
public:
    const void  *vptr;                      /* +0x000 */
    GfxMapped    palette[GFX_FILES];        /* +0x004 */
    uintptr_t   *paletteIndex[GFX_FILES];   /* +0x2A4: .pil / .pi2, entries relative to the palette */
    GfxIndexList gil[GFX_FILES];            /* +0x34C: -> pointers into gfx[n].data */
    GfxIndexList dil[GFX_FILES];            /* +0x49C: -> pointers into gil[n].data */
    GfxIndexList jil[GFX_FILES];            /* +0x5EC: -> pointers into dil[n].data */
    GfxIndexList sil[GFX_FILES];            /* +0x73C: offsets into jil[n].data */
    GfxMapped    gfx[GFX_FILES];            /* +0x88C */
    uint32_t     unusedB2C[GFX_FILES];      /* +0xB2C: cleared by the constructor, not used */
    uint32_t     unusedBD4[GFX_FILES];      /* +0xBD4: not used */
    MsvcString   m_path;                    /* +0xC7C: "Gfx" */
    uint8_t      m_highColor;               /* +0xC8C: 6xx files (else 5xx) */
    uint8_t      m_landscapeHigh;           /* +0xC8D: .gh5/.gh6 landscape textures (else .gl5/.gl6) */
    uint8_t      pad8e[2];
    int          m_guiFile;                 /* +0xC90: the file loaded as GUI images (type 9), -1: none */
    MsvcString   m_error;                   /* +0xC94: text of the last error message box */
    uint8_t      m_addOn;                   /* +0xCA4 */
    uint8_t      m_missionCD;               /* +0xCA5 */
    uint8_t      m_altLandscape;            /* +0xCA6: landscape file 0x29 instead of 2 */
    uint8_t      padca7;

    CGfxManager(bool highColor, bool addOn, bool missionCD);
    ~CGfxManager();
    bool     Init();
    bool     EnableGfxFile(int file, int type, bool mapped, int version);
    bool     DisableGfxFile(int file);
    void     SetAltLandscape(bool on) { m_altLandscape = on; }
    unsigned GetJobFrameCount(unsigned file, unsigned job, int dir);
    bool     PutAccessoryIcons();
    bool     PutLandscapeObjects();
    bool     LoadGfx(int file, bool mapped, int version);
    bool     LoadGil(int file, int version);
    bool     LoadDil(int file, int version);
    bool     LoadJil(int file, int version);
    bool     LoadSil(int file, int version);
    bool     LoadPalette(int file, int version, bool gui);
    bool     LoadPaletteIndex(int file, int version, bool gui);
    uint8_t *LoadFile(MsvcString name, unsigned *size, int version);
    CFileEx *MapFile(MsvcString name, int version);
    void     ShowError(MsvcString text);
};
static_assert(sizeof(CGfxManager) == 0xCA8, "CGfxManager");

/* The settings of the game to start or being played (gamesettings.cpp, CGameType.cpp of the original; the
 * object at g_gameSettings). Offsets in the comments; most other code still reads it through GS_INT. */
class CGameSettings {           /* 0x4C4 bytes */
public:
    MsvcWString m_name;                 /* +0x000 */
    MsvcString  m_mapFile;              /* +0x010: the map or savegame file */
    int         m_mapSize;              /* +0x020 */
    int         m_mapData24;            /* +0x024: MA_GetMapData, 1 for a savegame */
    int         m_mapData28;            /* +0x028 */
    int         m_arg2c;                /* +0x02c */
    int         m_teamCount;            /* +0x030 */
    int         m_teamSize[9];          /* +0x034 */
    int         m_058;                  /* +0x058 */
    int         m_playerType[9];        /* +0x05c: 1 human, 2 / 3 computer */
    int         m_team[9];              /* +0x080 */
    int         m_address[9];           /* +0x0a4: network address */
    int         m_0c8[9];               /* +0x0c8 */
    int         m_0ec[9];               /* +0x0ec */
    int         m_110[9];               /* +0x110 */
    int         m_slot[9];              /* +0x134 */
    int         m_158[9];               /* +0x158 */
    int         m_race[9];              /* +0x17c */
    uint8_t     m_1a0[9];               /* +0x1a0 */
    uint8_t     pad1a9[3];
    int         m_1ac[9];               /* +0x1ac */
    int         m_1d0[9];               /* +0x1d0 */
    int         m_1f4[9];               /* +0x1f4 */
    uint8_t     m_218, pad219[3];       /* +0x218 */
    int         m_21c[9];               /* +0x21c */
    uint8_t     m_isComputerSlot[9];    /* +0x240: a computer player of the map */
    uint8_t     m_249, pad24a[2];       /* +0x249 */
    int         m_mapId;                /* +0x24c: MA_OpenMapFile */
    int         m_mapChecksum;          /* +0x250 */
    int         m_254;                  /* +0x254 */
    int         m_258[9];               /* +0x258 */
    int         m_27c;                  /* +0x27c */
    MsvcString  m_280;                  /* +0x280 */
    int         m_gameMode;             /* +0x290: 3 campaign */
    uint8_t     m_294, pad295[3];       /* +0x294 */
    int         m_298;                  /* +0x298 */
    MsvcString  m_29c;                  /* +0x29c */
    uint8_t     m_2ac, pad2ad[3];       /* +0x2ac: with a human player */
    int         m_2b0;                  /* +0x2b0 */
    int         m_campaign;             /* +0x2b4 */
    int         m_mission;              /* +0x2b8: 0-based */
    uint8_t     m_2bc, pad2bd[3];       /* +0x2bc */
    int         m_2c0;                  /* +0x2c0 */
    MsvcString  m_playerText;           /* +0x2c4: the second text of the last player of the map */
    int         m_2d4;                  /* +0x2d4 */
    uint16_t    m_2d8;                  /* +0x2d8 */
    uint8_t     m_2da, pad2db;          /* +0x2da */
    MsvcString  m_2dc;                  /* +0x2dc */
    MsvcString  m_2ec;                  /* +0x2ec */
    uint16_t    m_2fc, pad2fe;          /* +0x2fc */
    int         m_playerCount;          /* +0x300 */
    int         m_mapFileSize;          /* +0x304 */
    uint8_t     m_308, m_309, pad30a[2];/* +0x308 */
    int         m_30c;                  /* +0x30c */
    uint8_t     m_310, m_311, m_312, m_313, m_314, m_315, m_316, m_317, m_318, pad319[3]; /* +0x310 */
    int         m_setupCount;           /* +0x31c */
    MsvcString  m_briefingText;         /* +0x320 */
    MsvcString  m_tipsText;             /* +0x330 */
    MsvcString  m_title;                /* +0x340 */
    MsvcString  m_subtitle;             /* +0x350 */
    uint8_t     m_editorMap;            /* +0x360 */
    uint8_t     m_campaignMap;          /* +0x361 */
    uint8_t     m_362[9];               /* +0x362: a free slot of the map */
    uint8_t     m_36b[9];               /* +0x36b: random race */
    uint16_t   *m_preview;              /* +0x374: preview image (16 bit) */
    int         m_previewW, m_previewH; /* +0x378 */
    MsvcWString m_playerName[9];        /* +0x380 */
    MsvcWString m_playerName2[9];       /* +0x410 */
    int         m_4a0;                  /* +0x4a0 */
    uint8_t     m_4a4, m_4a5, m_4a6, m_4a7; /* +0x4a4 */
    int         m_4a8;                  /* +0x4a8 */
    uint8_t     m_4ac, m_4ad, m_4ae, m_4af, m_4b0, m_4b1, pad4b2[2]; /* +0x4ac */
    int         m_checksum1;            /* +0x4b4 */
    int         m_checksum2;            /* +0x4b8 */
    int         m_4bc, m_4c0;           /* +0x4bc */

    CGameSettings();
    ~CGameSettings();
    void        Reset();
    bool        LoadMap(MsvcString name, int human, int arg2c, int preview, int checksums, int setup, int aiType,
                        int mode, int twoPlayers, int notTwo);
    bool        CheckMap(const MsvcString &name, int checksum);
    int         CountHumans() const;
    MsvcString *GetMapTitle(MsvcString *out) const;
    void        SetPlayerName2(int player, const MsvcWString &name);
};
static_assert(sizeof(CGameSettings) == 0x4C4, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_playerCount) == 0x300, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_briefingText) == 0x320, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_playerName) == 0x380, "CGameSettings");
static_assert(__builtin_offsetof(CGameSettings, m_4a0) == 0x4A0, "CGameSettings");
/* render.cpp */
bool  CC_CDECL    S4R_InitGfxEngine();                                                        /* 0x4ec130 */
bool  CC_CDECL    S4R_SetupRenderConfig(bool rebuild, bool allowGuiMode);                     /* 0x4ec270 */
bool  CC_CDECL    S4R_InitGfxManager();                                                       /* 0x4ec900 */
bool  CC_CDECL    S4R_CheckGfxMode(int mode);                                                 /* 0x4ecbc0 */
bool  CC_CDECL    S4R_SetGuiGfxMode(int mode);                                                /* 0x4ecc90 */
void  CC_CDECL    S4R_SetWindowStyles();                                                      /* 0x4ed2b0 */
SGfxObjectInfo *CC_FASTCALL S4R_GfxObjectInfo(unsigned id, int unused);                       /* 0x476d00 */
SGfxColor      *CC_FASTCALL S4R_GfxMiniMapColor(unsigned cell);                               /* 0x402dd0 */
void            CC_FASTCALL S4R_GfxIconSelect(int list);                                      /* 0x402f20 */
uint8_t         CC_FASTCALL S4R_GfxIconGet(unsigned key);                                     /* 0x402f30 */
int             CC_FASTCALL S4R_GfxOwnerId(int cell);                                         /* 0x402f90 */
bool  CC_CDECL    S4R_InitSoundEngine();                                                      /* 0x4ec7b0 */
bool  CC_CDECL    S4R_InitSoundManager();                                                     /* 0x4ecb50 */
void  CC_CDECL    S4R_GuiSound(int which);                                                    /* 0x5723d0: 0 hover off, 1 hover on, 2 click, ... */
CSoundManager *CC_THISCALL S4R_CSoundManager_ctor(CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_dtor(CSoundManager *self);
bool     CC_THISCALL S4R_CSoundManager_OpenSoundFiles(CSoundManager *self);
int      CC_THISCALL S4R_CSoundManager_CalcVolume(CSoundManager *self, int a, int b, int c);
void     CC_THISCALL S4R_CSoundManager_CalcPosition(CSoundManager *self, int x, int y, int *volume, int *pan);
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFX(CSoundManager *self, unsigned id, int volume, int pan, int a, int loop);
unsigned CC_THISCALL S4R_CSoundManager_PlaySoundFXAt(CSoundManager *self, unsigned id, int x, int y, int loop);
unsigned CC_THISCALL S4R_CSoundManager_PlayGuiSound(CSoundManager *self, unsigned id);
unsigned CC_THISCALL S4R_CSoundManager_PlaySpeech(CSoundManager *self, const char *file, int volume, int a);
void     CC_THISCALL S4R_CSoundManager_SetMusicVolume(CSoundManager *self, int v);
void     CC_THISCALL S4R_CSoundManager_SetSoundVolume(CSoundManager *self, int v);
unsigned CC_THISCALL S4R_CSoundManager_PlayMusic(CSoundManager *self, int race, int start, const char *dir);
unsigned CC_THISCALL S4R_CSoundManager_PlayMusicDir(CSoundManager *self, const char *dir);
void     CC_THISCALL S4R_CSoundManager_StopMusic(CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_StopSounds(CSoundManager *self);
void     CC_THISCALL S4R_CSoundManager_StopSample(CSoundManager *self, unsigned h);
bool     CC_THISCALL S4R_CSoundManager_IsRunning(CSoundManager *self, unsigned h);
unsigned CC_THISCALL S4R_CSoundManager_ChangePlaylist(CSoundManager *self, int list);
void     CC_THISCALL S4R_CSoundManager_Update(CSoundManager *self);
bool     CC_THISCALL S4R_CSoundManager_LoadDirPlaylist(CSoundManager *self, const char *dir);
bool     CC_THISCALL S4R_CSoundManager_LoadPlaylists(CSoundManager *self, int race, const char *dir);
bool     CC_THISCALL S4R_CSoundManager_LoadRacePlaylists(CSoundManager *self, int race, const char *dir);
/* gamesettings.cpp */
extern "C" {
bool        CC_CDECL S4R_ShowHtml(MsvcString file, MsvcString params);                        /* 0x4ed430 */
MsvcString *CC_CDECL S4R_FileTitle(MsvcString *out, const MsvcString *path);                  /* 0x4efdf0 */
CGameSettings *CC_THISCALL S4R_CGameSettings_ctor(CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_dtor(CGameSettings *self);
void        CC_THISCALL S4R_CGameSettings_Reset(CGameSettings *self);
bool        CC_THISCALL S4R_CGameSettings_CheckMap(CGameSettings *self, const MsvcString *name, int checksum);
bool        CC_THISCALL S4R_CGameSettings_LoadMap(CGameSettings *self, MsvcString name, int human, int arg2c, int preview,
                                                  int checksums, int setup, int aiType, int mode, int twoPlayers, int notTwo);
int         CC_THISCALL S4R_CGameSettings_CountHumans(CGameSettings *self);
MsvcString *CC_THISCALL S4R_CGameSettings_GetMapTitle(CGameSettings *self, MsvcString *out);
void        CC_THISCALL S4R_CGameSettings_SetPlayerName2(CGameSettings *self, int player, const MsvcWString *name);
}

/* gfxmanager.cpp (hook targets; CGfxManager's members are declared with the class) */
void *CC_STDCALL S4R_GfxReload(int what, bool high, bool software);                           /* 0x587be0 */
extern "C" {
struct GfxImage;
CGfxManager *CC_THISCALL S4R_CGfxManager_ctor(CGfxManager *self, bool highColor, bool addOn, bool missionCD);
void     CC_THISCALL S4R_CGfxManager_dtor(CGfxManager *self);
bool     CC_THISCALL S4R_CGfxManager_Init(CGfxManager *self);
void     CC_THISCALL S4R_CGfxManager_SetAltLandscape(CGfxManager *self, bool on);
bool     CC_THISCALL S4R_CGfxManager_EnableGfxFile(CGfxManager *self, int file, int type, bool mapped, int version);
bool     CC_THISCALL S4R_CGfxManager_DisableGfxFile(CGfxManager *self, int file);
bool     CC_THISCALL S4R_CGfxManager_LoadGfx(CGfxManager *self, int file, bool mapped, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadGil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadDil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadJil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadSil(CGfxManager *self, int file, int version);
bool     CC_THISCALL S4R_CGfxManager_LoadPalette(CGfxManager *self, int file, int version, bool gui);
bool     CC_THISCALL S4R_CGfxManager_LoadPaletteIndex(CGfxManager *self, int file, int version, bool gui);
uint8_t *CC_THISCALL S4R_CGfxManager_LoadFile(CGfxManager *self, MsvcString name, unsigned *size, int version);
CFileEx *CC_THISCALL S4R_CGfxManager_MapFile(CGfxManager *self, MsvcString name, int version);
void     CC_THISCALL S4R_CGfxManager_ShowError(CGfxManager *self, MsvcString text);
bool     CC_THISCALL S4R_CGfxManager_PutAccessoryIcons(CGfxManager *self);
bool     CC_THISCALL S4R_CGfxManager_PutLandscapeObjects(CGfxManager *self);
unsigned CC_THISCALL S4R_CGfxManager_GetJobFrameCount(CGfxManager *self, unsigned file, unsigned job, int dir);
bool     CC_THISCALL S4R_CGfxManager_GetJobRange(CGfxManager *self, unsigned file, int job, int *first, int *last);
MsvcString *CC_CDECL S4R_GfxConcat(MsvcString *out, const MsvcString *a, const char *b);
void     CC_THISCALL S4R_GfxGetGuiImage(CGfxManager *self, uintptr_t *out, unsigned idx);
void     CC_THISCALL S4R_GfxGetGuiImage2(CGfxManager *self, uintptr_t *out, int idx, int unused);
unsigned CC_THISCALL S4R_GfxSettlerFrames(CGfxManager *self, int race, unsigned job, int dir);
void     CC_THISCALL S4R_GfxGetSettlerImage(CGfxManager *self, uintptr_t *out, int race, unsigned job, unsigned frame, int dir);
void     CC_THISCALL S4R_GfxGetSettlerImage2(CGfxManager *self, uintptr_t *out, int race, unsigned job, int frame, int dir);
unsigned CC_THISCALL S4R_GfxSettlerFirstJob(CGfxManager *self, int race, int seq);
unsigned CC_THISCALL S4R_GfxSeqJob5(CGfxManager *self, int n);
unsigned CC_THISCALL S4R_GfxSeqJob8(CGfxManager *self, int n);
unsigned CC_THISCALL S4R_GfxSeqJob30(CGfxManager *self, int a, int n);
int      CC_THISCALL S4R_GfxBuildingJobFirst(CGfxManager *self, int a, int n);
unsigned CC_THISCALL S4R_GfxObjectFrames(CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxFrames3(CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxFrames30(CGfxManager *self, int a, unsigned job);
unsigned CC_THISCALL S4R_GfxAnimalFrames(CGfxManager *self, unsigned job);
unsigned CC_THISCALL S4R_GfxBuildingFrames(CGfxManager *self, int a, unsigned job);
void     CC_THISCALL S4R_GfxGetBuildingImage(CGfxManager *self, uintptr_t *out, int b, unsigned job, unsigned flags, unsigned *pairs);
void     CC_THISCALL S4R_GfxGetObjectImage(CGfxManager *self, GfxImage *out, unsigned job, unsigned frame, int dir);
void     CC_THISCALL S4R_GfxGetObjectImage3(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetObjectImage3b(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetImage30(CGfxManager *self, uintptr_t *out, int a, unsigned job, int dir, unsigned frame, unsigned job2, int frame2);
void     CC_THISCALL S4R_GfxGetAnimalImage(CGfxManager *self, uintptr_t *out, unsigned job, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetIconImage(CGfxManager *self, uintptr_t *out, unsigned n);
unsigned CC_THISCALL S4R_GfxResourceFrames(CGfxManager *self, unsigned id);
void     CC_THISCALL S4R_GfxGetResourceImage(CGfxManager *self, uintptr_t *out, unsigned id, int dir, unsigned frame);
void     CC_THISCALL S4R_GfxGetImageRect(CGfxManager *self, int *out, int kind, int a, unsigned b);
}

/* diagnostics of the rebuild itself */
void S4R_Log(const char *fmt, ...);

#endif
