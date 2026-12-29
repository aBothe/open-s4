/* game/objects/CHive_ConstructCopy_Sweep13.cpp - the copy constructor of CHive (0x410C80, sweep 13).
 *
 * 0x410C80 (thiscall, four arguments: the source and three words; ret 0x10; returns this). The base constructor 0x40D770
 * gets the four arguments in their order (the source as its record, then the id, x and y).
 */
#include "game/objects/CHive.hpp"

namespace game::simulation {

/* 0x410C80 */
CHive::CHive(const CHive *source, uint32_t baseArgument2, uint32_t baseArgument3, uint32_t baseArgument4)
    : SequencedDecoObject(reinterpret_cast<const uint8_t *>(source), static_cast<int>(baseArgument2),
                          static_cast<int>(baseArgument3), static_cast<int>(baseArgument4))
{
    growthCounter = 0;
    stage = source->stage;
    graphicsJob = source->graphicsJob;
    frameCount = source->frameCount;
    countdown = source->countdown;
    animationFrame = source->animationFrame;
    playingForward = 1;
}

}  // namespace game::simulation

game::simulation::CHive *CC_THISCALL S4R_CHive_ConstructCopy(game::simulation::CHive *self, const game::simulation::CHive *source, uint32_t baseArgument2, uint32_t baseArgument3, uint32_t baseArgument4)
{
    game::simulation::CHive *result = ::new (static_cast<void *>(self)) game::simulation::CHive(source, baseArgument2, baseArgument3, baseArgument4);
    S4R_NO_TAIL_JUMP();
    return result;
}
