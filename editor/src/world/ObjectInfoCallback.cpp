/* ObjectInfoCallback.cpp - 0x41B470 (with its second half at 0x41B5E0, which the listing splits off). The object at
 * 0x48DB10 that writes the infos is not ported; the names of the layers are guesses. */
#include "world/ObjectInfoCallback.hpp"

#include <string.h>

#include "Original.hpp"
#include "mapsupport/RandomMapSetup.hpp"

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

/* the members of the unported info source (thiscall) */
using Fill210 = void(CC_THISCALL *)(void *self, GfxObjectInfo *info, uint32_t a, uint32_t b, int32_t c);       /* 0x4037A0 */
using FillKind = void(CC_THISCALL *)(void *self, GfxObjectInfo *info, uint32_t kind);                         /* 0x403910 */
using GroupOfValue = int32_t(CC_THISCALL *)(void *self, int32_t value);                                       /* 0x403380, 0x4033A0 */
using Fill800 = void(CC_THISCALL *)(void *self, GfxObjectInfo *info, uint32_t kind, uint32_t a, int32_t b);    /* 0x403800 */
using Fill860 = void(CC_THISCALL *)(void *self, GfxObjectInfo *info, uint32_t a, int32_t b, int32_t c, int32_t d,
                                    int32_t e, int32_t f);                                                    /* 0x403860 */
using FrameOfKind = int32_t(CC_THISCALL *)(void *self, uint32_t a, uint32_t kind);                            /* 0x403310 */
using Fill280 = void(CC_THISCALL *)(void *self, GfxObjectInfo *info, uint32_t a, int32_t b, int32_t c, int32_t d); /* 0x403280 */
using Fill630 = void(CC_THISCALL *)(void *self, GfxObjectInfo *info, uint32_t a, uint32_t kind, int32_t c, int32_t d); /* 0x403630 */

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
        int32_t group = Original<GroupOfValue>(0x403380)(InfoSource(), value);
        if (value >= 1 && value <= 0x16)
            group += 3;
        int32_t frameCount = Original<GroupOfValue>(0x4033A0)(InfoSource(), group);
        uint32_t frame = 0;
        if (frameCount != 0) {
            /* the frames run forwards and back; the start depends on the id (guess: an animation phase at 0x46CE68) */
            uint32_t period = static_cast<uint32_t>(frameCount) * 2;
            frame = (((id >> 8) & 0xF) + OriginalGlobal<uint32_t>(0x46CE68) + id) % period;
            if (static_cast<int32_t>(frame) >= frameCount)
                frame = period - frame - 1;
        }
        Original<Fill210>(0x4037A0)(InfoSource(), &info, static_cast<uint32_t>(group), frame, 1);
        return &info;
    }
    case 1:
        if (!LayerLoaded(0x46C8F4))
            return nullptr;
        info.layerFlags = 0x10;
        info.player = 0;
        Original<Fill800>(0x403800)(InfoSource(), &info, id & 0xFF, ((id >> 8) & 0xF) + 1, 0);
        return &info;
    case 2: {
        if (!LayerLoaded(0x46C8E4))
            return nullptr;
        info.layerFlags = 1;
        Player player = PlayerOfId(id);
        int32_t kind = static_cast<int32_t>(id & 0xFF);
        info.player = player.number;
        if (kind >= 0xC8) {
            int32_t number = kind - 0xC8;
            info.layerFlags = 4;
            if (number > 0 && number <= 3)
                info.layerFlags = 2;
            Original<Fill860>(0x403860)(InfoSource(), &info, player.firstValue, kind * 9 - 0x710, 0, 0, 0, 0);
        } else {
            info.layerFlags = 1;
            int32_t frame = Original<FrameOfKind>(0x403310)(InfoSource(), player.firstValue, static_cast<uint32_t>(kind));
            Original<Fill280>(0x403280)(InfoSource(), &info, player.firstValue, frame, 0, 0);
        }
        return &info;
    }
    case 3: {
        if (!LayerLoaded(0x46C8C4))
            return nullptr;
        info.layerFlags = 8;
        Player player = PlayerOfId(id);
        info.player = player.number;
        Original<Fill630>(0x403630)(InfoSource(), &info, player.firstValue, id & 0xFF, 1, 0);
        return &info;
    }
    case 4:
        if (!LayerLoaded(0x46C8DC))
            return nullptr;
        info.layerFlags = 0x20;
        Original<Fill210>(0x4037A0)(InfoSource(), &info, 0x21C, (id >> 8) & 0xF, 1);
        return &info;
    case 5:
        if (!LayerLoaded(0x46C8BC))
            return nullptr;
        info.layerFlags = 0x40;
        Original<FillKind>(0x403910)(InfoSource(), &info, id & 0xFF);
        return &info;
    default:
        return nullptr;
    }
}

} // namespace world
} // namespace editor
