/* GuiEngineGlobals.hpp - the writable state of GuiEngine2, as C++ variables with the start values of the DLL's data. The
 * address in each comment is the variable's place in GuiEngine2.dll (image base 0x18800000); the DLL's copy is unused. Names
 * marked (guess) are not confirmed. */
#ifndef S4R_GUI_GUIENGINEGLOBALS_HPP
#define S4R_GUI_GUIENGINEGLOBALS_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/guiengine/GuiEngineConstants.hpp"

namespace resources {
class CGfxManager;
}

namespace engine::guiengine {

struct GuiControl;

/* Dialog procedure, one per dialog id: DialogProcTable[dialog->id](event, ctrl, param), cdecl. The original calls the entry
 * without a null check. */
typedef bool (CC_CDECL *GuiDialogCallback)(int32_t event, int32_t ctrl, int32_t param);
/* Status callback, set by SetCtrlStatusCallback: bool __stdcall (dialog, ctrl, type, flag, phase) */
typedef bool (CC_STDCALL *GuiStatusCallback)(int32_t dialog, int32_t ctrl, int32_t type, int32_t flag, int32_t phase);

/* the dialog ids: the size of the per-dialog tables */
constexpr int32_t kDialogCount = 14;

inline GuiDialogCallback DialogProcTable[kDialogCount]; /* 0x18811588: indexed by the dialog id (word at the dialog record, +0) */
inline GuiStatusCallback StatusCallback;        /* 0x18811BD0: null when none is set */
inline uint8_t *GuiSetBase;                     /* 0x18811B08: the dialog set (the object the exports work on) */
inline void *GuiHandle;                         /* 0x18811BC8: the gfx engine that owns the surfaces; non-null before any lookup */
inline resources::CGfxManager *GuiOwner;         /* 0x18811BCC: the owner object; non-null before any lookup */
inline uint8_t RedrawFlag;                      /* 0x18811BC4: set to 1 by every change that needs a redraw */
inline uint8_t EventInputFlag;                  /* 0x18811B28: stored as !enable by EnableEventInput */
inline int32_t FontVariantFlag;                 /* 0x18811BD4: set to 1 by Init for font kind 12 only (guess) */
inline int32_t DialogToIgnore = -1;             /* 0x1880B3BC: dialog index to ignore, -1 = none */

/* 0x18811B0C .. 0x18811B18: four cached control pointers, forgotten by CloseDialog */
constexpr int32_t kCachedControlCount = 4;
inline GuiControl *CachedControls[kCachedControlCount];
inline GuiControl *&TooltipOwner = CachedControls[0];   /* the control that owns the ext tooltip (guess: the hovered control) */
inline GuiControl *&FocusedControl = CachedControls[1]; /* the control with the focus of the slider code (guess) */
inline GuiControl *&EditControl = CachedControls[2];    /* the edit control that the last SelectControl selected (guess) */

inline int32_t OpenedDialogs[kDialogCount];     /* 0x18811AC4: dialog index + 1 of an open dialog (0 = closed), per record id */
inline int32_t LockedKey = -1;                  /* 0x1880B040: id of the owner image that is locked, -1 = none */

/* the text pool: a control's textSlot names one slot */
constexpr int32_t kTextSlotCount = 0x50;
constexpr int32_t kTextSlotBytes = 300;
inline uint8_t TextSlotUsed[kTextSlotCount];                /* 0x18811A74: one byte per text slot, 1 = in use */
inline char TextPool[kTextSlotCount * kTextSlotBytes];      /* 0x1880B7C4 */

inline void *FontHandles[kFontCount];           /* 0x18811B2C: font handles of the GUI font templates */
inline uint32_t EventDataLow;                   /* 0x18811B00: the two words of the event data that OpenDialog sends to the */
inline uint32_t EventDataHigh;                  /* 0x18811B04: event proc: packed = (High << 16) + Low */

inline int32_t EditCaretState = 3;              /* 0x1880B0D4: set to 3 by SetEditCaret (guess: the edit caret state) */
constexpr int32_t kCharWidthCount = 300;
inline int32_t CharWidths[kCharWidthCount];     /* 0x188115C4: widths of the measured text (MeasureCharWidths, WrapText) */

inline uint32_t LastHitTick;                    /* 0x188115C0: GetTickCount of the last owner hit (guess) */
inline uint32_t PlainTooltipTimer = 0xFFFFFFFF; /* 0x1880B0D8: base of the hover delay of the plain tooltip (guess) */
inline uint32_t ExtTooltipTimer = 0xFFFFFFFF;   /* 0x1880B0DC: deadline of the ext tooltip, -1 = released (guess) */
inline uint32_t TooltipShownTick;               /* 0x1880B7C0: GetTickCount when the plain tooltip was shown (guess) */
inline uint32_t OwnerDeadline;                  /* 0x18811B1C: deadline of the owner image of CachedControls[3] (guess) */

/* the 16-bit shade tables of InitShadeTables and three fixed colours */
constexpr int32_t kShadeCount = 16;
inline uint16_t ShadeTableA[kShadeCount];       /* 0x18811B80 */
inline uint16_t ShadeTableB[kShadeCount];       /* 0x18811BA0 */
inline uint32_t ShadeColourA;                   /* 0x18811BC0 */
inline uint32_t ShadeColourB;                   /* 0x18811B24 */
inline uint32_t ShadeColourC;                   /* 0x18811B78 */

} /* namespace engine::guiengine */

#endif
