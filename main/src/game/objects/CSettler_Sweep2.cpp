/* game/objects/CSettler_Sweep2.cpp - three small CSettler methods of the sweep 2 (see CSettler.hpp). The owner class is a guess from
 * the neighbouring settler methods. */
#include "engine/ExeImage.hpp"
#include "game/objects/CSettler.hpp"

namespace game::simulation {

/* 0x4546F0 (thiscall, one stack argument; ret 4): ret 4. The argument is not read. */
void CSettler::NoOpWithOneArgument(uint32_t unusedA)
{
    (void)unusedA;
}

/* 0x454770 (thiscall, no arguments; ret 0): mov ecx, [ecx+0x64]; push 3; call 0x459770; ret. The role at +0x64 gets the
 * argument 3 through the callee 0x459770 (thiscall, one argument, ret 4), which is called by its original address. */
void CSettler::ForwardToRoleWithArgument3()
{
    reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(EXE_ADDRESS(0x00459770))(role, 3u);
}

/* 0x454780 (thiscall, no arguments; ret 0): mov ecx, [ecx+0x64]; push 4; call 0x459770; ret. As the function above with 4. */
void CSettler::ForwardToRoleWithArgument4()
{
    reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(EXE_ADDRESS(0x00459770))(role, 4u);
}

}

void CC_THISCALL S4R_CSettler_NoOpWithOneArgument(game::simulation::CSettler *self, uint32_t unusedA)
{
    self->NoOpWithOneArgument(unusedA);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CSettler_ForwardToRoleWithArgument3(game::simulation::CSettler *self)
{
    self->ForwardToRoleWithArgument3();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CSettler_ForwardToRoleWithArgument4(game::simulation::CSettler *self)
{
    self->ForwardToRoleWithArgument4();
    S4R_NO_TAIL_JUMP();
}
