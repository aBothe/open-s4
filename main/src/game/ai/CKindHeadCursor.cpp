/**
 * @file CKindHeadCursor.cpp
 * @brief CKindHeadCursor (CKindHeadCursor.hpp): the two Next functions 0x50BDD0 and 0x50C0A0.
 */
#include "msvc6.h"
#include "game/ai/CKindHeadCursor.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/KindHeadTable.hpp"
#include "game/simulation/CSettlers.hpp"

using game::simulation::ObjectFlags;

namespace game::ai {

namespace {

/* the next id of an object's chain: the word at +0x2A (MovingEntity::nextListId; a building's nextInList is the same word) */
uint32_t ChainNext(uint32_t id)
{
    return static_cast<const game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id])->nextListId;
}

/* the word table at 0x732058, index kind + 6 * player: the list head of the kind of the player (0 when none) */
uint32_t WordHead(uint32_t player, uint32_t kind)
{
    return game::simulation::KindHeadTable::Head(kind, player);
}

} /* namespace */

/* the shared walk of 0x50BDD0 and 0x50C0A0. The chain of found is stepped first; when it ends, the value counts up (past kindLimit
   the base Advance moves the player and the value restarts at kind; when Advance has no player left the result is 0) and the first
   object of the value is headOf(player, value). A found object with 0x4000000 (OutOfAction) set is passed over. */
template <typename HeadOf>
uint32_t CKindHeadCursor::NextWith(HeadOf headOf)
{
    for (;;) {
        found = ChainNext(found);
        if (found == 0) {
            for (;;) {
                ++value;
                if (static_cast<int32_t>(value) > static_cast<int32_t>(kindLimit)) {
                    if (Advance() == 0)
                        return 0;
                    value = kind;
                }
                found = headOf(index, value);
                if (found != 0)
                    break;
            }
        }
        if (found == 0)
            return 0;
        if (game::simulation::CObjectList::Instance()[found]->HasNoFlag(ObjectFlags::OutOfAction))
            return found;
    }
}

/* 0x50BDD0 (thiscall; ret 0): NextSettler. See the header. */
uint32_t CKindHeadCursor::NextSettler()
{
    return NextWith([](uint32_t p, uint32_t k) {
        return game::simulation::CSettlers::Instance().Lookup(p, k);
    });
}

/* 0x50C0A0 (thiscall; ret 0): NextWordHead. See the header. */
uint32_t CKindHeadCursor::NextWordHead()
{
    return NextWith([](uint32_t p, uint32_t k) { return WordHead(p, k); });
}

/* 0x50BD90 (thiscall; ret 0): BeginSettler. See the header. The player (index) is read after Start has set it. */
uint32_t CKindHeadCursor::BeginSettler()
{
    if (Start() == 0) {
        value = 0;
        found = 0;
        return 0;
    }
    value = kind;
    found = game::simulation::CSettlers::Instance().Lookup(static_cast<uint32_t>(index), value);
    if (found != 0)
        return found;
    return NextSettler();
}

/* 0x50C060 (thiscall; ret 0): BeginWordHead. See the header. */
uint32_t CKindHeadCursor::BeginWordHead()
{
    if (Start() == 0) {
        value = 0;
        found = 0;
        return 0;
    }
    value = kind;
    found = WordHead(static_cast<uint32_t>(index), value);
    if (found != 0)
        return found;
    return NextWordHead();
}

} /* namespace game::ai */

uint32_t CC_THISCALL S4R_CKindHeadCursor_NextSettler(game::ai::CKindHeadCursor *self)
{
    const uint32_t result = self->NextSettler();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CKindHeadCursor_NextWordHead(game::ai::CKindHeadCursor *self)
{
    const uint32_t result = self->NextWordHead();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CKindHeadCursor_BeginSettler(game::ai::CKindHeadCursor *self)
{
    const uint32_t result = self->BeginSettler();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CKindHeadCursor_BeginWordHead(game::ai::CKindHeadCursor *self)
{
    const uint32_t result = self->BeginWordHead();
    S4R_NO_TAIL_JUMP();
    return result;
}
