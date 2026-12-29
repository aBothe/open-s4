/* game/ecosector/IAIEcoManager.hpp - the interface IAIEcoManager (vtable 0x5F53BC; RTTI ".?AVIAIEcoManager@@"): all slots but
   the deleting destructor (slot 1) are pure. EconomyAI.dll receives the object and calls these slots, so their order, stack
   arguments and calling conventions are those of the original: stdcall (this is the first stack argument), except slots 74 to 81,
   which are thiscall. The slot names are the slot numbers; CEcoManager.hpp says what they do. */
#ifndef S4R_IAIECOMANAGER_HPP
#define S4R_IAIECOMANAGER_HPP

#include <stdint.h>
#include "msvc6.h"
#include "util/DwordVector.hpp"

namespace game::ecosector {
struct CEcoRecord;
struct CEcoRecordList;
struct CEcoTripleList;
struct LevelQuery;

class IAIEcoManager {
public:
    virtual int32_t CC_STDCALL Slot0() const = 0;
    virtual ~IAIEcoManager() {} /* slot 1 */
    virtual uint32_t CC_STDCALL Slot2(uint32_t player, uint32_t x, uint32_t y) = 0;
    virtual uint32_t CC_STDCALL Slot3(uint32_t player) = 0;
    virtual bool CC_STDCALL Slot4(uint32_t player) = 0;
    virtual bool CC_STDCALL Slot5(uint32_t player, uint32_t arg) = 0;
    virtual CEcoRecord *CC_STDCALL Slot6(CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3) = 0;
    virtual uint32_t CC_STDCALL Slot7(uint32_t index, const void *centre, void *vector, uint32_t radius) = 0;
    virtual int32_t CC_STDCALL Slot8(uint32_t mode, uint32_t player, CEcoRecordList *records) = 0;
    virtual bool CC_STDCALL Slot9(uint32_t player, uint32_t x, uint32_t y) = 0;
    virtual bool CC_STDCALL Slot10(uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2) = 0;
    virtual uint32_t CC_STDCALL Slot11(int32_t argument, int32_t position) = 0;
    virtual uint32_t CC_STDCALL Slot12(int32_t x, int32_t y) const = 0;
    virtual uint8_t CC_STDCALL Slot13(uint32_t id, uint32_t *x, int32_t *y) const = 0;
    virtual uint32_t CC_STDCALL Slot14(uint32_t id, uint32_t value) const = 0;
    virtual uint32_t CC_STDCALL Slot15(uint32_t column, uint32_t selector) = 0;
    virtual uint32_t CC_STDCALL Slot16(uint32_t id, uint32_t value) const = 0;
    virtual uint32_t CC_STDCALL Slot17(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot18(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot19(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot20(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot21(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot22(uint32_t column) = 0;
    virtual uint32_t CC_STDCALL Slot23(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot24(uint32_t id) const = 0;
    virtual uint32_t CC_STDCALL Slot25(uint32_t buildingType, uint32_t x, uint32_t y) = 0;
    virtual uint32_t CC_STDCALL Slot26(uint32_t buildingId) = 0;
    virtual uint32_t CC_STDCALL Slot27(uint32_t value, uint32_t x, uint32_t y) const = 0;
    virtual uint32_t CC_STDCALL Slot28(uint32_t id) = 0;
    virtual bool CC_STDCALL Slot29(uint32_t first, uint32_t x, uint32_t y) = 0;
    virtual bool CC_STDCALL Slot30(uint32_t id, uint32_t *lowWord, uint32_t *highWord) const = 0;
    virtual int32_t CC_STDCALL Slot31(uint32_t offset) const = 0;
    virtual int32_t CC_STDCALL Slot32() const = 0;
    virtual int32_t CC_STDCALL Slot33() const = 0;
    virtual int32_t CC_STDCALL Slot34() const = 0;
    virtual int32_t CC_STDCALL Slot35(uint32_t offset) const = 0;
    virtual uint32_t CC_STDCALL Slot36(uint32_t argument) const = 0;
    virtual uint32_t CC_STDCALL Slot37(uint32_t argument) const = 0;
    virtual uint32_t CC_STDCALL Slot38(uint32_t argument) const = 0;
    virtual uint32_t CC_STDCALL Slot39(uint32_t kind) = 0;
    virtual uint32_t CC_STDCALL Slot40(uint32_t kind, void *vector) = 0;
    virtual uint32_t CC_STDCALL Slot41(int32_t value, uint32_t x, uint32_t y) const = 0;
    virtual uint32_t CC_STDCALL Slot42(int32_t value, uint32_t x, uint32_t y) const = 0;
    virtual uint8_t CC_STDCALL Slot43(uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY) = 0;
    virtual uint32_t CC_STDCALL Slot44(uint32_t kind, uint32_t x, uint32_t y) = 0;
    virtual uint32_t CC_STDCALL Slot45(uint32_t value, void *vector) = 0;
    virtual uint32_t CC_STDCALL Slot46(uint32_t value, void *vector) = 0;
    virtual uint32_t CC_STDCALL Slot47(uint32_t value, void *vector) = 0;
    virtual uint32_t CC_STDCALL Slot48(uint32_t value, void *vector) = 0;
    virtual bool CC_STDCALL Slot49(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot50(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot51(int32_t value, uint32_t x, uint32_t y, int32_t radius) const = 0;
    virtual bool CC_STDCALL Slot52(int32_t value, uint32_t x, uint32_t y, uint32_t radius) const = 0;
    virtual bool CC_STDCALL Slot53(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot54(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot55(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot56(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot57(uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot58(uint32_t x, uint32_t y) const = 0;
    virtual uint32_t CC_STDCALL Slot59(int32_t value, uint32_t x, uint32_t y) const = 0;
    virtual bool CC_STDCALL Slot60(int32_t value, uint32_t x, uint32_t y) const = 0;
    virtual uint32_t CC_STDCALL Slot61(int32_t value, uint32_t x, uint32_t y) const = 0;
    virtual int32_t CC_STDCALL Slot62(uint32_t player, CEcoTripleList *out) = 0;
    virtual uint32_t CC_STDCALL Slot63(uint32_t value, void *vector) = 0;
    virtual int32_t CC_STDCALL Slot64(util::DwordVector *out) = 0;
    virtual uint32_t CC_STDCALL Slot65(uint32_t x, uint32_t y) const = 0;
    virtual uint32_t CC_STDCALL Slot66(uint32_t player, uint32_t targetLevel, const LevelQuery *query, CEcoRecord *out) const = 0;
    virtual int32_t CC_STDCALL Slot67(uint32_t first, uint32_t second, uint32_t third) = 0;
    virtual int32_t CC_STDCALL Slot68(uint32_t first, uint32_t second, uint32_t third) = 0;
    virtual uint32_t CC_STDCALL Slot69(uint32_t buildingId) = 0;
    virtual uint32_t CC_STDCALL Slot70(uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6) = 0;
    virtual uint32_t CC_STDCALL Slot71() = 0;
    virtual uint32_t CC_STDCALL Slot72() = 0;
    virtual int32_t CC_STDCALL Slot73() const = 0;
    virtual int32_t CC_THISCALL Slot74(uint32_t index) const = 0;
    virtual void CC_THISCALL Slot75(uint32_t index, int32_t *first, int32_t *second) const = 0;
    virtual uint8_t CC_THISCALL Slot76(uint32_t id) = 0;
    virtual uint32_t CC_THISCALL Slot77() const = 0;
    virtual uint32_t CC_THISCALL Slot78(int32_t value) = 0;
    virtual uint32_t CC_THISCALL Slot79() const = 0;
    virtual uint32_t CC_THISCALL Slot80(int32_t value) = 0;
    virtual uint32_t CC_THISCALL Slot81(uint32_t id, uint32_t key) const = 0;
    virtual void *CC_STDCALL Slot82() const = 0;
    virtual int32_t CC_STDCALL Slot83() const = 0;
    virtual int32_t CC_STDCALL Slot84() const = 0;

    /* the deleting destructor frees from the game's heap */
    static void operator delete(void *object) { msvc6::OperatorDelete(object); }
};

} /* namespace game::ecosector */

#endif
