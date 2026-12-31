/*
 * ObjectDrawSlot2.cpp - GfxEngine.dll 0x18C1EF70, a software object draw (slot 2 of ObjectProcs).
 *
 * The draw makes up to five record passes, in this order (each skipped when its record is missing or off the clip):
 *  1. The main record (obj->stream, header from the stream, pixels from obj->record). Its source row is the
 *     384-byte copy of obj->record scaled by PixelShade::Scale with shadeFactor. Unless the shade is 0 or 0xFFFF, the row is
 *     drawn twice (DrawMain): pass A (clip window rowB..SurfaceMax, yLimit = the bottom row) and pass B (dithered,
 *     window rowA..rowB, yLimit = the top row); the rows are the object's height scaled by the shade.
 *     With shade 0 or 0xFFFF the record is drawn once, unscaled (SurfaceMin..SurfaceMax).
 *  2. The overlay record (obj->overlayStream), its row obj->overlayRow scaled by shadeFactor, drawn once (DrawOverlay).
 *  3-5. The table records SecondRecord(obj->tableC / tableB / tableA), drawn once from the global row RawSourceRow()
 *     (DrawTable).
 * The result is 1, or 0 when obj->record is NULL (nothing is written then).
 *
 * The record header is 12 bytes: word 0 = source columns, word 1 = source rows (both index the size table),
 * word 2 and word 3 = the x and y offsets, scaled by OffsetScale() into pixels (ScaleRound). The stream starts 12
 * bytes into the record. The stream format and the pass loops are in ObjectDrawBlit.cpp.
 *
 * GUESS: the names of the passes (A/B, overlay, table) and of the fields of DrawObject.
 * The 0x18CB7Dxx globals of the listing are members of ObjectDrawBlit and the stack copies of the draw are locals.
 */
#include <stdint.h>
#include <string.h>
#include "msvc6.h"
#include "engine/gfxengine/PixelShade.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawBlit.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot2.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

using Header = ObjectDrawSlot2::Header;
using Place = ObjectDrawSlot2::Place;
using DrawObject = ObjectDrawSlot2::DrawObject;

/* 32-bit add as the listing does it (wraps, no trap) */
int32_t Add32(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

/* fild / fmul / fistp qword: the value times the float factor, rounded by the FPU's mode; the low dword is used */
int32_t ScaleRound(int32_t value, const float &scale)
{
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(scale));
    return static_cast<int32_t>(__builtin_llrint(static_cast<double>(product)));
}

/* fld / fmul / fistp qword of two float factors (the row step of the scaled rows) */
int32_t ScaleProduct(const float &a, const float &b)
{
    const float product = static_cast<float>(static_cast<double>(a) * static_cast<double>(b));
    return static_cast<int32_t>(__builtin_llrint(static_cast<double>(product)));
}

