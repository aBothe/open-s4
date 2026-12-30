/* game/ai/CAIWatchTowers.hpp - CAIWatchTowers (the exe's vtable 0x5F7A48; the RTTI name "CAIWatchTowers" is in the exe): the AI's list
   of watch towers. It keeps up to 100 entries of 8 bytes (+0x10 + 8 * i; an entry whose first dword is -1 is free) and a time-sliced
   walk over them: each tick takes the entry count of live entries as its step and visits entries from a cursor, calling the
   callback at +0x330 (stdcall: the entry index, the flags of the entry's update) when the update asks for it (flags bit 1).
   Rebuilt: all eight virtual slots (slot 0 Init 0x518180, slot 1 ClearFlag 0x5181B0, slot 2 SetCallbackSuppressed 0x5182C0, slot 3
   ResetCallback 0x5182F0, slot 4 Allocate 0x5181C0, slot 5 Remove 0x5181F0, slot 6 Tick 0x518220, slot 7 UpdateEntries 0x518280), in
   the exe's slot order. Rebuilt helpers: ResetEntry (0x517FF0), SetEntry (0x517FD0) and Release (0x518120); the entry update
   UpdateEntry (0x518000) and its setter SetEntryValue (0x517FB0) are rebuilt too.
   The vtable pointer is the compiler's (the exe's 0x5F7A48 is not written). The object is the DLL variable behind Instance(): the
   exe's old place 0x807380 is a moved global and ConstructGlobal constructs it.
   The field names are guesses from the code: +8 is the live count (Allocate adds one, Remove takes one), +0xC the top index.
   The class has no base. Namespace game::ai::entities. */
#ifndef S4R_CAIWATCHTOWERS_HPP
#define S4R_CAIWATCHTOWERS_HPP

#include "msvc6.h"

namespace game::ai::entities {
class CAIWatchTowers {
public:
    /* one tower entry */
    struct Entry {
        uint32_t position;      /* +0x00: a + (b << 16); -1 is free */
        uint32_t kindAndValue;  /* +0x04: the top byte is the kind, the low 24 bits the sum */
    };

    /* 0x518160 (thiscall, no arguments; ret 0): the constructor body. Flag 0 and callback 0x5182B0; the other fields are left as
       they are. The vtable pointer is stored by the compiler. */
    CAIWatchTowers();

    /* the virtual slots, in the exe's slot order (the thunks below call them qualified, not through the vtable) */
    virtual void Init();                                                 /* 0x518180 (slot 0, ret 0) */
    virtual void ClearFlag();                                            /* 0x5181B0 (slot 1, ret 0) */
    virtual void SetCallbackSuppressed(uint32_t suppressed);             /* 0x5182C0 (slot 2, ret 4) */
    virtual void ResetCallback();                                        /* 0x5182F0 (slot 3, ret 0) */
    virtual uint32_t Allocate(uint32_t a, uint32_t b, uint32_t c);       /* 0x5181C0 (slot 4, ret 0xC) */
    virtual void Remove(uint32_t index);                                 /* 0x5181F0 (slot 5, ret 4) */
    virtual void Tick();                                                 /* 0x518220 (slot 6, ret 0) */
    virtual void UpdateEntries();                                        /* 0x518280 (slot 7, ret 0) */

    uint32_t AllocateIndex();                                            /* 0x518110 (ret 0): used and top go up by one; returns the new top */
    bool InUse(uint32_t index);                                          /* 0x518150 (ret 4): index <= used, unsigned compare */
    uint32_t NextUsed(uint32_t from);                                    /* 0x5180C0 (ret 4): the next entry in use after from; 0 when none */
    /* 0x517FF0 (thiscall: ecx = the entry, no arguments; ret 0): the first dword of the entry becomes -1 (free). Static: it
       works on the entry only, not on the tower list. */
    static void ResetEntry(void *entry);
    /* 0x517FD0 (thiscall: ecx = the entry, three stack arguments; ret 0xC): the first dword is a + (b << 16), the second dword
       is c << 24 (unsigned). Static, as ResetEntry. */
    static void SetEntry(void *entry, uint32_t a, uint32_t b, uint32_t c);
    /* 0x518120 (thiscall, one stack argument; ret 4): when index is in use, the entry is reset and used goes down by one. Returns
       the InUse result on both paths (the original leaves the InUse result in eax). */
    bool Release(uint32_t index);
    /* 0x518000 (static, thiscall: ecx = the entry, no stack arguments; ret 0; eax = the flags, bit 1: the callback is due, bit 0: the
       sum is above zero): the entry's sum over the 19 offsets (see CAIWatchTowers.cpp); the entry's second dword gets the sum. */
    static uint32_t UpdateEntry(void *entry);
    /* 0x517FB0 (static, thiscall: ecx = the entry, one stack argument; ret 4): the second dword's low 24 bits become value (the top
       byte is kept; value is OR-ed in unmasked). */
    static void SetEntryValue(void *entry, uint32_t value);
    /* 0x5182B0 (stdcall, two stack arguments: index, flags; ret 8): the no-op callback. It does nothing; the tick calls the callback
       when an entry's flags have bit 1, and nothing reads its result. */
    static void NoOpCallback(uint32_t index, uint32_t flags);
    /* 0x518310 (cdecl, no arguments; ret 0; eax = the object): constructs the global (Instance) with the constructor */
    static CAIWatchTowers *ConstructGlobal();
    /* the global object (the DLL variable of CAIWatchTowers.cpp, zero-filled until ConstructGlobal constructs it) */
    static CAIWatchTowers &Instance();

