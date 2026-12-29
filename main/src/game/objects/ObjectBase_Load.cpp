/**
 * @file ObjectBase_Load.cpp
 * @brief ObjectBase (guess, see above)
 * @details
 *   `src/game/objects/ObjectBase_Load.cpp` (with `ObjectBase.hpp`)
 *   Load (0x472610, thiscall, one stream argument; ret 4, hooked): the loader constructor, the reverse of Save. It sets the vtable and cellLinks = 0xFFFF, then reads the record version (must be 2, else the invalid-entity-version throw; ObjectBase_Save writes it first), then id, word0C, pos, and three bytes (health, kind, playerAndRace) through the MSVCP60 stream imports, then field14 and serial; aiMember = null; registers the object through 0x475FE0 (original, the object table, with no new serial). The original's EH frame (fs:0) is not reproduced: a stream exception propagates without the original's frame restore. Boundary (original): 0x475FE0 and the MSVCP60 stream imports. Checked: checkrets 2149 hooks, 0 mismatches; dark-test seed with the hook skipped and on IDENTICAL (the dark test probably does not load a save, so this path is not exercised by it).
 */

/*
 * ObjectBase_Load.cpp - ObjectBase::Load, the loader constructor 0x472610 (the reverse of ObjectBase::Save).
 *
 * The original has an EH frame (fs:0 handler) around the reads. It is not reproduced: the body only reads values and
 * registers the object, so an exception from the stream propagates without a cleanup of the object (the original's
 * cleanup restored the frame only).
 */
#include "s4.h"
#include "game/objects/ObjectBase.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6_stream.h"
#include "game/objects/ObjectKind.hpp"

using game::persistence::ThrowInvalidEntityVersion;

namespace game::simulation {

/* 0x475FE0 (cdecl: the id, the object, the flag that takes a new serial number; ret 0): the object table's registration.
   Other subsystem, kept original. */

/* the record's version (ObjectBase::Save writes 2 first; the original checks it right after the vtable is set) */
#define OBJECT_RECORD_VERSION 2

/* 0x472610 (thiscall, one argument: the stream; ret 4). The reads come in this order: version (must be 2, else the
   invalid-entity-version throw), id (word +0x08), word0C (word +0x0C), pos (dword +0x18), then three short reads of which
   the low byte goes to health (+0x21), kind (+0x0A) and playerAndRace (+0x20), field14 (dword +0x14) and serial (dword +0x04).
   The vtable is set first and cellLinks = kNotListed; aiMember = null before the registration. */
ObjectBase *ObjectBase::Load(void *streamPtr)
{
    msvc6::IStream &stream = *static_cast<msvc6::IStream *>(streamPtr);
    StoreExeVtable(Vtable());
    cellLinks = kNotListed;
    unsigned version = 0;
    stream >> &version;
    if (version != OBJECT_RECORD_VERSION)
        ThrowInvalidEntityVersion();
    stream >> &id;
    stream >> &this->type;
    stream >> &pos; /* the packed int, read by msvc6's MapPosition overload */
    short byteValue = 0;
    stream >> &byteValue;
    health = static_cast<uint8_t>(byteValue);
    stream >> &byteValue;
    kind = static_cast<ObjectKind>(static_cast<uint8_t>(byteValue));
    stream >> &byteValue;
    playerAndRace = static_cast<uint8_t>(byteValue);
    stream >> reinterpret_cast<int *>(&this->flags);
    stream >> &serial;
    aiMember = nullptr;
    CObjectList::Instance().Register(static_cast<int>(id), this, false);
    return this;
}

}

/* the hook entry (thiscall, one argument; ret 4) */
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_Load(game::simulation::ObjectBase *self, void *stream)
{
    game::simulation::ObjectBase *loaded = self->Load(stream);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return loaded;
}
