/* CursorPreview.cpp - 0x428D10, 0x428EC0 and 0x429B90; see CursorPreview.hpp. Display only: the floating point scaling is
 * plain C++ (the original multiplies on the x87 stack, the same result at double precision). */
#include "game/MapVehicleKind.hpp"
#include "views/CursorPreview.hpp"

#include <windows.h>

#include "Original.hpp"
#include "editing/EditingRecordFactory.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "settings/EditorSettings.hpp"
#include "settings/EditorSettingsImports.hpp"
#include "startup/StartupGfxFileTables.hpp"
#include "startup/StartupGfxJobRecord.hpp"
#include "views/BlitRequest.hpp"
#include "views/BuildingRaceTable.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace views {

namespace {

using namespace editor::settings::imports;

constexpr int32_t kSurface = 1;
constexpr uint16_t kTransparentPixel = 0x1F;

/* the graphic value that draws the gfx file's entry 0x1D; above it, a hexagon outline instead of a picture */
constexpr int32_t kPointerGraphic = 0xFFFD;
constexpr uint32_t kPointerEntry = 0x1D;

/* the category argument of Draw (guesses at the meanings from the gfx calls) */
enum PreviewCategory : int32_t {
    kDecorationCategory = 1,
    kResourceCategory = 400,
    kGoodsCategory = 501,
    kSettlerCategory = 1000,
    kFirstFrameCategory = 1001,
    kSecondFrameCategory = 1002,
    kThirdFrameCategory = 1003,
    kFourthFrameCategory = 1004,
};

/* 0x2D0 bytes on the original's stack, filled by the gfx manager: the first dwords are the picture and its palette, the
 * byte at 0x2C8 is set before the call (guess: flags for the fill) */
constexpr int32_t kJobBytes = 0x2D0;
/* jobs of the race's vehicle file: 9 per vehicle kind, from the warship's 1 on */
constexpr int32_t kWarMachineJob = 28;
constexpr int32_t kCartJob = 37;
constexpr int32_t kJobFlagOffset = 0x2C8;

using GetGfxModeFunction = int32_t(CC_STDCALL *)(void *engine);
using Use4444PalettesFunction = bool(CC_STDCALL *)(void *engine);
using SurfaceContextFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, HDC *context);
using ReleaseContextFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, HDC context);

/* the 256 bytes before the building race table at 0x44833C (copied from the exe): a negative index reads them */
constexpr uint8_t kBytesBeforeBuildingRaceTable[256] = {
#include "views/BuildingRaceBeforeInitial.inc"
};

uint8_t BuildingRaceEntry(int32_t graphic, int32_t race) {
    int32_t index = graphic * 5 + race;
    if (index < 0) { /* bug of the original kept: negative values read before the table */
        if (index < -256)
            return 0; /* not reproduced: the exe's data further back is not copied */
        return kBytesBeforeBuildingRaceTable[256 + index];
    }
    return kBuildingRaceTable[index / 5][index % 5];
}

uint16_t Word(const uint8_t *data, int32_t offset) { return *reinterpret_cast<const uint16_t *>(data + offset); }

void ClearPictureSize(CursorPreview &preview) {
    preview.pictureHeight = 0;
    preview.pictureWidth = 0;
    preview.hotSpotY = 0;
    preview.hotSpotX = 0;
}

/* a header of four words: width, height, hot spot */
void ReadWordHeader(CursorPreview &preview, const uint8_t *data) {
    preview.pictureWidth = Word(data, 0);
    preview.pictureHeight = Word(data, 2);
    preview.hotSpotX = Word(data, 4);
    preview.hotSpotY = Word(data, 6);
}

bool HotSpotInside(const CursorPreview &preview) {
    return preview.hotSpotX <= preview.pictureWidth && preview.hotSpotY <= preview.pictureHeight;
}

