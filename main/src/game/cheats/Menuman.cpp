/* game/cheats/Menuman.cpp - not in the original: the menuman (Menuman.hpp) */
#include "game/cheats/Menuman.hpp"

#if S4R_NON_ORIGINAL_CHEATS

#include "game/objects/CSettler.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "engine/IGfxEngine.hpp"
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

void Menuman::FillImage(const simulation::CSettler &settler, uint32_t frame, uint32_t jobFrames, uintptr_t *out)
{
    const int direction = static_cast<uint8_t>(settler.heading) % kDirectionCount;
    /* frame 0 stands; the others are the walk, stretched over the frames of the pioneer's job */
    int image = 0;
    if (settler.action == EntityAction::Walk && jobFrames != 0)
        image = static_cast<int>(frame % jobFrames * kWalkFrameCount / jobFrames);
    out[0] = reinterpret_cast<uintptr_t>(kImages + kImageOffsets[direction * kWalkFrameCount + image]);
    out[1] = reinterpret_cast<uintptr_t>(Palette());
}

}

#endif
