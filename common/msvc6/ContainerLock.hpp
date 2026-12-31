/* msvc6/ContainerLock.hpp - the one recursive lock of the program around the data that its containers share between
 * threads (the nil nodes of the maps and their reference counts), as std::_Lockit of MSVCP60 was. It needs no
 * initialisation, so the static initialisers can take it. */
#ifndef S4R_MSVC6_CONTAINERLOCK_HPP
#define S4R_MSVC6_CONTAINERLOCK_HPP

#include "Win32Imports.h"

namespace msvc6 {

class ContainerLock {
public:
    static void Enter()
    {
        const uint32_t thread = ThreadId();
        if (__atomic_load_n(&owner_, __ATOMIC_RELAXED) != thread) {
            uint32_t free = 0;
            while (!__atomic_compare_exchange_n(&owner_, &free, thread, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
                winapi::kernel32::Sleep(1);
                free = 0;
            }
        }
        ++depth_;
    }

    static void Leave()
    {
        if (--depth_ == 0)
            __atomic_store_n(&owner_, 0u, __ATOMIC_RELEASE);
    }

private:
    /* the thread id of the thread block (never 0) */
    static uint32_t ThreadId() { return static_cast<uint32_t>(__readfsdword(0x24)); }

    static inline uint32_t owner_ = 0;
    static inline uint32_t depth_ = 0;
};

}

#endif
