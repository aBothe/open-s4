/* game/ai/CAIMain.hpp - CAIMain (RTTI name, vtable 0x5F6628, interface IAIMain at 0x5F6668): the AI manager of the game.
   The object is the static one at 0x7D8FE0 (the .data initializer of g_pAI, 0x65F01C, holds its address, and the
   static constructor 0x50ADB0 -> 0x50AE30 sets its vtable). It keeps one AI player object per player (players 1..8, a
   pointer each; the object's class is players::CAIPlayerAI or a subclass, not rebuilt yet), a bit per player in `flags`, the
   scheduler at +0x30 (agents::CAIScheduler, an agent with the child list; the list helpers are rebuilt, the ctor and tick are not),
   a sub-object at +0x5C (agents::CAIAgentEvaluation, see SubObject) and the active flag at +4. The same pointer is also used by the event
   code of the eco sector manager and the roles (vtable slot 11). */
#ifndef S4R_CAIMAIN_HPP
#define S4R_CAIMAIN_HPP

#include "game/simulation/CSettlers.hpp"
#include "msvc6.h"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/agents/CAIAgentEvaluation.hpp"
#include "game/map/MapPosition.hpp"
#include "WrapperTrace.hpp"

namespace io::stream {
class CMemStream;
}

/* the AI manager object (0x7D8FE0 in the original); a named symbol for the thunk that loads its address */
extern "C" uint8_t S4R_AIMainStorage[0x88];

namespace game::ai {
class CAIMain {
public:
    /* the object at 0x7D8FE0 */
    static CAIMain &Instance() { return reinterpret_cast<CAIMain &>(S4R_AIMainStorage); }
    /* g_pAI at 0x65F01C: the pointer to the AI manager (equal to &Instance() at start-up) */
    static CAIMain *Current() { return &Instance(); }
    /* the game tick of the AI (0x7D8950; the tick value every agent compares its times with; set by SetTickValue, cleared by the part globals) */
    static uint32_t &GameTick() { static uint32_t value{}; return value; }
    /* the value written by the save after the version (0x7D8940; read by the load, not traced) */
    static uint32_t &SaveValue() { static uint32_t value{}; return value; }
    /* the squad type table at 0x5F75C0: one dword per type argument, the chain index of the type (AttachMembers, the
       squad managers); the task forces read the same dwords as their subtype list (CAITaskForce::SetSubtype) */
    static const uint32_t *SquadTypeTable() { return reinterpret_cast<const uint32_t *>(0x005F75C0u); }

    /* the AI manager's own methods; the S4R_ hook entries below are thunks to them */
    void Load(io::stream::CMemStream &stream);                                             /* 0x50B240 (slot 0, ret 8; CAIMain_Save.cpp) */
    void Save(io::stream::CMemStream &stream);                                             /* 0x50B320 (slot 1, ret 8; CAIMain_Save.cpp) */
    CAIMain *Construct();                                               /* 0x50AE30, ret 0 */
    void DtorBody();                                                     /* 0x50ADE0, ret 0 */
    void Start();                                    /* 0x50AED0 (slot 3): stops, clears the players, starts the parts, sets +4 and +0x80 */
    void Stop();                                     /* 0x50AF40 (slot 5): when active: removes the players, stops the parts, clears +4 */
    void Update();                                   /* 0x50AFC0 (vtable slot 6): the tick of the AI */
    void PlayerAdded(int player);                    /* 0x50B020 (slot 7): an AI player takes over; creates its object if the player has none */
    void PlayerRemoved(int player);                  /* 0x50B050 (slot 8): a player leaves; deletes its object and clears its bit */
    void RemoveAllPlayers();                         /* 0x50B0A0 (slot 9): PlayerRemoved for players 1..8 (through slot 8) */
    __attribute__((noinline)) bool HasPlayer(int player);                      /* 0x50B0C0 (slot 10): active and the player has an AI object */
    __attribute__((noinline)) bool IsActive();                                 /* 0x50AF30 (slot 4): the active flag at +4 */
    void CreatePlayer(int player, io::stream::CMemStream *arg);        /* 0x50AF80 (creator, not a slot): makes the object of a player (arg: the load stream or 0) */
    void Event(int type, game::map::MapPosition a, int b, int c);       /* slot 11 (0x50B0F0, rebuilt): the event call of the GUI and the eco sectors */

