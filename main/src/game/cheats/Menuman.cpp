/* game/cheats/Menuman.cpp - not in the original: the menuman (Menuman.hpp) */
#include "game/cheats/Menuman.hpp"

#if S4R_NON_ORIGINAL_CHEATS

#include "game/objects/CSettler.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/GuiDialog.hpp"
#include "engine/guiengine/GuiExtraFigure.hpp"
#include "game/GuiPercentRow.hpp"
#include "resources/CGfxManager.hpp"

namespace game::cheats {

namespace {

#include "game/cheats/MenumanSprites.inc"

/* a settler palette as the draws read it: 192 colours of the settler and a row of 32 for each of the eight players, in
   the format of the engine's sprites. The menuman has no player colours. */
constexpr int kPaletteSize = 192 + 8 * 32;

const uint16_t *Palette()
{
    static uint16_t palette[kPaletteSize];
    static int format; /* 0: not filled yet */
    /* the hardware sprite cache has alpha: ARGB4444 (the game's .p24 palettes), else the surface's 565 or 555 */
    const int wanted = engine::IGfxEngine::Current()->Use4444Palettes() ? 4444
                       : resources::CGfxManager::Current()->m_highColor != 0 ? 565
                                                                             : 555;
    if (format != wanted) {
        format = wanted;
        int index = kFirstColour;
        for (const auto &colour : kColours) {
            const unsigned red = colour[0], green = colour[1], blue = colour[2];
            unsigned value = 0xF000u | (red >> 4) << 8 | (green >> 4) << 4 | blue >> 4;
            if (wanted == 565)
                value = (red >> 3) << 11 | (green >> 2) << 5 | blue >> 3;
            else if (wanted == 555)
                value = (red >> 3) << 10 | (green >> 3) << 5 | blue >> 3;
            palette[index++] = static_cast<uint16_t>(value);
        }
    }
    return palette;
}

/* the specialist panel (dialog 0x2C): the figure takes the free third place of the second row; the count and the bar are
   those of the pioneer's row, moved there */
constexpr int kPioneerCountControl = 0x5B2;
constexpr int kPioneerBarControl = 0x5B8;
constexpr int kPanelShiftX = 120;
constexpr int kPanelLeft = 139, kPanelTop = 124;
constexpr int kPanelWidth = 30, kPanelHeight = 47; /* of the panel's figures */
constexpr int kPanelFigureHeight = 42;
constexpr int kPanelDirection = 2;                 /* south-west (facing left), standing */

/* the standing image in the style of the panel's figures: a dark edge on the left, a light one below and to the right. The
   ground shadow is left out. */
const uint16_t *PanelFigure()
{
    static uint16_t figure[kPanelWidth * kPanelHeight];
    static bool filled;
    if (filled)
        return figure;
    filled = true;

    constexpr int kSide = 72; /* larger than any image */
    static uint8_t image[kSide][kSide];
    const uint8_t *data = kImages + kImageOffsets[kPanelDirection * kWalkFrameCount];
    const int width = data[0];
    data += 8;
    int x = 0, y = 0;
    int left = kSide, top = kSide, right = 0, bottom = 0;
    for (;;) {
        const uint8_t value = *data++;
        if (value >= kFirstColour) {
            image[y][x] = value;
            left = x < left ? x : left;
            right = x > right ? x : right;
            top = y < top ? y : top;
            bottom = y > bottom ? y : bottom;
            ++x;
        } else {
            const uint8_t run = *data++;
            if (value == 1 && run == 0)
                break;
            x += run;
        }
        if (x >= width) {
            x = 0;
            ++y;
        }
    }

    /* scaled down to the height of the other figures: each pixel takes the colours of the image pixels it covers, and is
       opaque when at least half of them are */
    const int sourceWidth = right - left + 1, sourceHeight = bottom - top + 1;
    const int shownWidth = (sourceWidth * kPanelFigureHeight + sourceHeight / 2) / sourceHeight;
    struct Colour {
        unsigned red, green, blue;
        bool opaque;
    };
    const auto at = [&](int column, int row) -> Colour {
        const int shownX = column - (kPanelWidth - shownWidth) / 2;
        const int shownY = row - (kPanelHeight - 2 - kPanelFigureHeight);
        if (shownX < 0 || shownX >= shownWidth || shownY < 0 || shownY >= kPanelFigureHeight)
            return {0, 0, 0, false};
        const int firstX = left + shownX * sourceWidth / shownWidth;
        const int endX = left + ((shownX + 1) * sourceWidth + shownWidth - 1) / shownWidth;
        const int firstY = top + shownY * sourceHeight / kPanelFigureHeight;
        const int endY = top + ((shownY + 1) * sourceHeight + kPanelFigureHeight - 1) / kPanelFigureHeight;
        unsigned red = 0, green = 0, blue = 0, count = 0;
        for (int imageY = firstY; imageY < endY; ++imageY) {
            for (int imageX = firstX; imageX < endX; ++imageX) {
                if (const int index = image[imageY][imageX]) {
                    const auto &rgb = kColours[index - kFirstColour];
                    red += rgb[0];
                    green += rgb[1];
                    blue += rgb[2];
                    ++count;
                }
            }
        }
        if (count * 2 < static_cast<unsigned>((endX - firstX) * (endY - firstY)))
            return {0, 0, 0, false};
        return {red / count, green / count, blue / count, true};
    };
    const bool highColor = resources::CGfxManager::Current()->m_highColor != 0;
    const auto pixel = [highColor](unsigned red, unsigned green, unsigned blue) {
        return static_cast<uint16_t>(highColor ? (red >> 3) << 11 | (green >> 2) << 5 | blue >> 3
                                               : (red >> 3) << 10 | (green >> 3) << 5 | blue >> 3);
    };
    for (int row = 0; row < kPanelHeight; ++row) {
        for (int column = 0; column < kPanelWidth; ++column) {
            uint16_t colour = 0;
            const Colour own = at(column, row);
            if (own.opaque)
                colour = pixel(own.red, own.green, own.blue);
            else if (at(column + 1, row).opaque || at(column + 2, row).opaque || at(column + 3, row).opaque)
                colour = pixel(16, 16, 8);
            else if (at(column - 1, row).opaque || at(column, row - 1).opaque || at(column - 1, row - 1).opaque)
                colour = pixel(192, 176, 128);
            figure[row * kPanelWidth + column] = colour;
        }
    }
    return figure;
}

roles::settlers::CPioneerRole &RoleOf(const simulation::CSettler &settler)
{
    return *static_cast<roles::settlers::CPioneerRole *>(settler.role);
}

} /* namespace */

bool Menuman::IsMenuman(const simulation::ObjectBase &object)
{
    if (object.kind != simulation::ObjectKind::Settler || object.settlerKind != simulation::SettlerKind::Pioneer)
        return false;
    const auto &settler = static_cast<const simulation::CSettler &>(object);
    return settler.role != nullptr &&
           settler.role->CallRoleId() == static_cast<int>(roles::SettlerRoleId::PIONEER) &&
           RoleOf(settler).workPlaceX == kMark;
}

uint32_t Menuman::Spawn(int x, int y, int player)
{
    /* count 0: the AI manager is not told */
    const uint32_t id = simulation::CSettlers::Instance().AddSettler(
        static_cast<unsigned>(x), static_cast<unsigned>(y), static_cast<unsigned>(player),
        static_cast<unsigned>(simulation::SettlerKind::Pioneer), 0);
    if (id != 0)
        RoleOf(*static_cast<simulation::CSettler *>(simulation::CObjectList::Instance()[id])).workPlaceX = kMark;
    return id;
}

void Menuman::ShowInSpecialistPanel(const GuiPercentRow &row)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    const uint32_t part = static_cast<uint32_t>(row.part);
    const uint32_t sum = part + static_cast<uint32_t>(row.rest);
    const engine::guiengine::GuiExtraFigure figure = {
        PanelFigure(), kPanelLeft, kPanelTop, kPanelWidth, kPanelHeight, kPioneerCountControl, kPioneerBarControl,
        kPanelShiftX, row.count, sum != 0 ? static_cast<int32_t>(part * 100u / sum) : 0};
    gui->SetExtraFigure(engine::GuiDialog::Dialog2C, figure);
}

void Menuman::FillImage(const simulation::CSettler &settler, uint32_t frame, uint32_t jobFrames, uintptr_t *out)
{
    const int direction = static_cast<uint8_t>(settler.heading) % kDirectionCount;
    /* frame 0 stands; the others are the walk, stretched over the frames of the pioneer's job and run through twice in
       them, to keep pace with the steps */
    int image = 0;
    if (settler.action == EntityAction::Walk && jobFrames != 0)
        image = static_cast<int>(frame * 2 % jobFrames * kWalkFrameCount / jobFrames);
    out[0] = reinterpret_cast<uintptr_t>(kImages + kImageOffsets[direction * kWalkFrameCount + image]);
    out[1] = reinterpret_cast<uintptr_t>(Palette());
}

}

#endif
