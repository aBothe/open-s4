/* GuiEngineGlobals.hpp - the DLL globals of GuiEngine2.dll (image base 0x18800000, fixed). The only place that reads their
 * addresses; everything else goes through these accessors. Names marked (guess) are not confirmed. */
#ifndef S4R_GUI_GUIENGINEGLOBALS_HPP
#define S4R_GUI_GUIENGINEGLOBALS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

struct GuiControl;

/* Dialog procedure, one per dialog id: DialogProcTable()[dialog->id](event, ctrl, param), cdecl. The original calls the entry
 * without a null check. */
typedef bool (CC_CDECL *GuiDialogCallback)(int32_t event, int32_t ctrl, int32_t param);
/* Status callback, set by SetCtrlStatusCallback: bool __stdcall (dialog, ctrl, type, flag, phase) */
typedef bool (CC_STDCALL *GuiStatusCallback)(int32_t dialog, int32_t ctrl, int32_t type, int32_t flag, int32_t phase);

/* [0x18811588]: dialog procedures indexed by the dialog id (word at the dialog record, +0) */
inline GuiDialogCallback *DialogProcTable() { return reinterpret_cast<GuiDialogCallback *>(uintptr_t(0x18811588)); }
/* [0x18811BD0]: status callback, null when none is set */
inline GuiStatusCallback &StatusCallback() { return GAME_VAR(GuiStatusCallback, 0x18811BD0); }
/* [0x18811B08]: the dialog set (the object the exports work on) */
inline uint8_t *&GuiSetBase() { return GAME_VAR(uint8_t *, 0x18811B08); }
/* [0x18811BC8]: the gfx engine that owns the surfaces; must be non-null before any lookup */
inline void *&GuiHandle() { return GAME_VAR(void *, 0x18811BC8); }
/* [0x18811BCC]: the owner object; must be non-null before any lookup */
inline void *&GuiOwner() { return GAME_VAR(void *, 0x18811BCC); }
/* [0x18811BC4]: set to 1 by every change that needs a redraw */
inline uint8_t &RedrawFlag() { return GAME_VAR(uint8_t, 0x18811BC4); }
/* [0x18811B28]: event input flag, stored as !enable by EnableEventInput */
inline uint8_t &EventInputFlag() { return GAME_VAR(uint8_t, 0x18811B28); }
/* [0x18811BD4]: set to 1 by Init for font kind 12 only (guess: a font variant flag) */
inline int32_t &FontVariantFlag() { return GAME_VAR(int32_t, 0x18811BD4); }
/* [0x18809940]: the font templates of Init, 19 records of 0x54 bytes: +0 height, +4 width, +8 weight (dwords), +0x20 quality
 * byte (non-zero = antialiased), +0x22 the face name ("Arial") */
inline uint8_t *FontTemplate(int32_t i) { return reinterpret_cast<uint8_t *>(uintptr_t(0x18809940)) + i * 0x54; }
/* [0x1880B3BC]: dialog index to ignore (-1 = none) */
inline int32_t &DialogToIgnore() { return GAME_VAR(int32_t, 0x1880B3BC); }
/* [0x18811B0C] .. [0x18811B18]: four cached control pointers, forgotten by CloseDialog */
inline GuiControl *&CachedControl(int32_t i)
{
    static const uint32_t kAddr[4] = {0x18811B0C, 0x18811B10, 0x18811B14, 0x18811B18};
    return GAME_VAR(GuiControl *, kAddr[i]);
}
/* the control that owns the ext tooltip (guess: the hovered control) */
inline GuiControl *&TooltipOwner() { return CachedControl(0); }
/* the control with the focus of the slider code (guess) */
inline GuiControl *&FocusedControl() { return CachedControl(1); }
/* the edit control that the last SelectControl selected (guess) */
inline GuiControl *&EditControl() { return CachedControl(2); }
/* [0x18811AC4 + 4 * id]: dialog index + 1 of an open dialog (0 = closed), 14 record ids */
inline int32_t &OpenedDialog(uint32_t id) { return GAME_VAR(int32_t, 0x18811AC4u + id * 4u); }
/* [0x1880B040]: id of the owner image that is locked, -1 = none */
inline int32_t &LockedKey() { return GAME_VAR(int32_t, 0x1880B040); }
/* [0x18811A74]: one byte per text slot, 1 = in use; 0x50 slots */
inline uint8_t *TextSlotUsed() { return reinterpret_cast<uint8_t *>(uintptr_t(0x18811A74)); }
/* [0x1880B7C4]: the text pool, 0x50 slots of 300 bytes */
inline char *TextPool() { return reinterpret_cast<char *>(uintptr_t(0x1880B7C4)); }
/* [0x18811B2C]: font handles of the GUI font templates (0x13 entries) */
inline void **FontHandles() { return reinterpret_cast<void **>(uintptr_t(0x18811B2C)); }
/* [0x18811B20]: scratch buffer that OpenDialog passes as the text of the controls it creates */
inline const char *OpenDialogBuffer() { return reinterpret_cast<const char *>(uintptr_t(0x18811B20)); }
/* the two words of the event data that OpenDialog sends to the event proc: packed = (High << 16) + Low */
inline uint32_t &EventDataLow() { return GAME_VAR(uint32_t, 0x18811B00); }
inline uint32_t &EventDataHigh() { return GAME_VAR(uint32_t, 0x18811B04); }