    uint8_t  flag;          /* +0x04: set by Init, cleared by ClearFlag */
    uint8_t  pad05[3];
    int32_t  used;          /* +0x08: the live entries (Allocate adds one, Remove takes one); the tick's step */
    int32_t  top;           /* +0x0C: the top index in use (entries are 1 to top) */
    Entry    entries[100];  /* +0x10: entry i at +0x10 + 8 * i; its first dword -1 is free */
    uint32_t callback;      /* +0x330: the stdcall callback (index, flags); 0x5182B0 is the no-op */
    int32_t  cursor;        /* +0x334: the entry the tick is at */
    int32_t  counter;       /* +0x338: the tick's time slice (minus the step each tick, plus 15 per entry) */
};
}

static_assert(sizeof(game::ai::entities::CAIWatchTowers) == 0x33C, "CAIWatchTowers size");
static_assert(sizeof(game::ai::entities::CAIWatchTowers::Entry) == 8, "CAIWatchTowers::Entry size");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, flag) == 0x04, "CAIWatchTowers layout");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, used) == 0x08, "CAIWatchTowers layout");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, top) == 0x0C, "CAIWatchTowers layout");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, entries) == 0x10, "CAIWatchTowers layout");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, callback) == 0x330, "CAIWatchTowers layout");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, cursor) == 0x334, "CAIWatchTowers layout");
static_assert(offsetof(game::ai::entities::CAIWatchTowers, counter) == 0x338, "CAIWatchTowers layout");

/* hook entry points (the rebuilt code of CAIWatchTowers.cpp; thiscall, with the stack arguments of each slot) */
void CC_STDCALL S4R_CAIWatchTowers_NoOpCallback(uint32_t index, uint32_t flags);                                             /* 0x5182B0 (stdcall, ret 8) */
void CC_THISCALL S4R_CAIWatchTowers_Init(game::ai::entities::CAIWatchTowers *self);                                          /* 0x518180 (slot 0, ret 0) */
void CC_THISCALL S4R_CAIWatchTowers_ClearFlag(game::ai::entities::CAIWatchTowers *self);                                     /* 0x5181B0 (slot 1, ret 0) */
void CC_THISCALL S4R_CAIWatchTowers_SetCallbackSuppressed(game::ai::entities::CAIWatchTowers *self, uint32_t suppressed);    /* 0x5182C0 (slot 2, ret 4) */
void CC_THISCALL S4R_CAIWatchTowers_ResetCallback(game::ai::entities::CAIWatchTowers *self);                                 /* 0x5182F0 (slot 3, ret 0) */
uint32_t CC_THISCALL S4R_CAIWatchTowers_Allocate(game::ai::entities::CAIWatchTowers *self, uint32_t a, uint32_t b, uint32_t c); /* 0x5181C0 (slot 4, ret 0xC) */
void CC_THISCALL S4R_CAIWatchTowers_Remove(game::ai::entities::CAIWatchTowers *self, uint32_t index);                        /* 0x5181F0 (slot 5, ret 4) */
void CC_THISCALL S4R_CAIWatchTowers_Tick(game::ai::entities::CAIWatchTowers *self);                                          /* 0x518220 (slot 6, ret 0) */
void CC_THISCALL S4R_CAIWatchTowers_UpdateEntries(game::ai::entities::CAIWatchTowers *self);                                 /* 0x518280 (slot 7, ret 0) */
uint32_t CC_THISCALL S4R_CAIWatchTowers_AllocateIndex(game::ai::entities::CAIWatchTowers *self);                            /* 0x518110 (ret 0) */
bool CC_THISCALL S4R_CAIWatchTowers_InUse(game::ai::entities::CAIWatchTowers *self, uint32_t index);                       /* 0x518150 (ret 4) */
uint32_t CC_THISCALL S4R_CAIWatchTowers_NextUsed(game::ai::entities::CAIWatchTowers *self, uint32_t from);                 /* 0x5180C0 (ret 4) */
void CC_THISCALL S4R_CAIWatchTowers_ResetEntry(void *entry);                                                                /* 0x517FF0 (ret 0) */
void CC_THISCALL S4R_CAIWatchTowers_SetEntry(void *entry, uint32_t a, uint32_t b, uint32_t c);                              /* 0x517FD0 (ret 0xC) */
bool CC_THISCALL S4R_CAIWatchTowers_Release(game::ai::entities::CAIWatchTowers *self, uint32_t index);                      /* 0x518120 (ret 4) */
uint32_t CC_THISCALL S4R_CAIWatchTowers_UpdateEntry(void *entry);                                                           /* 0x518000 (ret 0) */
void CC_THISCALL S4R_CAIWatchTowers_SetEntryValue(void *entry, uint32_t value);                                             /* 0x517FB0 (ret 4) */

game::ai::entities::CAIWatchTowers *CC_CDECL S4R_CAIWatchTowers_ConstructGlobal(); /* 0x518310 (cdecl; ret 0; eax = the object) */
game::ai::entities::CAIWatchTowers *CC_THISCALL S4R_CAIWatchTowers_ConstructInPlace(game::ai::entities::CAIWatchTowers *self); /* 0x518160 (ret 0; eax = this) */

#endif
