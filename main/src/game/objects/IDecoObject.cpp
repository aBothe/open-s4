/*
 * game/objects/IDecoObject.cpp - the constructors, destructor and save of the decorative objects' interface (IDecoObject.hpp).
 */
#include "msvc6.h"
#include "game/objects/IDecoObject.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "resources/CGfxManager.hpp"

namespace game::simulation {

/* 0x40D640. The order of the original's stores is kept: Construct first (IAnimatedEntity), the zeroed fields, the kind,
   the type, the flags, the position, and the cell word last. */
IDecoObject::IDecoObject(int x, int y, int word0C, int id, uint8_t flag) : IAnimatedEntity(id)
{
    logicUpdateSlot = -1;
    animationFrame = 0;
    byte25 = 0;
    graphicsJob = 0;
    word28 = 0;
    word2A = 0;
    lastStepTick = 0;
    events.alloc = flag;
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;
    buildOver = static_cast<BuildOverRule>(flag);
    kind = ObjectKind::DecoObject;
    this->type = static_cast<uint16_t>(word0C);
    this->AddFlag(ObjectFlags::Visible);
    pos = flag != 0 ? game::map::MapPosition(0) : game::map::MapPosition::Pack(x, y);
    ::game::map::Landscape::Get().ObjectStore()[x + y * ::game::map::Landscape::Get().Size()] = static_cast<uint16_t>(id);
}

/* 0x40D770 */
IDecoObject::IDecoObject(const uint8_t *record, int id, int x, int y) : IAnimatedEntity(id)
{
    logicUpdateSlot = -1;
    animationFrame = 0;
    byte25 = 0;
    graphicsJob = 0;
    word28 = 0;
    word2A = 0;
    lastStepTick = 0;
    events.alloc = static_cast<uint8_t>(id);
    events.first = nullptr;
    events.last = nullptr;
    events.end = nullptr;
    buildOver = BuildOverRule::TooBig;
    kind = ObjectKind::DecoObject;
    this->type = reinterpret_cast<const ObjectBase *>(record)->type;
    this->AddFlag(ObjectFlags::Visible);
    pos = game::map::MapPosition::Pack(x, y);
    ::game::map::Landscape::Get().ObjectStore()[x + y * game::map::Landscape::Get().Size()] = static_cast<uint16_t>(id);
}

/* 0x40D910. A bad version throws; the entity's destructor (DestructBody, the original's unwind action 0x40D8B0) then
   runs as the base of this object. */
IDecoObject::IDecoObject(io::stream::TextReader &stream) : IAnimatedEntity(stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (bool *)(&buildOver);
}

/* 0x40D800 */
IDecoObject::~IDecoObject()
{
    if (buildOver == BuildOverRule::TooBig) {
        int cell = static_cast<int>(CellIndex());
        ::game::map::Landscape::Get().ObjectStore()[cell] = 0;
    }
}

void IDecoObject::WriteSaveRecord(io::stream::TextWriter &stream) { SaveInterface(stream); }
int32_t IDecoObject::EntitySlot28(int32_t value) { return LookupWord0C((value & 0xFF) != 0); }

/* 0x40D9A0 */
void IDecoObject::SaveInterface(io::stream::TextWriter &stream)
{
    IAnimatedEntity::WriteSaveRecord(stream); /* 0x470B10 */

    stream << ' '; stream << (unsigned)(1); stream << ' ';        /* the interface's version (1) */
    stream << ' '; stream << (bool)((uint8_t)buildOver); stream << ' ';   /* +0x44 (buildOver) */
}

DrawRecord *IDecoObject::DrawImage(uint8_t drawKind, uint32_t frame, int direction)
{
    DrawRecord &record = DrawRecord::Instance();
    S4R_GfxGetObjectImage(resources::CGfxManager::Current(), reinterpret_cast<resources::GfxImage *>(&record), graphicsJob, frame,
                          direction); /* 0x5864E0 */
    record.SetKindAndVisibility(drawKind, flags);
    record.selectionMark = game::simulation::SelectionMark::None;
    return &record;
}

/* 0x40DA00 */
int IDecoObject::LookupWord0C(bool first)
{
    int key = this->type;
    int found = first ? LookupTableKeyFirst(key) : LookupTableKeySecond(key);
    return found != 0 ? found : key;
}

/* 0x40D540 */
int IDecoObject::LookupTableKeyFirst(int key)
{
    uint32_t entryKey = TableKeyAt(0);
    if (entryKey == 0)
        return 0;
    for (uint32_t index = 0;; ++index) {
        if (entryKey == static_cast<uint32_t>(key))
            return static_cast<int>(TableValueAt(index));
        entryKey = TableNextKeyAt(index);
        if (entryKey == 0)
            return 0;
    }
}

/* 0x40D580 */
int IDecoObject::LookupTableKeySecond(int value)
{
    if (TableKeyAt(0) == 0)
        return 0;
    for (uint32_t index = 0;; ++index) {
        if (TableValueAt(index) == static_cast<uint32_t>(value))
            return static_cast<int>(TableKeyAt(index));
        if (TableNextKeyAt(index) == 0)
            return 0;
    }
}

}