/* [0x1880B0D4]: set to 3 by SetEditCaret (guess: the edit caret state) */
inline int32_t &EditCaretState() { return GAME_VAR(int32_t, 0x1880B0D4); }
/* [0x188115C4]: width of each character of the text being measured (MeasureCharWidths writes it, WrapText reads it) */
inline int32_t *CharWidths() { return reinterpret_cast<int32_t *>(uintptr_t(0x188115C4)); }
/* [0x1880B780]: 32 bytes, min(i + 2i/5, 31) (BuildRampTables) */
inline uint8_t *RampTable32() { return reinterpret_cast<uint8_t *>(uintptr_t(0x1880B780)); }
/* [0x1880B740]: 64 bytes, min(i + 2i/5, 63) (BuildRampTables) */
inline uint8_t *RampTable64() { return reinterpret_cast<uint8_t *>(uintptr_t(0x1880B740)); }
/* [0x1880B648]: 96 bytes, i / 3 (BuildRampTables) */
inline uint8_t *RampTable96() { return reinterpret_cast<uint8_t *>(uintptr_t(0x1880B648)); }

/* the 16-bit shade tables of InitShadeTables: 16 entries at 0x18811B80, 16 at 0x18811BA0 */
inline uint16_t *ShadeTableA() { return reinterpret_cast<uint16_t *>(uintptr_t(0x18811B80)); }
inline uint16_t *ShadeTableB() { return reinterpret_cast<uint16_t *>(uintptr_t(0x18811BA0)); }
inline uint16_t *ShadeTableEnd() { return reinterpret_cast<uint16_t *>(uintptr_t(0x18811BC0)); }
/* three fixed colours: dword at 0x18811BC0 (after the table), 0x18811B24 and 0x18811B78 */
inline uint32_t &ShadeColourA() { return GAME_VAR(uint32_t, 0x18811BC0); }
inline uint32_t &ShadeColourB() { return GAME_VAR(uint32_t, 0x18811B24); }
inline uint32_t &ShadeColourC() { return GAME_VAR(uint32_t, 0x18811B78); }

/* the palette blitter (0x18802150): its eleven arguments in the order of the stack (0x1880B5C0 is arg 0), the running source
 * pointer (0x1880B734) and the running destination pointer (0x1880B7AC) */
inline int32_t &PaletteBlitArg(uint32_t i)
{
    static const uint32_t kAddr[11] = {0x1880B5C0, 0x1880B6E0, 0x1880B570, 0x1880B7A8, 0x1880B5CC, 0x1880B584,
                                       0x1880B738, 0x1880B614, 0x1880B6C4, 0x1880B72C, 0x1880B60C};
    return GAME_VAR(int32_t, kAddr[i]);
}
inline int32_t &PaletteBlitSrcPtr() { return GAME_VAR(int32_t, 0x1880B734); }
inline int32_t &PaletteBlitDstPtr() { return GAME_VAR(int32_t, 0x1880B7AC); }

} /* namespace engine::guiengine */

#endif
