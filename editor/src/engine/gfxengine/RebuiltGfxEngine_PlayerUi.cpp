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
 * argument offsets of their prologues. The globals are grouped in PlayerColorTable, PlayerShadeTable, MiniMapPlacement,
 * AccessoryIcons and TemporaryText.
 */
#include <string.h>
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/AccessoryIcons.hpp"
#include "engine/gfxengine/GfxFrameCalls.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"
#include "engine/gfxengine/PlayerColorTable.hpp"
#include "engine/gfxengine/PlayerShadeTable.hpp"
#include "engine/gfxengine/TemporaryText.hpp"

namespace engine::gfxengine {

namespace {

/* COM slot 8 (0x20) of IDirectDrawClipper: SetHWnd(flags, hwnd), stdcall (the same as GfxDevice_InitCommon.cpp) */
typedef uint32_t(CC_STDCALL *PlayerUiClipSetHWndFn)(void *self, uint32_t flags, void *hwnd);
inline void **PlayerUiVTable(void *obj) { return *(void ***)obj; }

} /* namespace */

/* 0x18C069F0: SetPlayerColor (stdcall, ret 0xC). Copies the colour (three dwords) to entry index of the table
 * (index 0..7; anything else returns false). With a device, its shades are then made (0x18C22D10) in the format of the
 * device (0x18C0DE80). The colour is read again after the copy, as the original does: a colour that points into the
 * table sees the new values. */
bool RebuiltGfxEngine::SetPlayerColor(int index, const uint32_t *color)
{
    if (!PlayerColorTable::IsValidIndex(index))
        return false;

    PlayerColor &entry = PlayerColorTable::Instance().colors[index];
    entry.red = color[0];
    entry.green = color[1];
    entry.blue = color[2];

    GfxDevice *dev = GfxDevice::Current();
    if (dev) {
        const ShadeFormat format = DeviceQueries::ShadeFormatOf(dev);
        PlayerShadeTable::Instance().SetColor(index, PlayerColor{color[0], color[1], color[2]}, format);
    }
    return true;
}

/* 0x18C06A60: GetPlayerColor (stdcall, ret 0xC). Copies entry index (0..7) of the table to color; false otherwise. */
bool RebuiltGfxEngine::GetPlayerColor(int index, uint32_t *color)
{
    if (!PlayerColorTable::IsValidIndex(index))
        return false;

    const PlayerColor &entry = PlayerColorTable::Instance().colors[index];
    color[0] = entry.red;
    color[1] = entry.green;
    color[2] = entry.blue;
    return true;
}

/* 0x18C06AA0: EnableMiniMap (stdcall, ret 0x14). The switch is stored as its low byte (the original's `mov al`), the
 * arguments a, b and wnd are kept in globals. With a device and its clipper (+0x0C), the clipper's window is set to wnd
 * (SetHWnd(0, wnd), slot 8); a failure is reported as "AssignClipper2" and the function returns false before the area
 * globals are written. The area is (a, b) and the far corner (a + 0xF0, b + 0xA0). */
bool RebuiltGfxEngine::EnableMiniMap(bool on, int a, int b, HWND wnd)
{
    GfxFrameState::MiniMapOn() = on ? 1 : 0;
    MiniMapPlacement::Position().x = a;
    MiniMapPlacement::Position().y = b;
    MiniMapPlacement::Window() = wnd;

    GfxDevice *dev = GfxDevice::Current();
    if (dev && dev->clipper2) {
        void *clipper = dev->clipper2;
        uint32_t hr = ((PlayerUiClipSetHWndFn)PlayerUiVTable(clipper)[0x20 / 4])(clipper, 0, wnd);
        if (hr) {
            ReportError(hr, "AssignClipper2");
            return false;
        }
    }

    RECT &area = MiniMapPlacement::ScreenRect();
    area.left = a;
    area.top = b;
    area.right = a + MiniMapPlacement::kWidth;
    area.bottom = b + MiniMapPlacement::kHeight;
    return true;
}

/* 0x18C06DE0: PutAccessoryIcon (stdcall, ret 0x10). The icon pointer goes to slot index (0..0xFF) of the table; the
 * palette argument is stored in one global (not per index: kept as the original does it). false for other indices. */
bool RebuiltGfxEngine::PutAccessoryIcon(int index, void *icon, void *paletteIndex)
{
    if (!AccessoryIcons::IsValidIndex(index))
        return false;

    AccessoryIcons::Icons()[index] = icon;
    AccessoryIcons::PaletteIndex() = (uint32_t)(uintptr_t)paletteIndex;
    return true;
}

/* 0x18C07540: SetTemporaryText (stdcall, ret 0x1C). A NULL text clears the buffer (its first byte is set to 0) and
 * returns true. Otherwise the text (at most 0xFF characters) is copied with its NUL into the buffer, and the position,
 * the font size and the colour are stored. A longer text returns false and nothing is stored. */
bool RebuiltGfxEngine::SetTemporaryText(const char *text, int x, int y, int fontHeight, int fontWidth, uint32_t color)
{
    if (!text) {
        TemporaryText::Buffer()[0] = 0;
        return true;
    }

    size_t length = strlen(text);
    if (length > TemporaryText::kMaxLength)
        return false;
    memcpy(TemporaryText::Buffer(), text, length + 1);

    TemporaryText &parameters = TemporaryText::Parameters();
    parameters.fontWidth = fontWidth;
    parameters.x = x;
    parameters.fontHeight = fontHeight;
    parameters.y = y;
    parameters.color = color;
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

    uint32_t hr = GfxFrameCalls::BlitCursor(dev->moveCursor, dev->finalRenderSurface);
    if (hr)
        ReportError(hr, "BlitMoveCursor");

    hr = GfxFrameCalls::BlitCursor(dev->zoomCursor, dev->finalRenderSurface);
    dev->reserved71B = 1;
    if (hr)
        ReportError(hr, "BlitZoomCursor");
}

} /* namespace engine::gfxengine */
