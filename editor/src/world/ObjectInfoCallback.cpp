/* ObjectInfoCallback.cpp - 0x41B470 (with its second half at 0x41B5E0, which the listing splits off). The object at
 * 0x48DB10 that writes the infos is not ported; the names of the layers are guesses. */
#include "world/ObjectInfoCallback.hpp"

#include <string.h>

#include "Original.hpp"
#include "game/MapVehicleKind.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "startup/StartupGfxFileTables.hpp"
#include "startup/StartupGfxJobFrames.hpp"
#include "startup/StartupGfxJobRecord.hpp"

namespace editor {
namespace world {

namespace {

GfxObjectInfo &SharedInfo() { return OriginalGlobal<GfxObjectInfo>(0x4852B0); }

/* 0x48DB10: the object that fills the info (guess: the graphics of the map objects) */
void *InfoSource() { return OriginalGlobal<void *>(0x48DB10); }

/* whether the graphics of a layer are loaded: the dword of the layer is nonzero (guess) */
bool LayerLoaded(uintptr_t address) { return InfoSource() != nullptr && OriginalGlobal<uint32_t>(address) != 0; }

/* the player of the id's bits 8 to 11 and the first value of its slot in the random map setup (0xFF counts as 0) */
struct Player {
    uint8_t number;
    uint32_t firstValue;
};

Player PlayerOfId(uint32_t id) {
    int32_t slot = static_cast<int32_t>((id >> 8) & 0xF) + 1;
    uint32_t firstValue = mapsupport::RandomMapSetup::Instance().SlotFirstValue(slot);
    if (firstValue == 0xFF)
        firstValue = 0;
    return Player{static_cast<uint8_t>(slot - 1), firstValue};
}

/* the unported info source (thiscall): 0x4033A0 still in S4Editor.exe, the others are the GfxManager hooks */

} // namespace

GfxObjectInfo *CC_FASTCALL S4R_ObjectInfoOfId(uint32_t id, int32_t) {
    GfxObjectInfo &info = SharedInfo();
    uint8_t &initialised = OriginalGlobal<uint8_t>(0x48DB31);
    if (initialised == 0) {
        initialised = 1;
        memset(&info, 0, sizeof(info));
    }
    info.visible = 1;
    if (id == 0)
        return nullptr;

    switch (id >> 12) {
    case 0: {
        if (!LayerLoaded(0x46C8BC))
            return nullptr;
        int32_t value = static_cast<int32_t>((OriginalGlobal<uint32_t>(0x46C8D8) << 8) + (id & 0xFF));
        info.layerFlags = 0x20;
        int32_t group = static_cast<int32_t>(startup::S4R_GfxManager_IndexOf70CEntry(InfoSource(), value));
        if (value >= 1 && value <= 0x16)
            group += 3;
        int32_t frameCount = static_cast<int32_t>(startup::S4R_GfxManager_GetJobFrameCount(InfoSource(), 5, group, 0));
        uint32_t frame = 0;
        if (frameCount != 0) {
            /* the frames run forwards and back; the start depends on the id (guess: an animation phase at 0x46CE68) */
            uint32_t period = static_cast<uint32_t>(frameCount) * 2;
            frame = (((id >> 8) & 0xF) + OriginalGlobal<uint32_t>(0x46CE68) + id) % period;
            if (static_cast<int32_t>(frame) >= frameCount)
                frame = period - frame - 1;
        }
        startup::S4R_GfxManager_SlotRecordPair(InfoSource(), reinterpret_cast<uintptr_t *>(&info), static_cast<uint32_t>(group), frame, 1);
        return &info;
    }
    case 1:
        if (!LayerLoaded(0x46C8F4))
            return nullptr;
        info.layerFlags = 0x10;
        info.player = 0;
        startup::S4R_GfxManager_DirectionRecordPair(InfoSource(), reinterpret_cast<uintptr_t *>(&info), id & 0xFF, ((id >> 8) & 0xF) + 1, 0);
        return &info;
    case 2: {
        if (!LayerLoaded(0x46C8E4))
            return nullptr;
        info.layerFlags = 1;
        Player player = PlayerOfId(id);
        int32_t kind = static_cast<int32_t>(id & 0xFF);
        info.player = player.number;
        if (kind >= static_cast<int32_t>(game::kMapVehicleKindBase)) {
            int32_t number = kind - static_cast<int32_t>(game::kMapVehicleKindBase);
            info.layerFlags = 4;
            if (number > 0 && number <= 3)
                info.layerFlags = 2;
            startup::S4R_GfxManager_FileRecordSet(InfoSource(), reinterpret_cast<uintptr_t *>(&info), player.firstValue, kind * 9 - 0x710, 0, 0, 0, 0);
        } else {
            info.layerFlags = 1;
            int32_t frame = static_cast<int32_t>(startup::S4R_GfxManager_GetSettlerFirstJob(InfoSource(), player.firstValue, static_cast<uint32_t>(kind)));
            startup::S4R_GfxManager_FrameRecordPair(InfoSource(), reinterpret_cast<uintptr_t *>(&info), player.firstValue, frame, 0, 0);
        }
        return &info;
    }
    case 3: {
        if (!LayerLoaded(0x46C8C4))
            return nullptr;
        info.layerFlags = 8;
        Player player = PlayerOfId(id);
        info.player = player.number;
        startup::S4R_GfxManager_FillJobRecord(InfoSource(), reinterpret_cast<uint8_t *>(&info), player.firstValue, id & 0xFF, 1, nullptr);
        return &info;
    }
    case 4:
        if (!LayerLoaded(0x46C8DC))
            return nullptr;
        info.layerFlags = 0x20;
        startup::S4R_GfxManager_SlotRecordPair(InfoSource(), reinterpret_cast<uintptr_t *>(&info), 0x21C, (id >> 8) & 0xF, 1);
        return &info;
    case 5:
        if (!LayerLoaded(0x46C8BC))
            return nullptr;
        info.layerFlags = 0x40;
        startup::S4R_GfxManager_FirstRecordValue(InfoSource(), reinterpret_cast<uintptr_t *>(&info), id & 0xFF);
        return &info;
    default:
        return nullptr;
    }
}

} // namespace world
} // namespace editor
