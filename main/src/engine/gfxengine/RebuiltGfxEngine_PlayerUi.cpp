/*
 * RebuiltGfxEngine_PlayerUi.cpp - the player colours, the mini map switch, the accessory icons, the temporary text
 * and the cursor blit of GfxEngine.dll (image base 0x18C00000), rebuilt as RebuiltGfxEngine methods:
 *   SetPlayerColor     0x18C069F0  stdcall, this + 2 args, ret 0xC   (bool)
 *   GetPlayerColor     0x18C06A60  stdcall, this + 2 args, ret 0xC   (bool)
 *   EnableMiniMap      0x18C06AA0  stdcall, this + 4 args, ret 0x14  (bool)
 *   PutAccessoryIcon   0x18C06DE0  stdcall, this + 3 args, ret 0x10  (bool)
 *   SetTemporaryText   0x18C07540  stdcall, this + 6 args, ret 0x1C  (bool)
 *   RenderCursor       0x18C05C40  stdcall, this only,     ret 4     (void)
 *
 * The conventions are read from the ret N of each function (the listings in the session disassembly) and from the
 * argument offsets of their prologues. Every global is an inline accessor (anonymous namespace) with the name of its
 * use. The original helpers called here are at their addresses (thiscall, see the comments at each).
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* the table of the player colours: 8 entries of 3 dwords (the colour is copied as three dwords) at 0x18C739EC */
inline uint32_t *PlayerColorTable()                                                   /* 0x18C739EC */
{ return (uint32_t *)(uintptr_t)0x18C739EC; }

/* the object that SetPlayerColor passes the colour to (0x18C22D10 takes it in ecx) */
inline void *PlayerColorTarget()                                                      /* 0x18C737E0 */
{ return (void *)(uintptr_t)0x18C737E0; }

/* the mini map switch and its arguments (EnableMiniMap) */
inline uint8_t &MiniMapOn()        { return GAME_VAR(uint8_t, 0x18C3906D); }
inline int32_t &MiniMapA()         { return GAME_VAR(int32_t, 0x18C39070); }  /* argument a */
inline int32_t &MiniMapB()         { return GAME_VAR(int32_t, 0x18C39074); }  /* argument b */
inline HWND    &MiniMapWindow()    { return GAME_VAR(HWND, 0x18C39050); }     /* argument wnd, also the clipper's HWND */
inline int32_t &MiniMapX1()        { return GAME_VAR(int32_t, 0x18C40940); }  /* = a */
inline int32_t &MiniMapY1()        { return GAME_VAR(int32_t, 0x18C40944); }  /* = b */
inline int32_t &MiniMapX2()        { return GAME_VAR(int32_t, 0x18C40948); }  /* = a + 0xF0 */
inline int32_t &MiniMapY2()        { return GAME_VAR(int32_t, 0x18C4094C); }  /* = b + 0xA0 */

/* the accessory icons: 256 pointers indexed by the icon index (PutAccessoryIcon) and one palette index global */
inline void **AccessoryIconTable()                                                    /* 0x18C7631C */
{ return (void **)(uintptr_t)0x18C7631C; }
inline uint32_t &AccessoryPaletteIndex() { return GAME_VAR(uint32_t, 0x18C76758); }

/* the temporary text: the string buffer (max 0xFF characters and the NUL) and the drawing parameters */
inline char *TemporaryTextBuffer() { return (char *)(uintptr_t)0x18C4095C; }
inline int32_t &TemporaryTextX()          { return GAME_VAR(int32_t, 0x18C40930); }  /* argument 3 (TextOutA x) */
inline int32_t &TemporaryTextY()          { return GAME_VAR(int32_t, 0x18C40934); }  /* argument 4 (TextOutA y) */
inline int32_t &TemporaryTextFontHeight() { return GAME_VAR(int32_t, 0x18C4092C); }  /* argument 5 (CreateFontA nHeight) */
inline int32_t &TemporaryTextFontWidth()  { return GAME_VAR(int32_t, 0x18C4093C); }  /* argument 6 (CreateFontA nWidth) */
inline uint32_t &TemporaryTextColor()     { return GAME_VAR(uint32_t, 0x18C40928); } /* argument 7 (SetTextColor) */

/* the original helpers (conventions in the comments) */
/* 0x18C0DE80, thiscall on the device, no stack arguments: returns 2 when the device's flag 6F5 is set, else 1 or 0
 * from the colour class global (0x18C39024) */
inline int DeviceMode(GfxDevice *dev)
{ return ((int(CC_THISCALL *)(GfxDevice *))0x18C0DE80)(dev); }
/* 0x18C22D10, thiscall (ecx = PlayerColorTarget), 5 stack arguments (index, 3 colour dwords, mode), ret 0x14 for the
 * modes 0, 1 and 2 that DeviceMode returns; it cleans its own stack */
inline void SetPlayerColorTarget(int index, uint32_t c0, uint32_t c1, uint32_t c2, int mode)
{ ((void(CC_THISCALL *)(void *, int, uint32_t, uint32_t, uint32_t, int))0x18C22D10)(
      PlayerColorTarget(), index, c0, c1, c2, mode); }
/* 0x18C104E0, thiscall (ecx = the cursor object), one stack argument (the surface), ret 4: returns the error code */
inline uint32_t CursorBlit(void *cursor, void *surface)
{ return ((uint32_t(CC_THISCALL *)(void *, void *))0x18C104E0)(cursor, surface); }

