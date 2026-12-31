/* CursorPreview.hpp - the object of 0x428D10 (constructor), 0x428EC0 (draws the picture of what is about to be placed
 * into GUI surface 1) and 0x429B90 (draws a hexagon outline into it). The same object is settings::EditorSettings, which
 * holds the functions 0x429920 to 0x429F80; here only the fields these three functions use are declared. The class name
 * and the member names are guesses from the listings. */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "editing/EditingTwoByteRecord.hpp"

namespace editor {
namespace views {

class CursorPreview {
public:
    static constexpr int32_t kPixelCount = 0x40000;

    /* 0x428D10 (thiscall, seven stack arguments; ret 0x1C; returns this) */
    CursorPreview *Construct(void *window, int32_t brushRadius, int32_t graphic, uint32_t allowedRaces, int32_t category,
                             int32_t race, int32_t zoom);
    /* 0x428EC0 (thiscall, eight stack arguments; ret 0x20). reuse != 0 takes size, graphic, allowedRaces, category and
     * race of the last call. */
    void Draw(void *window, int32_t size, int32_t graphic, uint32_t allowedRaces, int32_t category, int32_t race,
              int32_t zoom, int32_t reuse);
    /* 0x429B90 (thiscall, two stack arguments; ret 8) */
    void DrawOutline(int32_t zoom, int32_t size);

    /* the two-byte record of 0x428E50; its BlitPicture copies the picture, BlitGreyPicture copies it grey */
    editing::EditingTwoByteRecord *blitter;
    uint16_t pixels[kPixelCount];       /* +0x00004 */
    int32_t hotSpotX;                   /* +0x80004 */
    int32_t hotSpotY;                   /* +0x80008 */
    uint8_t notPlaceable;               /* +0x8000C */
    uint8_t halfSize;                   /* +0x8000D */
    uint8_t outlineStarted;             /* +0x8000E */
    uint8_t unknown8000F;
    int32_t mouseX;                     /* +0x80010 */
    int32_t mouseY;                     /* +0x80014 */
    int32_t surfaceHidden;              /* +0x80018 */
    int32_t drawHeight;                 /* +0x8001C */
    int32_t drawWidth;                  /* +0x80020 */
    int32_t pictureWidth;               /* +0x80024 */
    int32_t pictureHeight;              /* +0x80028 */
    int32_t lastGraphic;                /* +0x8002C */
    int32_t lastSize;                   /* +0x80030 */
    int32_t lastCategory;               /* +0x80034 */
    int32_t lastRace;                   /* +0x80038 */
    uint32_t lastAllowedRaces;          /* +0x8003C */
    int32_t drawGrey;                   /* +0x80040 */
    int32_t selectedSlot;               /* +0x80044 */
    int32_t selectedSlotOffset;         /* +0x80048 */
    int32_t brushRadius;                /* +0x8004C */
    int32_t tooLarge;                   /* +0x80050 */
    int32_t enlarged;                   /* +0x80054: three times the size when set */
};

static_assert(offsetof(CursorPreview, pixels) == 0x4, "CursorPreview::pixels");
static_assert(offsetof(CursorPreview, hotSpotX) == 0x80004, "CursorPreview::hotSpotX");
static_assert(offsetof(CursorPreview, mouseX) == 0x80010, "CursorPreview::mouseX");
static_assert(offsetof(CursorPreview, drawHeight) == 0x8001C, "CursorPreview::drawHeight");
static_assert(offsetof(CursorPreview, lastGraphic) == 0x8002C, "CursorPreview::lastGraphic");
static_assert(offsetof(CursorPreview, drawGrey) == 0x80040, "CursorPreview::drawGrey");
static_assert(offsetof(CursorPreview, enlarged) == 0x80054, "CursorPreview::enlarged");

/* hook entry points */
CursorPreview *CC_THISCALL S4R_CursorPreview_Construct(CursorPreview *self, void *window, int32_t brushRadius, int32_t graphic,
                                                       uint32_t allowedRaces, int32_t category, int32_t race, int32_t zoom);
void CC_THISCALL S4R_CursorPreview_Draw(CursorPreview *self, void *window, int32_t size, int32_t graphic,
                                        uint32_t allowedRaces, int32_t category, int32_t race, int32_t zoom, int32_t reuse);
void CC_THISCALL S4R_CursorPreview_DrawOutline(CursorPreview *self, int32_t zoom, int32_t size);

} // namespace views
} // namespace editor
