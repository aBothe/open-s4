/* engine/IGuiEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IGUIENGINE_HPP
#define S4R_IGUIENGINE_HPP

#include "msvc6.h"
#include "engine/Rectangle.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/guiengine/EditFlags.hpp"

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

namespace engine {
class IGuiEngine {
public:
    /* g_pGuiEngine (0xA32A0C): the pointer variable of the GUI engine object (reference: the game assigns it) */
    static IGuiEngine *&Current() { return GAME_VAR(IGuiEngine *, EXE_ADDRESS(0x00A32A0C)); }
    /* the empty text "" of the game's data (0x6829C4): the text of controls without text, and a null-like string argument */
    static const char *EmptyText() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x006829C4)); }
    /* 0x4D70A0 and 0x4DF110 (stdcall, one argument: the GUI set; ret 4; returns al): creates the global engine (Current()) with the
     * dialog procedure `proc` and resizes it to the main window; false when the engine exists already or the version is wrong. */
    static bool CreateCurrent(void *guiSet, GuiDialogProc proc);
    bool Init(IGfxEngine *gfx, void *gfxManager, void *guiSet, int dialog, GuiDialogProc proc, int language)
    {
        return ((bool (CC_STDCALL *)(IGuiEngine *, IGfxEngine *, void *, void *, int, GuiDialogProc, int))IAT_PTR(EXE_ADDRESS(0x005C12A8)))(
            this, gfx, gfxManager, guiSet, dialog, proc, language);
    }
    void Resize(int x, int y, int w, int h) { ((void (CC_STDCALL *)(IGuiEngine *, int, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C12BC)))(this, x, y, w, h); }
    bool RenderGui() { return ((bool (CC_STDCALL *)(IGuiEngine *))IAT_PTR(EXE_ADDRESS(0x005C12A0)))(this); }
    bool OpenDialog(int dialog, GuiDialogProc proc) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, GuiDialogProc))IAT_PTR(EXE_ADDRESS(0x005C12AC)))(this, dialog, proc); }
    bool CloseDialog(int dialog) { return ((bool (CC_STDCALL *)(IGuiEngine *, int))IAT_PTR(EXE_ADDRESS(0x005C12B4)))(this, dialog); }
    void EnableTooltipsExt(bool enable) { ((void (CC_STDCALL *)(IGuiEngine *, bool))IAT_PTR(EXE_ADDRESS(0x005C1258)))(this, enable); }
    int  GetWrapPosition(int dialog, int ctrl) { return ((int (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C126C)))(this, dialog, ctrl); } /* chars of the control's text that fit, 0: all */
    bool SetText(int dialog, int ctrl, const char *text) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, const char *))IAT_PTR(EXE_ADDRESS(0x005C127C)))(this, dialog, ctrl, text); }
    bool SetControlVisibility(int dialog, int ctrl, bool visible) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(EXE_ADDRESS(0x005C124C)))(this, dialog, ctrl, visible); }
    bool SetFontTemplate(int dialog, int ctrl, int font) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1248)))(this, dialog, ctrl, font); }
    bool SetImages(int dialog, int ctrl, int image, int image2) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1294)))(this, dialog, ctrl, image, image2); }
    bool SetSliderPosition(int dialog, int ctrl, int value) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1288)))(this, dialog, ctrl, value); }
    bool SetTooltipID(int dialog, int ctrl, int text, int text2) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C128C)))(this, dialog, ctrl, text, text2); }
    bool EnableControl(int dialog, int ctrl, bool enable) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(EXE_ADDRESS(0x005C1298)))(this, dialog, ctrl, enable); }
    bool SelectControl(int dialog, int ctrl, bool select) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(EXE_ADDRESS(0x005C12B8)))(this, dialog, ctrl, select); }
    bool ResetRadioGroup(int dialog, int ctrl) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1290)))(this, dialog, ctrl); }
    bool SetEditProperties(int dialog, int ctrl, uint8_t maxLen, guiengine::EditFlags flags) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, uint8_t, guiengine::EditFlags))IAT_PTR(EXE_ADDRESS(0x005C1278)))(this, dialog, ctrl, maxLen, flags); }
    bool SetTooltip(const char *text) { return ((bool (CC_STDCALL *)(IGuiEngine *, const char *))IAT_PTR(EXE_ADDRESS(0x005C1284)))(this, text); }
    bool SetTooltipExt(const char *text) { return ((bool (CC_STDCALL *)(IGuiEngine *, const char *))IAT_PTR(EXE_ADDRESS(0x005C1280)))(this, text); }
    bool SetUserLogoImage(int dialog, int ctrl, int image) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1268)))(this, dialog, ctrl, image); }
    void EnableEventInput(bool enable) { ((void (CC_STDCALL *)(IGuiEngine *, bool))IAT_PTR(EXE_ADDRESS(0x005C12A4)))(this, enable); }
    const char *GetText(int dialog, int ctrl) { return ((const char *(CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1274)))(this, dialog, ctrl); }
    bool EraseOwnerImage(int dialog, int ctrl) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1254)))(this, dialog, ctrl); }
    /* SGuiRect &rect, unsigned short *&pixels, unsigned &pitch */
    bool LockOwnerImage(int dialog, int ctrl, void *rect, uint16_t **pixels, unsigned *pitch)
    {
        return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, void *, uint16_t **, unsigned *))IAT_PTR(EXE_ADDRESS(0x005C1244)))(
            this, dialog, ctrl, rect, pixels, pitch);
    }
    bool UnlockOwnerImage(int dialog, int ctrl) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1240)))(this, dialog, ctrl); }
    bool MoveDialog(int dialog, int x, int y) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, int, int))IAT_PTR(EXE_ADDRESS(0x005C1270)))(this, dialog, x, y); }
    bool GetDialogRect(int dialog, Rectangle *rectangle) { return ((bool (CC_STDCALL *)(IGuiEngine *, int, Rectangle *))IAT_PTR(EXE_ADDRESS(0x005C1260)))(this, dialog, rectangle); }
    void SetDlgToIgnore(int dialog, bool ignore) { ((void (CC_STDCALL *)(IGuiEngine *, int, bool))IAT_PTR(EXE_ADDRESS(0x005C12B0)))(this, dialog, ignore); }
    int32_t GetSliderPosition(int dialog, int ctrl) { return ((int32_t(CC_STDCALL *)(IGuiEngine *, int, int))IAT_PTR(EXE_ADDRESS(0x005C1264)))(this, dialog, ctrl); }
    /* the control status callback (the game passes nullptr to clear it) */
    void SetCtrlStatusCallback(void *callback) { ((void (CC_STDCALL *)(IGuiEngine *, void *))IAT_PTR(EXE_ADDRESS(0x005C12C0)))(this, callback); }
};
}
/* hook thunks of IGuiEngine::CreateCurrent (0x4D70A0 with the procedure 0x543DB0, 0x4DF110 with the procedure 0x549870) */
bool CC_STDCALL S4R_IGuiEngine_CreateCurrentWithDialogProc543DB0(void *guiSet);
bool CC_STDCALL S4R_IGuiEngine_CreateCurrentWithDialogProc549870(void *guiSet);

#define GetGuiInterfaceVersion ((unsigned (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x005C129C)))
#define IGuiEngine_ctor        ((engine::IGuiEngine * (CC_THISCALL *)(void *))IAT_PTR(EXE_ADDRESS(0x005C123C)))
#define IGuiEngine_dtor        ((void (CC_THISCALL *)(engine::IGuiEngine *))IAT_PTR(EXE_ADDRESS(0x005C1250)))
#define GuiEngine2_EventProc   IAT_PTR(EXE_ADDRESS(0x005C125C)) /* bool __stdcall (SEventStruct&) */

#endif