/* COM slot 8 (0x20) of IDirectDrawClipper: SetHWnd(flags, hwnd), stdcall (the same as GfxDevice_InitCommon.cpp) */
typedef uint32_t(CC_STDCALL *PlayerUiClipSetHWndFn)(void *self, uint32_t flags, void *hwnd);
inline void **PlayerUiVTable(void *obj) { return *(void ***)obj; }

} /* namespace */

/* 0x18C069F0: SetPlayerColor (stdcall, ret 0xC). Copies the colour (three dwords) to entry index of the table
 * (index 0..7; anything else returns false). With a device, the colour is then passed on to 0x18C22D10 with the mode
 * of the device (0x18C0DE80). The colour is read again after the copy, as the original does: a colour that points into
 * the table sees the new values. */
bool RebuiltGfxEngine::SetPlayerColor(int index, const uint32_t *color)
{
    if (index < 0 || index >= 8)
        return false;

    uint32_t *entry = PlayerColorTable() + index * 3;
    entry[0] = color[0];
    entry[1] = color[1];
    entry[2] = color[2];

    GfxDevice *dev = GfxDevice::Current();
    if (dev) {
        int mode = DeviceMode(dev);
        SetPlayerColorTarget(index, color[0], color[1], color[2], mode);
    }
    return true;
}

/* 0x18C06A60: GetPlayerColor (stdcall, ret 0xC). Copies entry index (0..7) of the table to color; false otherwise. */
bool RebuiltGfxEngine::GetPlayerColor(int index, uint32_t *color)
{
    if (index < 0 || index >= 8)
        return false;

    const uint32_t *entry = PlayerColorTable() + index * 3;
    color[0] = entry[0];
    color[1] = entry[1];
    color[2] = entry[2];
    return true;
}

/* 0x18C06AA0: EnableMiniMap (stdcall, ret 0x14). The switch is stored as its low byte (the original's `mov al`), the
 * arguments a, b and wnd are kept in globals. With a device and its clipper (+0x0C), the clipper's window is set to wnd
 * (SetHWnd(0, wnd), slot 8); a failure is reported as "AssignClipper2" and the function returns false before the area
 * globals are written. The area is (a, b) and the far corner (a + 0xF0, b + 0xA0). */
bool RebuiltGfxEngine::EnableMiniMap(bool on, int a, int b, HWND wnd)
{
    MiniMapOn() = on ? 1 : 0;
    MiniMapA() = a;
    MiniMapB() = b;
    MiniMapWindow() = wnd;

    GfxDevice *dev = GfxDevice::Current();
    if (dev && dev->clipper2) {
        void *clipper = dev->clipper2;
        uint32_t hr = ((PlayerUiClipSetHWndFn)PlayerUiVTable(clipper)[0x20 / 4])(clipper, 0, wnd);
        if (hr) {
            ReportError(hr, "AssignClipper2");
            return false;
        }
    }

    MiniMapX1() = a;
    MiniMapY1() = b;
    MiniMapX2() = a + 0xF0;
    MiniMapY2() = b + 0xA0;
    return true;
}

/* 0x18C06DE0: PutAccessoryIcon (stdcall, ret 0x10). The icon pointer goes to slot index (0..0xFF) of the table; the
 * palette argument is stored in one global (not per index: kept as the original does it). false for other indices. */
bool RebuiltGfxEngine::PutAccessoryIcon(int index, void *icon, void *paletteIndex)
{
    if (index < 0 || index >= 0x100)
        return false;

    AccessoryIconTable()[index] = icon;
    AccessoryPaletteIndex() = (uint32_t)(uintptr_t)paletteIndex;
    return true;
}

/* 0x18C07540: SetTemporaryText (stdcall, ret 0x1C). A NULL text clears the buffer (its first byte is set to 0) and
 * returns true. Otherwise the text (at most 0xFF characters) is copied with its NUL into the buffer, and the position,
 * the font size and the colour are stored. A longer text returns false and nothing is stored. */
bool RebuiltGfxEngine::SetTemporaryText(const char *text, int x, int y, int fontHeight, int fontWidth, uint32_t color)
{
    if (!text) {
        TemporaryTextBuffer()[0] = 0;
        return true;
    }

    size_t length = strlen(text);
    if (length > 0xFF)
        return false;
    memcpy(TemporaryTextBuffer(), text, length + 1);

    TemporaryTextFontWidth() = fontWidth;
    TemporaryTextX() = x;
    TemporaryTextFontHeight() = fontHeight;
    TemporaryTextY() = y;
    TemporaryTextColor() = color;
    return true;
}

/* 0x18C05C40: RenderCursor (stdcall, ret 4). With a device, the move cursor (object +0x71C) and the zoom cursor (+0x744)
 * are blitted from the final render surface (+0x3C), each error is reported ("BlitMoveCursor", "BlitZoomCursor"); the
 * flag +0x71B is set after the zoom blit, as the original does. */
void RebuiltGfxEngine::RenderCursor()
{
    GfxDevice *dev = GfxDevice::Current();
    if (!dev)
        return;

    uint32_t hr = CursorBlit(dev->cursor71C, dev->finalRenderSurface);
    if (hr)
        ReportError(hr, "BlitMoveCursor");

    hr = CursorBlit(dev->cursor744, dev->finalRenderSurface);
    dev->reserved71B = 1;
    if (hr)
        ReportError(hr, "BlitZoomCursor");
}

} /* namespace engine::gfxengine */
