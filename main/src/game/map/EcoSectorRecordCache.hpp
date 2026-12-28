/* game/map/EcoSectorRecordCache.hpp - EcoSectorRecordCache (the name is a guess; the table is the global at 0x86BE04, with the
   search cursor in the dword in front of it at 0x86BE00): the cache of PositionOfEcoSector (0x522DF0). One EcoSectorRecordIndex
   per eco sector id (0x4000 entries, 0x8000 bytes). RebuildSectors (0x520B30) clears the cursor and the table (0x2000 dwords).
   Bug of the original kept: the scan of PositionOfEcoSector stores at the key of any record with a positive eco sector word,
   which can reach 0xFFFF, past the 0x4000 entries. Namespace game::map. */
#ifndef S4R_GAME_MAP_ECOSECTORRECORDCACHE_HPP
#define S4R_GAME_MAP_ECOSECTORRECORDCACHE_HPP

#include "msvc6.h"
#include "game/map/EcoSectorRecordIndex.hpp"

namespace game::map {

class EcoSectorRecordCache {
public:
    /* the addresses in S4_Main.exe: the cursor (a tile record index, 10 .. the record count), then the table */
    static inline const uintptr_t kCursorAddress = EXE_ADDRESS(0x0086BE00);
    static inline const uintptr_t kAddress = EXE_ADDRESS(0x0086BE04);
    static constexpr uint32_t kEntryCount = 0x4000;

    /* the entry of an eco sector id; the caller checks the id, as the original does */
    static EcoSectorRecordIndex &At(uint32_t id) { return reinterpret_cast<EcoSectorRecordIndex *>(kAddress)[id]; }

    static int32_t Cursor() { return *reinterpret_cast<int32_t *>(kCursorAddress); }
    static void SetCursor(int32_t record) { *reinterpret_cast<int32_t *>(kCursorAddress) = record; }

    /* the cursor and every entry to 0, the entries as 0x2000 dwords as RebuildSectors does */
    static void Clear()
    {
        SetCursor(0);
        for (uint32_t i = 0; i < kEntryCount / 2; ++i) {
            reinterpret_cast<uint32_t *>(kAddress)[i] = 0;
        }
    }
};

}

#endif
