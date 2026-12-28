/* resources/CTextManager_FillMissingKeys.cpp - CTextManager::FillMissingWithKeyNames (0x4F5580). */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "resources/CTextManager.hpp"

namespace resources {

/* 0x4F5580 (thiscall, no arguments; ret 0; returns the table in eax). For each of the 0xEFC entries that is still null, the entry
   becomes a new copy of "<key>", the key being the config key name of the id: game::CTextMsgHandler::GetKey (0x4F3200, cdecl,
   one argument). It is called by its address here, so that resources does not include a game header. The text is formatted into
   a 0x400-byte buffer (at most 0x3FF characters, with a zero at the end of the buffer), its length is taken, a block of length + 1
   bytes is allocated and stored in the entry, and the text is copied with its terminating zero. A null table gives null. The
   table is returned in eax on every path, as the original leaves it there. */
uint32_t *CTextManager::FillMissingWithKeyNames()
{
    const uint32_t kCount = engine::ForBuild<uint32_t>(0xEFCu, 0xEAAu);
    constexpr uint32_t kBufferBytes = 0x400;
    constexpr uint32_t kMaxFormattedBytes = 0x3FF;

    if (table == nullptr)
        return table;
    char **strings = reinterpret_cast<char **>(table);
    for (uint32_t id = 0; id < kCount; ++id) {
        if (strings[id] != nullptr)
            continue;
        char buffer[kBufferBytes];
        const char *key = ((const char *(CC_CDECL *)(unsigned))EXE_ADDRESS(0x004F3200))(id);
        crt_snprintf(buffer, kMaxFormattedBytes, "<%s>", key);
        buffer[kMaxFormattedBytes] = '\0';
        const uint32_t length = static_cast<uint32_t>(__builtin_strlen(buffer));
        char *const copy = static_cast<char *>(msvc6::OperatorNew(length + 1u));
        strings[id] = copy;
        __builtin_memcpy(copy, buffer, length + 1u);
    }
    return table;
}

}

uint32_t *CC_THISCALL S4R_CTextManager_FillMissingWithKeyNames(resources::CTextManager *self)
{
    uint32_t *const result = self->FillMissingWithKeyNames();
    S4R_NO_TAIL_JUMP();
    return result;
}
