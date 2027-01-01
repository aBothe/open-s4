#ifdef S4R_TESTS

#ifndef S4R_AI_ORIGINALBYTES_HPP
#define S4R_AI_ORIGINALBYTES_HPP

#include "msvc6.h"

namespace game::ai {

/* the original's bytes: the five bytes at the hook (a jmp to the rebuilt code) are saved, the original's expected bytes are
   written for the duration of one call to the original, and the saved bytes are put back when this object goes away */
class OriginalBytes {
public:
    OriginalBytes(uintptr_t addr, const uint8_t expected[5]) : m_addr(addr)
    {
        Write(m_saved, nullptr);
        Write(nullptr, expected);
    }
    ~OriginalBytes()
    {
        Write(nullptr, m_saved);
    }
private:
    /* copies the current bytes into save (when not null) and writes put (when not null) */
    void Write(uint8_t *save, const uint8_t *put)
    {
        DWORD old = 0;
        VirtualProtect(reinterpret_cast<LPVOID>(m_addr), 5, PAGE_EXECUTE_READWRITE, &old);
        for (int i = 0; i < 5; ++i) {
            if (save)
                save[i] = *reinterpret_cast<const uint8_t *>(m_addr + i);
            if (put)
                *reinterpret_cast<uint8_t *>(m_addr + i) = put[i];
        }
        VirtualProtect(reinterpret_cast<LPVOID>(m_addr), 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<LPCVOID>(m_addr), 5);
    }
    uintptr_t m_addr;
    uint8_t   m_saved[5] = {0, 0, 0, 0, 0};
};

} /* namespace game::ai */

#endif
#endif