/* bit 4 of the header's byte 8: the picture is shown at half size */
void ReadHalfSizeFlag(CursorPreview &preview, const uint8_t *data) {
    preview.halfSize = (data[8] & 0x10) != 0 ? 1 : 0;
    if (preview.halfSize != 0) {
        preview.hotSpotX /= 2;
        preview.hotSpotY /= 2;
    }
}

} // namespace

/* 0x428D10 */
CursorPreview *CursorPreview::Construct(void *window, int32_t brushRadiusValue, int32_t graphic, uint32_t allowedRaces,
                                        int32_t category, int32_t race, int32_t zoom) {
    outlineStarted = 0;
    halfSize = 0;
    drawGrey = 0;
    surfaceHidden = 0;
    tooLarge = 0;
    enlarged = 0;
    hotSpotY = 0;
    hotSpotX = 0;
    selectedSlot = 0;
    selectedSlotOffset = 0;

    /* grey level to 555 (0x48EB54) and 565 (0x48EC1C) pixel, used by the grey blits */
    for (int32_t i = 0; i < 0x5F; ++i) {
        int32_t level = (i + 1) / 3;
        (&OriginalGlobal<uint16_t>(0x48EB54))[i] = static_cast<uint16_t>(level * 1057);
        (&OriginalGlobal<uint16_t>(0x48EC1C))[i] = static_cast<uint16_t>(level * 2113);
    }
    OriginalGlobal<uint16_t>(0x48EC14) = 0x7FFF;
    OriginalGlobal<uint16_t>(0x48ECDC) = 0xFFFF;

    brushRadius = brushRadiusValue;
    lastGraphic = 1;
    lastSize = 0;
    mouseX = 0;
    mouseY = 0;

    uint8_t use4444 = 0;
    uint8_t use555 = 0;
    void *engine = GfxEngine();
    if (engine != nullptr) {
        use555 = ::editor::imports::gfxengine::GetGfxMode()(engine) == 1 ? 1 : 0;
        use4444 = ::editor::imports::gfxengine::Use4444Palettes()(GfxEngine()) ? 1 : 0;
    }
    blitter = static_cast<editing::EditingTwoByteRecord *>(editing::S4R_CreateTwoByteRecord(use4444, use555));
    reinterpret_cast<settings::EditorSettings *>(this)->SetSelectedSlot(race);
    Draw(window, brushRadiusValue, graphic, allowedRaces, category, race, zoom, 0);
    return this;
}

