/* game/info/CBuildingInfoEx.hpp - the info record CBuildingInfoEx (RTTI), a fixed-address object of S4_Main.exe at 0x00794648.
   Vtable 0x005d7390 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d40), constructor 0x004a8d20.
   Building info record (extended). Its address is the data word of five events built in 0x41EAE4, 0x42FC0E, 0x431056, 0x437A46 and 0x439247 (CEvn_Event vtable 0x5C10A8 in the last two). */
#ifndef S4R_CBUILDINGINFOEX_HPP
#define S4R_CBUILDINGINFOEX_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CBuildingInfoEx final : public CBuildingInfo {
public:
    /* The object at 0x00794648 (a global of the original; the accessor is the only place of its address). */
    static CBuildingInfoEx &Instance() { return *reinterpret_cast<CBuildingInfoEx *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8d40: mov eax, 0x14). */
    static constexpr uint32_t kSize = 0x14;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 5;
    /* the DLL storage of the object (0x794648 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8d20): clears the first data dword and stores the vtable at +0. */
    CBuildingInfoEx();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t typeLow;  /* +0x08: the low byte of the object's type word */
    uint8_t race;  /* +0x09: the object's race */
    uint8_t hasTarget;  /* +0x0A: the role's hasTarget (guess) */
    uint8_t byte0B;  /* +0x0B */
    uint8_t working;  /* +0x0C: the object's working flag */
    uint8_t byte0D;  /* +0x0D */
    uint8_t byte0E;  /* +0x0E */
    uint8_t countNone;  /* +0x0F: the count of mode 0 */
    uint8_t countBuilt;  /* +0x10: the count of mode 1 */
    uint8_t inhabitant;  /* +0x11: the footprint byte +0x1DE */
    uint8_t unnamed12;
    uint8_t freeCount;  /* +0x13: the residence's free places (guess) */
};

static_assert(sizeof(CBuildingInfoEx) == CBuildingInfoEx::kSize, "CBuildingInfoEx: size");
static_assert(offsetof(CBuildingInfoEx, kind) == 0x4, "CBuildingInfoEx::kind");

static_assert(offsetof(CBuildingInfoEx, typeLow) == 0x08, "CBuildingInfoEx::typeLow");
static_assert(offsetof(CBuildingInfoEx, race) == 0x09, "CBuildingInfoEx::race");
static_assert(offsetof(CBuildingInfoEx, hasTarget) == 0x0A, "CBuildingInfoEx::hasTarget");
static_assert(offsetof(CBuildingInfoEx, byte0B) == 0x0B, "CBuildingInfoEx::byte0B");
static_assert(offsetof(CBuildingInfoEx, working) == 0x0C, "CBuildingInfoEx::working");
static_assert(offsetof(CBuildingInfoEx, byte0D) == 0x0D, "CBuildingInfoEx::byte0D");
static_assert(offsetof(CBuildingInfoEx, byte0E) == 0x0E, "CBuildingInfoEx::byte0E");
static_assert(offsetof(CBuildingInfoEx, countNone) == 0x0F, "CBuildingInfoEx::countNone");
static_assert(offsetof(CBuildingInfoEx, countBuilt) == 0x10, "CBuildingInfoEx::countBuilt");
static_assert(offsetof(CBuildingInfoEx, inhabitant) == 0x11, "CBuildingInfoEx::inhabitant");
static_assert(offsetof(CBuildingInfoEx, freeCount) == 0x13, "CBuildingInfoEx::freeCount");

} /* namespace game::info */


#endif
