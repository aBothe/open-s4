/* engine/IGuiEngine.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "msvc6.h"
#include "engine/Rectangle.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/guiengine/EditFlags.hpp"
#include "engine/GuiDialog.hpp"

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
namespace guiengine {
struct GuiExtraFigure;
}
class IGuiEngine {
public:
    /* g_pGuiEngine (0xA32A0C): the pointer variable of the GUI engine object (reference: the game assigns it) */
    static IGuiEngine * &Current() { static IGuiEngine *value{}; return value; } /* 0xA32A0C */
    /* the empty text "" of the game's data (0x6829C4): the text of controls without text, and a null-like string argument */
    static const char *EmptyText() { return ""; }
    /* 0x4D70A0 and 0x4DF110 (stdcall, one argument: the GUI set; ret 4; returns al): creates the global engine (Current()) with the
     * dialog procedure `proc` and resizes it to the main window; false when the engine exists already or the version is wrong. */
    static bool CreateCurrent(void *guiSet, GuiDialogProc proc);
    /* GetGuiInterfaceVersion (0x18807840): 0x78 */
    static uint32_t InterfaceVersion();
    /* ??0IGuiEngine (0x18807220) on a block of one byte, and ??1IGuiEngine (0x18807270) */
    static IGuiEngine *Construct(void *block);
    void Destruct();
    /* GuiEngine2_EventProc (0x18804B60; bool __stdcall (SEventStruct&)) for the event engine */
    static void *EventProcedure();
    bool Init(IGfxEngine *gfx, void *gfxManager, void *guiSet, GuiDialog dialog, GuiDialogProc proc, int language);
    void Resize(int x, int y, int w, int h);
    bool RenderGui();
    bool OpenDialog(GuiDialog dialog, GuiDialogProc proc);
    bool CloseDialog(GuiDialog dialog);
    void EnableTooltipsExt(bool enable);
    int GetWrapPosition(GuiDialog dialog, int ctrl); /* chars of the control's text that fit, 0: all */
    bool SetText(GuiDialog dialog, int ctrl, const char *text);
    bool SetControlVisibility(GuiDialog dialog, int ctrl, bool visible);
    bool SetFontTemplate(GuiDialog dialog, int ctrl, int font);
    bool SetImages(GuiDialog dialog, int ctrl, int image, int image2);
    /* not in the original: GuiRenderDialog::SetExtraFigure */
    void SetExtraFigure(GuiDialog dialog, const guiengine::GuiExtraFigure &figure);
    bool SetSliderPosition(GuiDialog dialog, int ctrl, int value);
    bool SetTooltipID(GuiDialog dialog, int ctrl, int text, int text2);
    bool EnableControl(GuiDialog dialog, int ctrl, bool enable);
    bool SelectControl(GuiDialog dialog, int ctrl, bool select);
    bool ResetRadioGroup(GuiDialog dialog, int ctrl);
    bool SetEditProperties(GuiDialog dialog, int ctrl, uint8_t maxLen, guiengine::EditFlags flags);
    bool SetTooltip(const char *text);
    bool SetTooltipExt(const char *text);
    bool SetUserLogoImage(GuiDialog dialog, int ctrl, int image);
    void EnableEventInput(bool enable);
    const char * GetText(GuiDialog dialog, int ctrl);
    bool EraseOwnerImage(GuiDialog dialog, int ctrl);
    /* SGuiRect &rect, unsigned short *&pixels, unsigned &pitch */
    bool LockOwnerImage(GuiDialog dialog, int ctrl, void *rect, uint16_t **pixels, unsigned *pitch);
    bool UnlockOwnerImage(GuiDialog dialog, int ctrl);
    bool MoveDialog(GuiDialog dialog, int x, int y);
    bool GetDialogRect(GuiDialog dialog, Rectangle *rectangle);
    void SetDlgToIgnore(GuiDialog dialog, bool ignore);
    int32_t GetSliderPosition(GuiDialog dialog, int ctrl);
    /* the control status callback (the game passes nullptr to clear it) */
    void SetCtrlStatusCallback(void *callback);
};
}
/* hook thunks of IGuiEngine::CreateCurrent (0x4D70A0 with the procedure 0x543DB0, 0x4DF110 with the procedure 0x549870) */
bool CC_STDCALL S4R_IGuiEngine_CreateCurrentWithDialogProc543DB0(void *guiSet);
bool CC_STDCALL S4R_IGuiEngine_CreateCurrentWithDialogProc549870(void *guiSet);
