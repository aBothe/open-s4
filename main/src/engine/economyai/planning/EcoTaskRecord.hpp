/*
 * EcoTaskRecord.hpp - a record that owns a buffer (+0x4C, freed through 0x19802C20) and an object with a virtual deleting
 * destructor (+0x54) (EconomyAI.dll, vtable 0x198161F4, image base 0x19800000). Names are guesses from the bodies; only the
 * fields the functions of this port touch are declared, and the rest of the record (offsets past 0x60) is not in this port.
 */
#ifndef S4R_ECONOMYAI_ECOTASKRECORD_HPP
#define S4R_ECONOMYAI_ECOTASKRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoTaskRecord {
public:
    /* 0x19806D70 (thiscall, ret 0; returns this): base constructor, then the vtable */
    EcoTaskRecord *Construct();
    /* 0x19806DB0 (thiscall, one argument, ret 4; returns this): the defaults of the record; the argument goes to +0x2C and
     * +0x30 is 0x28 when the argument is 0x60, else 0 */
    EcoTaskRecord *ConstructWithArgument(int32_t argument);
    /* 0x19806D90 (thiscall, one argument, ret 4; returns this): ReleaseOwnedObjects, then frees the block if bit 0 is set */
    EcoTaskRecord *DeletingDestructor(int32_t deleteFlags);
    /* 0x19806E10 (thiscall, ret 0): vtable 0x198161F4 while it runs; frees the buffer at +0x4C (through 0x19802C20 and
     * operator delete) and the object at +0x54 (its virtual deleting destructor, slot 0, with argument 1) when they are not
     * 0, clears +0x48, and steps down to the base vtable. The exception frame of the original is not reproduced. */
    void ReleaseOwnedObjects();
    /* 0x198075E0 (thiscall, no arguments; ret 0; returns al = 1): slot 4 of the vtable. */
    bool ReturnsTrue();
    /* 0x198075F0 (thiscall, no arguments; ret 0; returns al): slot 5. Looks up fieldKeyAt50 in the registry of the storage
     * object (FindKindCNodeByField2C); when the node found has field30 == 2, flagAt24 = 1 and the result is 0, else 1. */
    bool CheckFieldKey();

    /* the vtable of this class (slot 0 = 0x19806D90, slot 2 is not in this port) */
    static constexpr uint32_t kVtable = 0x198161F4u;

    /* data members (public so the layout asserts below can check them). Bytes the port does not use are padding. */
    uint32_t vtable;        /* +0x00 */
    uint32_t baseWord4;     /* +0x04 base record field */
    int32_t baseCount8;     /* +0x08 base record count */
    uint8_t unknownAt0C[4]; /* +0x0C not touched by this port */
    int32_t countA;         /* +0x10 set to 5 by the constructors */
    int32_t countB;         /* +0x14 set to 2 by the constructors */
    uint8_t unknownAt18[8]; /* +0x18 not touched by this port */
    int32_t wordAt20;       /* +0x20 cleared by the constructors */
    int32_t flagAt24;       /* +0x24 set to 1 by CheckFieldKey */
    EcoSectorStorage *storage; /* +0x28 the storage object (its record list is the list of EcoNodeRegistry) */
    int32_t argumentWord2C; /* +0x2C the argument of ConstructWithArgument */
    int32_t limitWord30;    /* +0x30 0x28 when the argument is 0x60, else 0 (guess: a limit that is 0x28 for the one kind) */
    uint8_t unknownAt34[4]; /* +0x34 not touched by this port */
    int32_t wordAt38;       /* +0x38 cleared by the constructors */
    uint8_t unknownAt3C[12]; /* +0x3C not touched by this port */
    uint32_t wordAt48;      /* +0x48 cleared by ReleaseOwnedObjects */
    void *ownedBuffer4C;    /* +0x4C freed through 0x19802C20 and operator delete */
    int32_t fieldKeyAt50;   /* +0x50 the key that CheckFieldKey looks up */
    void *ownedObject54;    /* +0x54 deleted through its virtual deleting destructor (slot 0) */
    uint8_t flagByte58;     /* +0x58 cleared by the constructor */
    uint8_t unknownAt59[3]; /* +0x59 not touched by this port */
    int32_t wordAt5C;       /* +0x5C cleared by the constructor */
    int32_t wordAt60;       /* +0x60 0xC8 after the constructor */
};

static_assert(offsetof(EcoTaskRecord, vtable) == 0x00, "EcoTaskRecord::vtable");
static_assert(offsetof(EcoTaskRecord, baseWord4) == 0x04, "EcoTaskRecord::baseWord4");
static_assert(offsetof(EcoTaskRecord, baseCount8) == 0x08, "EcoTaskRecord::baseCount8");
static_assert(offsetof(EcoTaskRecord, countA) == 0x10, "EcoTaskRecord::countA");
static_assert(offsetof(EcoTaskRecord, countB) == 0x14, "EcoTaskRecord::countB");
static_assert(offsetof(EcoTaskRecord, wordAt20) == 0x20, "EcoTaskRecord::wordAt20");
static_assert(offsetof(EcoTaskRecord, argumentWord2C) == 0x2C, "EcoTaskRecord::argumentWord2C");
static_assert(offsetof(EcoTaskRecord, limitWord30) == 0x30, "EcoTaskRecord::limitWord30");
static_assert(offsetof(EcoTaskRecord, wordAt38) == 0x38, "EcoTaskRecord::wordAt38");
static_assert(offsetof(EcoTaskRecord, wordAt48) == 0x48, "EcoTaskRecord::wordAt48");
static_assert(offsetof(EcoTaskRecord, ownedBuffer4C) == 0x4C, "EcoTaskRecord::ownedBuffer4C");
static_assert(offsetof(EcoTaskRecord, ownedObject54) == 0x54, "EcoTaskRecord::ownedObject54");
static_assert(offsetof(EcoTaskRecord, flagByte58) == 0x58, "EcoTaskRecord::flagByte58");
static_assert(offsetof(EcoTaskRecord, wordAt5C) == 0x5C, "EcoTaskRecord::wordAt5C");
static_assert(offsetof(EcoTaskRecord, wordAt60) == 0x60, "EcoTaskRecord::wordAt60");
static_assert(offsetof(EcoTaskRecord, flagAt24) == 0x24, "EcoTaskRecord::flagAt24");
static_assert(offsetof(EcoTaskRecord, storage) == 0x28, "EcoTaskRecord::storage");
static_assert(offsetof(EcoTaskRecord, fieldKeyAt50) == 0x50, "EcoTaskRecord::fieldKeyAt50");

/* hook thunks: keep the calling convention and the ret N of each original entry */
EcoTaskRecord *CC_THISCALL S4R_EcoTaskRecord_Construct(EcoTaskRecord *self);
EcoTaskRecord *CC_THISCALL S4R_EcoTaskRecord_ConstructWithArgument(EcoTaskRecord *self, int32_t argument);
EcoTaskRecord *CC_THISCALL S4R_EcoTaskRecord_DeletingDestructor(EcoTaskRecord *self, int32_t deleteFlags);
void CC_THISCALL S4R_EcoTaskRecord_ReleaseOwnedObjects(EcoTaskRecord *self);
bool CC_THISCALL S4R_EcoTaskRecord_ReturnsTrue(EcoTaskRecord *self);
bool CC_THISCALL S4R_EcoTaskRecord_CheckFieldKey(EcoTaskRecord *self);

} /* namespace engine::economyai */

#endif
