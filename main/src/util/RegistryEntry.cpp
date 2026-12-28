/* util/RegistryEntry.cpp - 0x495E60 (thiscall, one stack argument; ret 4): the constructor of RegistryEntry, listing order:
 *   [this] = 0x5D6AE0; [this+4] = key; holder = S4R_RegistryHolder_Get() (0x59B3D0); the vector at holder+4 gets this at its end
 *   (VC6 _Insert_n with count 1, which is msvc6::Vector::PushBack); eax = this.
 */
#include "engine/ExeImage.hpp"
#include "util/RegistryEntry.hpp"
#include "util/StaticRegistry.hpp"

/* hook entry of 0x495E60 */
util::RegistryEntry *CC_THISCALL S4R_RegistryEntry_Ctor_495E60(util::RegistryEntry *self, uint32_t key)
{
    self->vtable = reinterpret_cast<const void *>(EXE_ADDRESS(0x005D6AE0u));
    self->key = key;

    util::RegistryHolder *holder = reinterpret_cast<util::RegistryHolder *>(util::S4R_RegistryHolder_Get());
    void *entry = self;
    holder->vec->PushBack(entry);

    S4R_NO_TAIL_JUMP();
    return self;
}
