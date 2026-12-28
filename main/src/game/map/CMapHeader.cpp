/**
 * @file CMapHeader.cpp
 * @brief CMapHeader
 * @details
 *   CMapHeader (CMapHeader.hpp)
 */

/* CMapHeader.cpp - CMapHeader (CMapHeader.hpp) */
#include "s4.h"
#include "engine/ExeImage.hpp"
#include "addons/CMissionCD.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "addons/IExtraCD.hpp"
#include "game/map/CMapHeader.hpp"
#include "io/CMapFile.hpp"
using addons::IExtraCD;
using game::map::CMapHeader;

#define MAP_NEEDS_MISSIONCD       0x010000
#define MAP_NEEDS_MD1_AND_ADDON   0x0A0000 /* 0x020000 | 0x080000 */
#define MAP_NEEDS_ANY_ADDON       0x040000 /* Add-On, MD2 or MD3 */
#define MAP_NEEDS_MISSIONCD2      0x500000 /* 0x100000 | 0x400000 */
#define MAP_NEEDS_MD2_OR_MD3      0x200000
#define MAP_NEEDS_MISSIONCD3      0x800000

static bool Available(IExtraCD *cd) { return cd ? cd->IsAvailable() : false; }

/*
 * 0x4e65f0 - read a map's / save game's header (chunk 0x82) and check that the
 * add-ons it needs are installed. Used by the map lists and when loading.
 */
bool CMapHeader::ReadAndCheckAddOns(void *archive, CMapHeader *h)
{
    if (!h)
        return false;
    S4R_CMapFile_ReadChunk(CHUNKFILE(archive), 0x82, 0, h, 0);

    uint32_t flags = h->flags;
    if ((flags & 0xFFFF) != 8)
        return false;
    uint32_t needs = flags & 0xFF0000;
    if (!needs)
        return true;

    bool md1   = Available(addons::CMissionCD::Current());
    bool addon = Available(addons::CAddOn::Current());
    bool md2   = Available(addons::CMissionCD2::Current());
    /* 2.50.1508 has no Mission CD 3 class: it has no md3 term, and it does not test the bit 0x800000 either */
    bool md3   = false;
    if (engine::RunningExeBuild() == engine::ExeBuild::Reference) {
        md3 = Available(addons::CMissionCD3::Current());
    }

    bool ok = true;
    if (needs & MAP_NEEDS_MISSIONCD)
        ok = md1;
    if (needs & MAP_NEEDS_MD1_AND_ADDON)
        ok = ok && addon;
    if (needs & MAP_NEEDS_ANY_ADDON)
        ok = ok && (addon || md2 || md3);
    if (needs & MAP_NEEDS_MISSIONCD2)
        ok = ok && md2;
    if (needs & MAP_NEEDS_MD2_OR_MD3)
        ok = ok && (md2 || md3);
    if (engine::RunningExeBuild() == engine::ExeBuild::Reference) {
        if (needs & MAP_NEEDS_MISSIONCD3)
            ok = ok && md3;
    } else {
        /* 2.50.1508: no test of the bit 0x800000 (the map passes it) */
    }
    return ok;
}

bool CC_CDECL S4R_MapAddOnsAvailable(void *archive, void *header) { return CMapHeader::ReadAndCheckAddOns(archive, (CMapHeader *)header); }