/* the record word at p (little-endian, zero-extended as mov ax / mov cx / mov dx do) */
uint16_t Word(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

Header ReadHeader(const uint8_t *record)
{
    Header h;
    h.cols = Word(record);
    h.rows = Word(record + 2);
    h.xOffset = Word(record + 4);
    h.yOffset = Word(record + 6);
    return h;
}

/* the position of a header on the surface: x - round(xOffset << 16 * scale), as sar 16 (listing 18C1F036..18C1F072) */
Place Locate(const Header &h, int32_t x, int32_t y)
{
    const int32_t xShift = ScaleRound(static_cast<int32_t>(static_cast<uint32_t>(h.xOffset) << 16),
                                      ObjectDrawGlobals::OffsetScale());
    const int32_t yShift = ScaleRound(static_cast<int32_t>(static_cast<uint32_t>(h.yOffset) << 16),
                                      ObjectDrawGlobals::OffsetScale());
    Place p;
    p.cols = h.cols;
    p.rows = h.rows;
    p.left = static_cast<int32_t>(static_cast<uint32_t>(x) - static_cast<uint32_t>(xShift)) >> 16;
    p.top = static_cast<int32_t>(static_cast<uint32_t>(y) - static_cast<uint32_t>(yShift)) >> 16;
    p.width = ObjectDrawGlobals::Sizes()[h.cols];
    p.height = ObjectDrawGlobals::Sizes()[h.rows];
    return p;
}

/* the test every record draw makes before its passes (its checks end in the next draw, not in the result) */
bool Visible(const Place &p)
{
    if (p.left > ObjectDrawGlobals::ClipRight())
        return false;
    if (p.top > ObjectDrawGlobals::ClipBottom())
        return false;
    if (Add32(p.left, p.width) < ObjectDrawGlobals::ClipLeft())
        return false;
    if (Add32(p.top, p.height) < 0)
        return false;
    return true;
}

/* one pass: its own row and clip tests (the first ones of the pass listing), then the blitter over the record */
void DrawPass(const Place &p, const uint8_t *stream, uint16_t *row, int32_t clipMin, int32_t clipMax, int32_t yLimit,
              bool dither)
{
    if (p.top >= ObjectDrawGlobals::ClipBottom())
        return;
    if (Add32(p.top, p.height) < 0)
        return;
    const bool clipped = p.left < 0 || Add32(p.left, p.width) >= ObjectDrawGlobals::ClipRight();
    if (clipped && (p.left >= ObjectDrawGlobals::ClipRight() || Add32(p.left, p.width) < 0))
        return;

    ObjectDrawBlit blit = {};
    blit.clipped = clipped;
    blit.dither = dither;
    blit.ditherMask = ObjectDrawGlobals::DitherMask();
    blit.rowBuf = row;
    blit.srcCols = p.cols;
    blit.step = *ObjectDrawGlobals::Step();
    blit.fracStart = ObjectDrawGlobals::FracStart();
    blit.pitch = ObjectDrawGlobals::Pitch();
    blit.rowBytes = ObjectDrawGlobals::RowBytes();
    blit.clipMin = clipMin;
    blit.clipMax = clipMax;
    blit.yLimit = yLimit;
    blit.yRow = p.top;

    /* the byte in front of the first row, then the first pixel (two bytes per pixel) */
    blit.rowBase = ObjectDrawGlobals::SurfaceBase() + (uint32_t)(p.top - 1) * (uint32_t)blit.pitch;
    blit.dst = blit.rowBase + (uint32_t)p.left * 2;
    blit.savedDst = blit.dst;
    blit.in = stream;
    blit.savedIn = stream;
    blit.savedRowOfs = 0;
    blit.savedCols = p.cols;
    blit.savedAccOfs = blit.fracStart;
    blit.savedAcc = blit.fracStart;
    blit.Execute();
}

/* the main record: the copies the listing makes of obj->record, the scale of the row, then the two scaled passes
 * (or the one unscaled pass when the shade is 0 or 0xFFFF) */
void DrawMain(DrawObject *obj, const uint8_t *stream, uint32_t shadeFactor, int32_t x, int32_t y, uint32_t shade)
{
    /* rep movsd 0x60 dwords of the record, then one palette row and one record row of 64 bytes */
    const uint32_t palette = obj->paletteIndex;
    memcpy(ObjectDrawGlobals::ScaleSource(), obj->record, 0x60 * 4);
    memcpy(ObjectDrawGlobals::PaletteCopy(), ObjectDrawGlobals::PaletteRow(palette), 64);
    memcpy(ObjectDrawGlobals::RecordCopy(), obj->record + (palette + 8u) * 64u, 64);

    uint16_t *row = reinterpret_cast<uint16_t *>(ObjectDrawGlobals::ScaleSource());
    engine::gfxengine::PixelShade::Scale(&row, (int32_t)shadeFactor);

    const Header h = ReadHeader(stream);
    const Place p = Locate(h, x, y);
    const uint8_t *in = stream + 12;

    if (shade == 0 || shade == 0xFFFFu) {
        if (!Visible(p))
            return;
        DrawPass(p, in, row, ObjectDrawGlobals::SurfaceMin(), ObjectDrawGlobals::SurfaceMax(), 0, false);
        return;
    }

    /* the rows of the object: its height times the shade, in row steps of RowScale() */
    const float &scale = ObjectDrawGlobals::OffsetScale();
    const int32_t rowStep = ScaleProduct(scale, ObjectDrawGlobals::RowScale());
    const int32_t heightRound = ScaleRound(h.rows, scale);
    const uint32_t heightTimesShade = static_cast<uint32_t>(heightRound) * shade;
    /* mul by 0x80008001, the high dword, then shr 15: about heightTimesShade / 65536 */
    const uint32_t scaledRows = static_cast<uint32_t>(((uint64_t)0x80008001u * heightTimesShade) >> 32) >> 15;
    int32_t yTop = Add32(Add32(p.top, (int32_t)scaledRows), -rowStep);
    int32_t yBottom = Add32(p.top, (int32_t)scaledRows);

    const uint32_t pitch = (uint32_t)ObjectDrawGlobals::Pitch();
    uint32_t rowA = ObjectDrawGlobals::SurfaceBase() + (uint32_t)(yTop - 1) * pitch + (uint32_t)ObjectDrawGlobals::RowBytes();
    uint32_t rowB = rowA + pitch * (uint32_t)rowStep;

    /* the row ends clamped to the surface; the clamp of a row above or below the surface also clamps its Y limit */
    if (rowA < (uint32_t)ObjectDrawGlobals::SurfaceMin()) {
        rowA = (uint32_t)ObjectDrawGlobals::SurfaceMin();
        yTop = 0;
    }
    if (rowA > (uint32_t)ObjectDrawGlobals::SurfaceMax()) {
        rowA = (uint32_t)ObjectDrawGlobals::SurfaceMax();
        yTop = ObjectDrawGlobals::ClipBottom() - 1;
    }
    if (rowB < (uint32_t)ObjectDrawGlobals::SurfaceMin()) {
        rowB = (uint32_t)ObjectDrawGlobals::SurfaceMin();
        yBottom = 0;
    }
    if (rowB > (uint32_t)ObjectDrawGlobals::SurfaceMax()) {
        rowB = (uint32_t)ObjectDrawGlobals::SurfaceMax();
        yBottom = ObjectDrawGlobals::ClipBottom() - 1;
    }

    if (!Visible(p))
        return;
    /* pass A: the window from rowB to the surface's end, dither off */
    DrawPass(p, in, row, (int32_t)rowB, ObjectDrawGlobals::SurfaceMax(), yBottom, false);
    /* pass B: the window from rowA to rowB, the dither mask drops colour columns */
    DrawPass(p, in, row, (int32_t)rowA, (int32_t)rowB, yTop, true);
}

/* the overlay record: its own stream, its row (scaled by shadeFactor) and one pass */
void DrawOverlay(DrawObject *obj, uint32_t shadeFactor, int32_t x, int32_t y)
{
    const uint8_t *stream = obj->overlayStream;
    if (stream == nullptr)
        return;
    obj->overlayStream = nullptr;

    const Header h = ReadHeader(stream);
    const Place p = Locate(h, x, y);
    if (!Visible(p))
        return;

    uint16_t *row = obj->overlayRow;
    engine::gfxengine::PixelShade::Scale(&row, (int32_t)shadeFactor);
    DrawPass(p, stream + 12, row, ObjectDrawGlobals::SurfaceMin(), ObjectDrawGlobals::SurfaceMax(), 0, false);
}

/* a table record: the index byte is cleared, then the record is drawn from the global row, unscaled */
void DrawTable(uint8_t &slot, int32_t x, int32_t y)
{
    const uint32_t index = slot;
    if (index == 0)
        return;
    slot = 0;

    const uint8_t *record = ObjectDrawGlobals::SecondRecord(index);
    const Header h = ReadHeader(record);
    const Place p = Locate(h, x, y);
    if (!Visible(p))
        return;
    DrawPass(p, record + 12, ObjectDrawGlobals::RawSourceRow(), ObjectDrawGlobals::SurfaceMin(),
             ObjectDrawGlobals::SurfaceMax(), 0, false);
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawSlot2::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    DrawObject *obj = reinterpret_cast<DrawObject *>(static_cast<uintptr_t>(info));
    if (obj->record == nullptr)
        return 0;

    const uint32_t shade = obj->shade & 0xFFFFu;
    uint8_t *stream = obj->stream;
    obj->stream = nullptr;
    obj->shade = 0;

    /* without a main stream the listing goes straight to the table draws (18C1EFA8), the overlay stays set */
    if (stream != nullptr) {
        DrawMain(obj, stream, shadeFactor, x, y, shade);
        DrawOverlay(obj, shadeFactor, x, y);
    }
    DrawTable(obj->tableC, x, y);
    DrawTable(obj->tableB, x, y);
    DrawTable(obj->tableA, x, y);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
