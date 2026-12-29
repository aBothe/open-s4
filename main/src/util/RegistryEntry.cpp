/* util/RegistryEntry.cpp - the constructor of RegistryEntry (0x495E60), listing order:
 *   [this] = vptr; [this+4] = key; holder = S4R_RegistryHolder_Get() (0x59B3D0); the vector at holder+4 gets this at its end
 *   (VC6 _Insert_n with count 1, which is msvc6::Vector::PushBack).
 */
#include "util/RegistryEntry.hpp"
#include "util/StaticRegistry.hpp"

namespace util {

RegistryEntry::RegistryEntry(uint32_t entryKey) : key(entryKey)
{
    RegistryHolder *holder = reinterpret_cast<RegistryHolder *>(S4R_RegistryHolder_Get());
    void *entry = this;
    holder->vec->PushBack(entry);
}

}