/* 0x428EC0 */
void CursorPreview::Draw(void *window, int32_t size, int32_t graphic, uint32_t allowedRaces, int32_t category, int32_t race,
                         int32_t zoom, int32_t reuse) {
    if (GfxInhibited() != 0 || blitter == nullptr)
        return;
    notPlaceable = 0;
    outlineStarted = 0;
    tooLarge = 0;
    enlarged = 0;
    if (reuse != 0) {
        size = lastSize;
        category = lastCategory;
        allowedRaces = lastAllowedRaces;
        graphic = lastGraphic;
        race = lastRace;
    } else {
        lastSize = size;
        lastGraphic = graphic;
        lastCategory = category;
        lastRace = race;
        lastAllowedRaces = allowedRaces;
    }

    const uint8_t *stream = nullptr;
    const uint16_t *palette = nullptr;
    alignas(4) uint8_t job[kJobBytes] = {};
    uintptr_t *jobWords = reinterpret_cast<uintptr_t *>(job);
    void *gfx = mainwindow::GfxManagerInstance();
    const uint8_t *data = nullptr;

    /* takes the picture and palette the manager put into the job; false when there is no picture */
    auto takeJob = [&]() {
        data = reinterpret_cast<const uint8_t *>(jobWords[0]);
        palette = reinterpret_cast<const uint16_t *>(jobWords[1]);
        return data != nullptr;
    };

    if (graphic == kPointerGraphic) {
        reinterpret_cast<settings::EditorSettings *>(this)->ShowGuiSurface();
        gfx = mainwindow::GfxManagerInstance();
        job[kJobFlagOffset] = 0x20;
        startup::S4R_GfxManager_FirstRecordValue(gfx, jobWords, kPointerEntry);
        if (!takeJob())
            return;
        ReadWordHeader(*this, data);
        ReadHalfSizeFlag(*this, data);
        stream = data + 0xC;
    } else if (graphic < kPointerGraphic) {
        if (category == kGoodsCategory) {
            job[kJobFlagOffset] = 0x20;
            const bool shifted = graphic >= 1 && graphic <= 0x16;
            uintptr_t entry = startup::S4R_GfxManager_IndexOf70CEntry(gfx, graphic);
            if (shifted)
                entry += 3;
            graphic = static_cast<int32_t>(entry);
            startup::S4R_GfxManager_SlotRecordPair(mainwindow::GfxManagerInstance(), jobWords, graphic, 0, 1);
            if (!takeJob())
                return;
            ReadWordHeader(*this, data);
            if (!HotSpotInside(*this)) {
                ClearPictureSize(*this);
                return;
            }
            ReadHalfSizeFlag(*this, data);
            stream = data + 0xC;
        } else if (category == kSettlerCategory) {
            if (race == 0xFF || (allowedRaces & (1u << (race & 31))) == 0 ||
                (graphic < 43 && race < 5 && BuildingRaceEntry(graphic, race) == 0)) {
                notPlaceable = 1;
                return;
            }
            job[kJobFlagOffset] = 1;
            graphic = static_cast<int32_t>(startup::S4R_GfxManager_GetSettlerFirstJob(gfx, race, graphic));
            startup::S4R_GfxManager_FrameRecordPair(mainwindow::GfxManagerInstance(), jobWords, race, graphic, 0, 0);
            if (!takeJob())
                return;
            /* a header of four bytes here; halfSize keeps its last value */
            pictureWidth = data[0];
            pictureHeight = data[1];
            hotSpotX = data[2];
            hotSpotY = data[3];
            if (!HotSpotInside(*this)) {
                ClearPictureSize(*this);
                return;
            }
            stream = data + 8;
        } else if (category >= kFirstFrameCategory && category <= kFourthFrameCategory) {
            job[kJobFlagOffset] = 2;
            if (race == 3) {
                notPlaceable = 1;
                return;
            }
            switch (category) {
            case kFirstFrameCategory:
                /* the war machine; the added cart tool has the same category */
                graphic = graphic == static_cast<int32_t>(game::MapVehicleKind::Cart) ? kCartJob : kWarMachineJob;
                job[kJobFlagOffset] = 4;
                break;
            case kSecondFrameCategory: graphic = 1; break;
            case kThirdFrameCategory: graphic = 10; break;
            default: graphic = 19; break;
            }
            startup::S4R_GfxManager_FileRecordSet(gfx, jobWords, race, graphic, 0, 0, 0, 0);
            if (!takeJob())
                return;
            ReadWordHeader(*this, data);
            if (!HotSpotInside(*this)) {
                ClearPictureSize(*this);
                return;
            }
            ReadHalfSizeFlag(*this, data);
            stream = data + 0xC;
        } else if (category == kResourceCategory) {
            job[kJobFlagOffset] = 0x10;
            startup::S4R_GfxManager_DirectionRecordPair(gfx, jobWords, graphic, 1, 0);
            if (!takeJob())
                return;
            ReadWordHeader(*this, data);
            if (!HotSpotInside(*this)) {
                ClearPictureSize(*this);
                return;
            }
            ReadHalfSizeFlag(*this, data);
            stream = data + 0xC;
        } else if (category == kDecorationCategory) {
            /* 0x48DB04: an object with a byte table of 84 bytes per row from row 0xF8C (guess: allowed per race) */
            const uint8_t *table = OriginalGlobal<const uint8_t *>(0x48DB04);
            if (table == nullptr)
                return;
            if (graphic < 0 || graphic >= 0x53 || race < 0 || race >= 5 || table[84 * (race + 0xF8C) + graphic] == 0 ||
                (allowedRaces & (1u << (race & 31))) == 0) {
                notPlaceable = 1;
                return;
            }
            job[kJobFlagOffset] = 8;
            startup::S4R_GfxManager_FillJobRecord(gfx, job, race, graphic, 1, 0);
            if (!takeJob())
                return;
            ReadWordHeader(*this, data);
            if (!HotSpotInside(*this)) {
                ClearPictureSize(*this);
                return;
            }
            ReadHalfSizeFlag(*this, data);
            stream = data + 0xC;
        } else {
            return;
        }
    }

    if (graphic <= kPointerGraphic) {
        double scale = static_cast<double>(zoom) * static_cast<double>(1.0f / 24.0f);
        if (enlarged != 0)
            scale *= 3.0;
        drawWidth = static_cast<int32_t>(pictureWidth * scale);
        drawHeight = static_cast<int32_t>(pictureHeight * scale);
        if (halfSize != 0) {
            drawWidth /= 2;
            drawHeight /= 2;
        }
        hotSpotX = static_cast<int32_t>(hotSpotX * scale);
        hotSpotY = static_cast<int32_t>(hotSpotY * scale);
    } else {
        int32_t extent = (brushRadius + brushRadius + 1) * zoom;
        drawHeight = extent;
        drawWidth = extent;
        hotSpotY = extent / 2;
        hotSpotX = extent / 2;
        if ((extent & 1) != 0)
            drawWidth = extent + 1;
        RECT client = {};
        GetClientRect(static_cast<HWND>(window), &client);
        if (client.right * 1.5 < drawWidth && client.bottom * 1.5 < drawHeight) {
            tooLarge = 1;
            ::editor::imports::gfxengine::SolidColorFillGuiSurface()(GfxEngine(), kSurface, 0, 0, 0xFF);
            return;
        }
    }
    if (drawHeight <= 1)
        return;

    if (graphic > kPointerGraphic) {
        hotSpotX = size * zoom;
        hotSpotY = hotSpotX / 2;
        void *engine = GfxEngine();
        if (engine == nullptr)
            return;
        ::editor::imports::gfxengine::SolidColorFillGuiSurface()(engine, kSurface, 0, 0, 0xFF);
        DrawOutline(zoom, size);
        ::editor::imports::gfxengine::SetGuiSurfacePosition()(GfxEngine(), kSurface, mouseX - hotSpotX, mouseY - hotSpotY);
        return;
    }

    /* unpack: a byte of 2 or more is a palette index; 0 or 1 is followed by a count of transparent pixels, and a count of
     * 0 ends the picture. A row is width + 1 pixels; what goes beyond counts for the next row. */
    uint16_t *out = pixels;
    int32_t column = 0;
    int32_t row = 0;
    if (pictureHeight > 0) {
        do {
            while (column <= pictureWidth) {
                uint8_t command = *stream++;
                if (command >= 2) {
                    *out++ = palette[command];
                    ++column;
                    continue;
                }
                int32_t count = *stream++;
                if (count == 0) {
                    row = 0xFFFA;
                    break;
                }
                for (int32_t i = 0; i < count; ++i)
                    *out++ = kTransparentPixel;
                column += count;
            }
            ++row;
            column -= pictureWidth;
        } while (row < pictureHeight);
    }
    while (column <= pictureWidth) {
        *out++ = kTransparentPixel;
        ++column;
    }

    void *engine = GfxEngine();
    if (engine == nullptr)
        return;
    ::editor::imports::gfxengine::SolidColorFillGuiSurface()(engine, kSurface, 0, 0, 0xFF);
    uint32_t pitch = 0;
    uint16_t *surface = ::editor::imports::gfxengine::BeginWriteToSurface()(GfxEngine(), kSurface, &pitch);
    if (surface == nullptr)
        return;
    BlitRequest request;
    request.source = reinterpret_cast<const uint8_t *>(pixels);
    request.destination = reinterpret_cast<uint8_t *>(surface);
    request.sourcePitch = pictureWidth;
    request.sourceWidth = pictureWidth;
    request.sourceHeight = pictureHeight;
    request.destinationPitch = static_cast<int32_t>(pitch >> 1);
    request.destinationWidth = drawWidth;
    request.destinationHeight = drawHeight;
    request.destinationX = 0;
    request.destinationY = 0;
    request.clipLeft = 0;
    request.clipTop = 0;
    request.clipRight = drawWidth;
    request.clipBottom = drawHeight;
    if (drawGrey != 0)
        blitter->BlitGreyPicture(request);
    else
        blitter->BlitPicture(request);
    ::editor::imports::gfxengine::EndWriteToSurface()(GfxEngine(), kSurface);
    ::editor::imports::gfxengine::SetGuiSurfacePosition()(GfxEngine(), kSurface, mouseX - hotSpotX, mouseY - hotSpotY);
}