    /* the slots above as calls (bodies: Start, PlayerRemoved, HasPlayer and Event). A slot with one body in the family is called
       directly; the others still go through the vtable. Each is thiscall. */
    /* the same slot read as a full dword (the Lua callers keep eax as it is): for the callers that do not use the bool */
    /* vtable slot 4 (IsActive; thiscall, no arguments; bool in al) */
    bool CallIsActive()
    {
        S4R_COUNT_WRAPPER(CAIMain_IsActive);
        if (S4R_WRAPPER_VIRTUAL(CAIMain_IsActive))
            return reinterpret_cast<bool (CC_THISCALL *)(void *)>(VFUNC(this, 4))(this);
        return IsActive();
    }
    /* vtable slot 10 (HasPlayer; thiscall, one stack argument; bool in al) */
    bool CallHasPlayer(int player)
    {
        S4R_COUNT_WRAPPER(CAIMain_HasPlayer);
        if (S4R_WRAPPER_VIRTUAL(CAIMain_HasPlayer))
            return reinterpret_cast<bool (CC_THISCALL *)(void *, int)>(VFUNC(this, 10))(this, player);
        return HasPlayer(player);
    }
    uint32_t CallHasPlayerWord(int player) {
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, int)>(VFUNC(this, 10))(this, player);
    }
    /* vtable slot 11 (Event; four stack arguments, ret 0x10; the callers read a dword result) */
    uint32_t CallEvent(uint32_t type, int32_t a, int32_t b, int32_t c) {
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, int32_t, int32_t, int32_t)>(VFUNC(this, 11))(this, type, a, b, c);
    }
    /* vtable slot 12 (ForwardPlayerRecordField; thiscall, one stack argument (the player); ret 4; the body does not use this) */
    void CallForwardPlayerRecordField(uint32_t player)
    {
        S4R_COUNT_WRAPPER(CAIMain_ForwardPlayerRecordField);
        if (S4R_WRAPPER_VIRTUAL(CAIMain_ForwardPlayerRecordField))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 12))(this, player);
        else
            ForwardPlayerRecordField(static_cast<int>(player));
    }
    /* slot 12 (0x50B3C0, ret 4): forwards word 11 (+0x2C) of the record of player p to 0x5096A0 (cdecl, player and value).
     * The record is the dword at 0x805F50 + p * 0x17C (AIConstants.hpp). Static: it does not use this. */
    __attribute__((noinline)) static void ForwardPlayerRecordField(int player);
    /* 0x5096A0 (cdecl, two arguments: the player, the value; ret 0): adds the value to the counter of the player through the
     * original 0x4B7760 (the counter table at 0x7D1B68, 144 bytes a player, obfuscated field at +4; the layout is not named yet).
     * Callers: ForwardPlayerRecordField and the dark tribe tick. Static: it does not use this. */
    static void AddToPlayerCounter(uint32_t player, uint32_t value);
    /* 0x5096C0 (cdecl, two arguments: the player, the value; ret 0): subtracts the value from the counter of the player through
     * the original 0x4B77A0 (the counter the original 0x4B7760 adds to; the counter is clamped at 0). No caller in the sources yet.
     * Static: it does not use this. */
    static void SubtractFromPlayerCounter(uint32_t player, uint32_t value);
    /* 0x508FF0 (cdecl, no arguments; ret 0): the BB_Support trace level. The machine id (IAT 0x5C1038, stdcall, no arguments) of 1
     * enables trace level 0xBE (IAT 0x5C1078, stdcall, one argument); any other id disables it (IAT 0x5C1074, the same argument).
     * Called by Start. Static: it does not use this. */
    static void ApplyMachineTrace();
    /* 0x5096E0 (cdecl, four arguments: the player value, the candidate, the code, the count; ret 0): sends the recruit event 0x13B7
     * to the net (NetGame_Send 0x57C880 on the global at 0xA32A38): the key is candidate << 16 | code, where a code of -1 becomes 0x43.
     * The first send has the count 0; a second send with the count follows when the count is above zero (signed). Static. */
    static void SendRecruitEvent(uint32_t playerValue, uint32_t candidate, uint32_t code, int32_t count);
    /* 0x509730 (cdecl, four arguments: the player value, the key, the kind, the value; ret 0): one net send of 0x13B7 with the key
     * (key << 16 | kind) and the value plus 10000 (NetGame_Send 0x57C880). Static. */
    static void SendKindValue(uint32_t playerValue, uint32_t key, uint32_t kind, uint32_t value);
    /* 0x508EE0 (cdecl, two arguments: the player, the kind; ret 0): the counter of the kind for the player, the dword at
     * 0x72CDD8 + (kind + 67 * player) * 4 (the table's owner is not named). Static: it does not use this. */
    static uint32_t PlayerKindCount(uint32_t player, uint32_t kind);
    /* the counter at index (kind + 67 * player; the dword table at 0x72CDD8, one dword per index; the owner is not named) */
    static const uint32_t &PlayerKindCounter(uint32_t index) { return reinterpret_cast<const uint32_t *>(reinterpret_cast<uintptr_t>(game::simulation::CSettlers::ByteAt(0x988)))[index]; }
    /* 0x50E9A0 (cdecl, four arguments: x, y, from, to; ret 0): the event 2 move of the cell weights (the body is in CAIMain.cpp,
     * with TransferCellWeight's comment). Static: it does not use this. */
    static void TransferCellWeight(int x, int y, int from, int to);
    /* 0x50E900 (cdecl, ret 0): the cell update of (cellX, cellY) and its 3 x 3 block; the fallback of TransferCellWeight. Static. */
    static void UpdateCellNeighbourhood(int cellX, int cellY);
    /* 0x50E980 (cdecl, ret 0): UpdateCellNeighbourhood(x >> 4, y >> 4), the position (x, y) of the map (whole cells) to its block. Static. */
    static void UpdateAroundPosition(int x, int y);
    /* 0x50E890 (cdecl, no arguments, ret 0): StepCursor. When the flag at 0x805EC0 is set and the count at 0x805E28 is positive, it
       runs UpdateCellNeighbourhood at the cursor (x at 0x805EBC, y at 0x805EB8) that many times, moving the cursor along the
       rows of the map (limit at 0x805E3C); a wrap of the last row sets 0x805E2C to -1. */
    static void StepCursor();
    /* 0x509690 (cdecl, one argument (the player), ret 0): PlayerMana, the mana of the player (S4R_PlayerMana). */
    static int32_t PlayerMana(int player);
    /* 0x507950 (cdecl, one argument: the player; ret 0): the first value of an AI player. When HasPlayer (slot 10, 0x50B0C0) holds
     * for the player, it is the kind of the player's slot (CAIPlayerSlotTable::Instance().slots[player].kind); otherwise 0.
     * Callers: SearchCandidate (IBuildingRole) and the statistic of a player (CStatistic). Static. */
    static int32_t AiPlayerValue(int player);
    /* slot 13 (0x50B3F0, ret 4): the static object of a kind code: kind 0x1D gives 0x7D8FA8, 0x20 gives 0x7D8F98, 0x34 gives
     * 0x7D8968, 0x35 gives 0x7D8FC8, 0x36 gives 0x7D8FB8, every other kind gives null. Static. */
    static void *GlobalForKind(int kind);
    /* slot 14 (0x50B470, ret 4): a no-op with one argument. Static. */
    static void NoOpSlot14(int arg);
    /* 0x5085C0 (cdecl, no arguments, ret 0): the reset half of the part 0x508590 starts; clears the map width (0x7D8948),
       the AI random generator pointer (0x7D894C) and the game tick (0x7D8950). Called by Stop. */
    static void StopPartGlobals();
    /* 0x508590 (cdecl, no arguments, ret 0): the start half of the same part. Reads the map width (0x6829A8) and the object
       pointer at 0xA32A04 (its type is not named; the field at +0x4C is used as is), then stores the width (0x7D8948), the
       object's +0x4C (0x7D894C), clears the game tick (0x7D8950) and 0x7D8940. Still called by address from Start. Static. */
    static void StartPartGlobals();
    /* 0x5085E0 (cdecl, no arguments, ret 0): the AI tick of this frame: the game tick (0x7D8950) becomes the dword at +0x20 of
       the game clock object (the object at 0xA32A04, game::CGameClock::Tick). Called first by Update. Static. */
    static void SetTickValue();

    const void *vtable;                              /* +0x00: 0x5F6628 (set by the constructor) */
    uint8_t     active;                              /* +0x04: the manager is running (set by Start, cleared by Stop) */
    uint8_t     pad[3];
    uint32_t    flags;                               /* +0x08: bit p set = player p has an AI object (cleared by PlayerRemoved) */
    void       *players[9];                          /* +0x0C: the AI object of player p at index p (index 0 unused, 1..8) */
    uint8_t     scheduler[0x2C];                     /* +0x30: the scheduler (CAIScheduler.hpp, 0x2C bytes; typed by Scheduler()) */

    /* the scheduler object: a CAIScheduler (its list helpers are rebuilt; the byte array keeps CAIMain standard-layout) */
    agents::CAIScheduler *Scheduler() { return reinterpret_cast<agents::CAIScheduler *>(scheduler); }
    /* +0x5C: the evaluation sub-object, a CAIAgentEvaluation (CAIAgentEvaluation.hpp, 0x2C bytes: its CAIAgent part,
       then its index at +0x80 and its entries pointer at +0x84). Its index is the dword that Start sets to 1 (the
       original's "started" is this field; see BUGS.md row 108). */
    agents::CAIAgentEvaluation evaluation;

    /* the sub-object as its CAIAgent base (the scheduler's Init and the base's body take an agent) */
    agents::CAIAgent *SubObject() { return &evaluation; }
};
}

