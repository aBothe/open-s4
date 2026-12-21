/**
 * @file CGoodsStatisticInfo.cpp
 * @brief CGoodsStatisticInfo
 * @details
 *   goods statistic info (0x7946C0, 0x164 bytes): constructor 0x4A91E0, size 0x4A9200 rebuilt. Registered by 0x4AB5A0 (command function 0x4A1760, not rebuilt). NOT RUN.
 */

/* game/info/CGoodsStatisticInfo.cpp - the constructor and the slot 1 size function of CGoodsStatisticInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CGoodsStatisticInfo.hpp"
#include "engine/IEventEngine.hpp"

namespace game::info {

/* 0x004a91e0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7474 at +0. */
void CGoodsStatisticInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007946c4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9200 (virtual slot 1 of CGoodsStatisticInfo, thiscall, ret 0): mov eax, 0x164; ret. */
uint32_t CC_THISCALL S4R_CGoodsStatisticInfo_GetSize(game::info::CGoodsStatisticInfo *self) {
    (void)self;
    return game::info::CGoodsStatisticInfo::kSize;
}

void S4R_CGoodsStatisticInfo_Construct(void) { game::info::CGoodsStatisticInfo::Instance().Construct(); }

/* 0x4A1760: the goods statistic logic command (cdecl; ret 0). See the declaration in CGoodsStatisticInfo.hpp. */
void CC_CDECL S4R_GoodsStatisticCommand4A1760(void *source, uint32_t unused, uint32_t flag, uint32_t eventFlag)
{
    (void)unused;
    uint8_t *const rec = static_cast<uint8_t *>(
        ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))0x005B03B0u)(
            source, 0, reinterpret_cast<const void *>(uintptr_t(0x0062BE80u)), reinterpret_cast<const void *>(uintptr_t(0x00650048u)), 0));
    if (rec == nullptr) {
        S4R_NO_TAIL_JUMP();
        return;
    }
    rec[0x08] = static_cast<uint8_t>(flag);
    if (static_cast<uint8_t>(flag) == 0) {
        const uint32_t player = *reinterpret_cast<const uint32_t *>(uintptr_t(0x007D2080u));
        for (uint32_t k = 1; k < 0x2Bu; ++k) {
            uint8_t *const entry = rec + 0x0Cu + 8u * (k - 1u);
            *reinterpret_cast<uint32_t *>(entry) = k;
            const uint32_t value = ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t))0x004B8F00u)(
                reinterpret_cast<void *>(uintptr_t(0x00795938u)), player, k);
            *reinterpret_cast<uint32_t *>(entry + 4) = value;
        }
    } else {
        void *const cursor = ((void *(CC_CDECL *)())0x004A1E10u)();
        if (cursor != nullptr) {
            for (uint32_t k = 1; k < 0x2Bu; ++k) {
                uint8_t *const entry = rec + 0x0Cu + 8u * (k - 1u);
                *reinterpret_cast<uint32_t *>(entry) = k;
                const uint32_t value = ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t))0x0049D9B0u)(cursor, k, 2u);
                *reinterpret_cast<uint32_t *>(entry + 4) = value;
            }
        } else {
            for (uint32_t k = 1; k < 0x2Bu; ++k) {
                uint8_t *const entry = rec + 0x0Cu + 8u * (k - 1u);
                *reinterpret_cast<uint32_t *>(entry) = k;
                *reinterpret_cast<uint32_t *>(entry + 4) = 0u;
            }
        }
    }
    *reinterpret_cast<uint32_t *>(rec + 0x04u) = 0x20u;
    const unsigned type = static_cast<uint8_t>(eventFlag) != 0 ? 0x25Cu : 0x25Au;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(type, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(rec)));
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4BA690: the refresh of the seven-entry statistic at 0x7949B0 (cdecl, no arguments; ret 0). See the declaration in this header. */
void CC_CDECL S4R_GoodsStatisticRefresh4BA690(void)
{
    ((void(CC_THISCALL *)(void *))0x004A95A0u)(reinterpret_cast<void *>(uintptr_t(0x007949B0u)));
    *reinterpret_cast<uint32_t *>(uintptr_t(0x007949B4u)) = 0x24u;
    uint32_t *entry = reinterpret_cast<uint32_t *>(uintptr_t(0x007949BCu));
    for (uint32_t i = 0; entry < reinterpret_cast<uint32_t *>(uintptr_t(0x00794A10u)); ++i, entry += 3) {
        const uint8_t *const kinds = *reinterpret_cast<const uint8_t *const *>(uintptr_t(0x00A326C0u));
        const uint32_t kind = kinds[0x68u + i];
        entry[-1] = kind;
        const uint32_t count = *reinterpret_cast<const uint32_t *>(uintptr_t(0x007D207Cu));
        const uint32_t *flags = reinterpret_cast<const uint32_t *>(uintptr_t(0x008076E0u));
        for (uint32_t player = 1; player <= count; ++player) {
            const uint32_t value = ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t))0x004B8F30u)(
                reinterpret_cast<void *>(uintptr_t(0x00795938u)), player, kind);
            if (flags[player - 1] == 1u) {
                entry[0] += value;
            } else {
                entry[1] += value;
            }
        }
    }
    const unsigned type = 0x25Au;
    engine::IEventEngine *const events = engine::IEventEngine::Current();
    if (events != nullptr) {
        engine::CEvn_Event ev(type, 0u, 0x007949B0u);
        events->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}
