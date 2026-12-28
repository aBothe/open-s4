/* game/objects/CHive_ConstructCopy_Sweep13.cpp - the copy constructor of CHive (0x410C80, sweep 13).
 *
 * 0x410C80 (thiscall, four arguments: the source and three words; ret 0x10; returns this). The base constructor 0x40D770 (thiscall,
 * four arguments, ret 0x10) is called by address with the four arguments in their order. The fields are the byte, word and dword
 * offsets that CHive::Dump reads (the hive's own members are not named yet), so they are written as bytes here.
 */
#include "engine/ExeImage.hpp"
#include "game/objects/CHive.hpp"

namespace game::simulation {

/* 0x410C80 (thiscall, four arguments; ret 0x10; returns this) */
CHive *CHive::ConstructCopy(const CHive *source, uint32_t baseArgument2, uint32_t baseArgument3, uint32_t baseArgument4)
{
    ((void *(CC_THISCALL *)(void *, const void *, uint32_t, uint32_t, uint32_t))EXE_ADDRESS(0x0040D770))(
        this, source, baseArgument2, baseArgument3, baseArgument4);

    uint8_t *self = reinterpret_cast<uint8_t *>(this);
    const uint8_t *from = reinterpret_cast<const uint8_t *>(source);

    *reinterpret_cast<uint32_t *>(self + 0x4C) = 0;
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C27C4));
    self[0x49] = from[0x49];
    *reinterpret_cast<uint16_t *>(self + 0x26) = *reinterpret_cast<const uint16_t *>(from + 0x26);
    self[0x4A] = from[0x4A];
    *reinterpret_cast<uint32_t *>(self + 0x50) = *reinterpret_cast<const uint32_t *>(from + 0x50);
    self[0x24] = from[0x24];
    self[0x48] = 1;
    return this;
}

}  // namespace game::simulation

game::simulation::CHive *CC_THISCALL S4R_CHive_ConstructCopy(game::simulation::CHive *self, const game::simulation::CHive *source, uint32_t baseArgument2, uint32_t baseArgument3, uint32_t baseArgument4)
{
    game::simulation::CHive *result = self->ConstructCopy(source, baseArgument2, baseArgument3, baseArgument4);
    S4R_NO_TAIL_JUMP();
    return result;
}