/* the evaluation member derives from CAIAgent, so CAIMain is not standard-layout: offsetof is used on purpose here */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::CAIMain, vtable) == 0x00, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, active) == 0x04, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, flags) == 0x08, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, players) == 0x0C, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, scheduler) == 0x30, "CAIMain layout");
static_assert(offsetof(game::ai::CAIMain, evaluation) == 0x5C, "CAIMain layout");
#pragma clang diagnostic pop

/* hook entry points (thiscall unless noted; the rebuilt code of CAIMain.cpp and CAIMain_Ctor.cpp) */
game::ai::CAIMain *CC_THISCALL S4R_CAIMain_Ctor(game::ai::CAIMain *self);     /* 0x50AE30 */
void CC_THISCALL S4R_CAIMain_DtorBody(game::ai::CAIMain *self);               /* 0x50ADE0 */
void CC_THISCALL S4R_CAIMain_Start(game::ai::CAIMain *self);                  /* 0x50AED0 (slot 3) */
void CC_CDECL S4R_CAIMain_ApplyMachineTrace(void);                      /* 0x508FF0 (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_SendRecruitEvent(uint32_t playerValue, uint32_t candidate, uint32_t code, int32_t count); /* 0x5096E0 (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_SendKindValue(uint32_t playerValue, uint32_t key, uint32_t kind, uint32_t value);          /* 0x509730 (cdecl, ret 0) */
void CC_THISCALL S4R_CAIMain_Stop(game::ai::CAIMain *self);                   /* 0x50AF40 (slot 5) */
void CC_CDECL S4R_CAIMain_StopPartGlobals_5085C0(void);                 /* 0x5085C0 (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_StartPartGlobals_508590(void);                /* 0x508590 (cdecl, ret 0) */
void CC_CDECL S4R_CAIMain_SetTickValue_5085E0(void);                    /* 0x5085E0 (cdecl, ret 0) */
bool CC_THISCALL S4R_CAIMain_IsActive(game::ai::CAIMain *self);               /* 0x50AF30 (slot 4) */
void CC_THISCALL S4R_CAIMain_Update(game::ai::CAIMain *self);                 /* 0x50AFC0 (slot 6) */
void CC_THISCALL S4R_CAIMain_PlayerAdded(game::ai::CAIMain *self, int player);   /* 0x50B020 (slot 7) */
void CC_THISCALL S4R_CAIMain_PlayerRemoved(game::ai::CAIMain *self, int player); /* 0x50B050 (slot 8) */
void CC_THISCALL S4R_CAIMain_RemoveAllPlayers(game::ai::CAIMain *self);       /* 0x50B0A0 (slot 9) */
bool CC_THISCALL S4R_CAIMain_HasPlayer(game::ai::CAIMain *self, int player);  /* 0x50B0C0 (slot 10) */
void CC_THISCALL S4R_CAIMain_CreatePlayer(game::ai::CAIMain *self, int player, io::stream::CMemStream *arg); /* 0x50AF80 */
void CC_CDECL S4R_CAIMain_SelectPlayerRows_4E6500(void);                 /* 0x4E6500 (cdecl, ret 0; CAIMainPlayerRows.cpp) */
void CC_THISCALL S4R_CAIMain_Event(game::ai::CAIMain *self, int type, int a, int b, int c); /* 0x50B0F0 (slot 11) */
void CC_THISCALL S4R_CAIMain_ForwardPlayerRecordField(game::ai::CAIMain *self, int player); /* 0x50B3C0 (slot 12) */
void *CC_THISCALL S4R_CAIMain_GlobalForKind(game::ai::CAIMain *self, int kind);           /* 0x50B3F0 (slot 13) */
void CC_THISCALL S4R_CAIMain_NoOpSlot14(game::ai::CAIMain *self, int arg);                /* 0x50B470 (slot 14) */
void CC_THISCALL S4R_CAIMain_Slot2(void);                                                 /* 0x50AEC0 (slot 2; naked, ends in the same tail jump; CAIMain.cpp) */
void CC_CDECL S4R_CAIMain_AddToPlayerCounter(uint32_t player, uint32_t value);            /* 0x5096A0 (ret 0) */
void CC_CDECL S4R_CAIMain_SubtractFromPlayerCounter(uint32_t player, uint32_t value);     /* 0x5096C0 (ret 0) */
uint32_t CC_CDECL S4R_CAIMain_PlayerKindCount(uint32_t player, uint32_t kind);  /* 0x508EE0 (ret 0) */
void CC_CDECL S4R_CAIMain_TransferCellWeight(int x, int y, int from, int to);            /* 0x50E9A0 (ret 0) */
void CC_CDECL S4R_CAIMain_UpdateCellNeighbourhood(int cellX, int cellY);                      /* 0x50E900 (ret 0) */
void CC_CDECL S4R_CAIMain_UpdateAroundPosition(int x, int y);                                 /* 0x50E980 (ret 0) */
void CC_CDECL S4R_CAIMain_StepCursor(void);                                                    /* 0x50E890 (ret 0) */
int32_t CC_CDECL S4R_CAIMain_PlayerMana(int32_t player);                                 /* 0x509690 (ret 0) */
int32_t CC_CDECL S4R_CAIMain_AiPlayerValue(int32_t player);                                    /* 0x507950 (ret 0) */
void CC_STDCALL S4R_CAIMain_Load(game::ai::CAIMain *self, io::stream::CMemStream *stream);                  /* 0x50B240 (slot 0, ret 8; CAIMain_Save.cpp) */
void CC_STDCALL S4R_CAIMain_Save(game::ai::CAIMain *self, io::stream::CMemStream *stream);                  /* 0x50B320 (slot 1, ret 8; CAIMain_Save.cpp) */

static_assert(sizeof(game::ai::CAIMain) <= sizeof S4R_AIMainStorage, "CAIMain storage");

#endif