/* 0x429B90 */
void CursorPreview::DrawOutline(int32_t zoom, int32_t size) {
    if (notPlaceable != 0 || tooLarge != 0 || GfxInhibited() != 0)
        return;
    void *engine = GfxEngine();
    if (engine == nullptr)
        return;
    ::editor::imports::gfxengine::SolidColorFillGuiSurface()(engine, kSurface, 0, 0, 0xFF);
    int32_t extent = static_cast<int32_t>(static_cast<uint32_t>(zoom) * static_cast<uint32_t>(size) * 2u);
    if (static_cast<uint32_t>(extent) > 0x400) {
        tooLarge = 1;
        return;
    }
    LOGBRUSH brush;
    brush.lbStyle = BS_SOLID;
    brush.lbColor = 0xFFFFFF;
    brush.lbHatch = 0;
    HPEN pen = ExtCreatePen(PS_GEOMETRIC, 3, &brush, 0, nullptr);
    if (pen == nullptr)
        return;
    outlineStarted = 1;
    HDC context;
    /* bug of the original kept: the pen is never deleted */
    if (!::editor::imports::gfxengine::GetGuiSurfaceDc()(GfxEngine(), kSurface, &context))
        return;
    HGDIOBJ previous = SelectObject(context, pen);
    int32_t quarter = extent / 4;
    int32_t threeQuarters = extent * 3 / 4;
    int32_t bottom = extent / 2 - 1;
    MoveToEx(context, 1, quarter, nullptr);
    LineTo(context, quarter, 1);
    LineTo(context, threeQuarters, 1);
    LineTo(context, extent - 1, quarter);
    LineTo(context, threeQuarters, bottom);
    LineTo(context, quarter, bottom);
    LineTo(context, 1, quarter);
    SelectObject(context, previous);
    ::editor::imports::gfxengine::ReleaseGuiSurfaceDc()(GfxEngine(), kSurface, context);
    ::editor::imports::gfxengine::SetGuiSurfacePosition()(GfxEngine(), kSurface, mouseX - hotSpotX, mouseY - hotSpotY);
}

CursorPreview *CC_THISCALL S4R_CursorPreview_Construct(CursorPreview *self, void *window, int32_t brushRadius, int32_t graphic,
                                                       uint32_t allowedRaces, int32_t category, int32_t race, int32_t zoom) {
    return self->Construct(window, brushRadius, graphic, allowedRaces, category, race, zoom);
}

void CC_THISCALL S4R_CursorPreview_Draw(CursorPreview *self, void *window, int32_t size, int32_t graphic,
                                        uint32_t allowedRaces, int32_t category, int32_t race, int32_t zoom, int32_t reuse) {
    self->Draw(window, size, graphic, allowedRaces, category, race, zoom, reuse);
}

void CC_THISCALL S4R_CursorPreview_DrawOutline(CursorPreview *self, int32_t zoom, int32_t size) {
    self->DrawOutline(zoom, size);
}

} // namespace views
} // namespace editor
