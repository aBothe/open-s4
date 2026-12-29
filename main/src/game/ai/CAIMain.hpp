/* game/ai/CAIMain.hpp - CAIMain (RTTI name, vtable 0x5F6628, interface IAIMain, IAIMain.hpp): the AI manager of the game.
   The object is the static one at 0x7D8FE0 (the .data initializer of g_pAI, 0x65F01C, holds its address, and the
   static constructor 0x50ADB0 -> 0x50AE30 constructs it; the rebuild's initialiser list does it by placement new). It keeps one AI player object per player (players 1..8, a
   pointer each; a players::CAINormalPlayerAI or CAIDarkTribePlayerAI), a bit per player in `flags`, the
   scheduler at +0x30 (agents::CAIScheduler, an agent with the child list; the list helpers are rebuilt, the ctor and tick are not),
   a sub-object at +0x5C (agents::CAIAgentEvaluation, see SubObject) and the active flag at +4. The same pointer is also used by the event
   code of the eco sector manager and the roles (vtable slot 11). */
#ifndef S4R_CAIMAIN_HPP
#define S4R_CAIMAIN_HPP

#include "game/simulation/CSettlers.hpp"
#include "msvc6.h"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/agents/CAIAgentEvaluation.hpp"
#include "game/ai/IAIMain.hpp"
#include "game/map/MapPosition.hpp"
#include "WrapperTrace.hpp"

/* the AI manager object (0x7D8FE0 in the original); a named symbol for the thunk that loads its address */
extern "C" uint8_t S4R_AIMainStorage[0x88];

namespace game::ai::players {
class CAIPlayerAI;
}

namespace game::ai {
class CAIMain final : public IAIMain {
public:
    /* the object at 0x7D8FE0 */
    static CAIMain &Instance() { return reinterpret_cast<CAIMain &>(S4R_AIMainStorage); }
    /* g_pAI at 0x65F01C: the pointer to the AI manager (equal to &Instance() at start-up) */
    static CAIMain *Current() { return &Instance(); }
    /* the game tick of the AI (0x7D8950; the tick value every agent compares its times with; set by SetTickValue, cleared by the part globals) */
    static uint32_t &GameTick() { static uint32_t value{}; return value; }
    /* the value written by the save after the version (0x7D8940; read by the load, not traced) */
    static uint32_t &SaveValue() { static uint32_t value{}; return value; }
    /* the squad type table (0x5F75C0 of the original): one dword per type argument, the chain index of the type
       (AttachMembers, the squad managers); the task forces read the same dwords as their subtype list
       (CAITaskForce::SetSubtype) and as the case index of their kind */
    static constexpr uint32_t kSquadTypes[15] = {0, 1, 2, 2, 2, 2, 2, 2, 3, 4, 5, 6, 7, 8, 6338160};
    static const uint32_t *SquadTypeTable() { return kSquadTypes; }

    CAIMain();                                       /* 0x50AE30 (ret 0): the constructor */
    ~CAIMain();                                      /* 0x50ADE0 (ret 0): destroys the evaluation agent and the scheduler */

    /* the vtable slots, in the order of IAIMain; the S4R_ hook entries below are thunks to them */
    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* slot 0 (0x50B240, ret 8; CAIMain_Save.cpp) */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* slot 1 (0x50B320, ret 8; CAIMain_Save.cpp) */
    __attribute__((naked)) void Slot2() override;    /* slot 2 (0x50AEC0): a tail jump to the scripting object's slot 0 */
    void Start() override;                           /* slot 3 (0x50AED0): stops, clears the players, starts the parts, sets +4 and +0x80 */
    __attribute__((noinline)) bool IsActive() override; /* slot 4 (0x50AF30): the active flag at +4 */
    void Stop() override;                            /* slot 5 (0x50AF40): when active: removes the players, stops the parts, clears +4 */
    void Update() override;                          /* slot 6 (0x50AFC0): the tick of the AI */
    void PlayerAdded(int player) override;           /* slot 7 (0x50B020): an AI player takes over; creates its object if the player has none */
    void PlayerRemoved(int player) override;         /* slot 8 (0x50B050): a player leaves; deletes its object and clears its bit */
    void RemoveAllPlayers() override;                /* slot 9 (0x50B0A0): PlayerRemoved for players 1..8 */
    __attribute__((noinline)) bool HasPlayer(int player) override; /* slot 10 (0x50B0C0): active and the player has an AI object */
    void Event(int type, game::map::MapPosition a, int b, int c) override; /* slot 11 (0x50B0F0): the event call of the GUI and the eco sectors */
    /* slot 12 (0x50B3C0, ret 4): forwards word 11 (+0x2C) of the record of player p to 0x5096A0 (cdecl, player and value).
     * The record is the dword at 0x805F50 + p * 0x17C (AIConstants.hpp). */
    __attribute__((noinline)) void ForwardPlayerRecordField(int player) override;
    void *ObjectForKind(int kind) override;          /* slot 13 (0x50B3F0): GlobalForKind */
    void NoOpSlot14(int arg) override;               /* slot 14 (0x50B470, ret 4): a no-op with one argument */

    /* 0x50AF80 (creator, not a slot): makes the object of a player (arg: the load stream or 0) */
    void CreatePlayer(int player, io::stream::CMemStream *arg);        /* 0x50AF80 (creator, not a slot): makes the object of a player (arg: the load stream or 0) */

    /* the slots above under the names the callers outside use; the class is final, so each is a direct call */
    bool CallIsActive()
    {
        S4R_COUNT_WRAPPER(CAIMain_IsActive);
        return IsActive();
    }
    bool CallHasPlayer(int player)
    {
        S4R_COUNT_WRAPPER(CAIMain_HasPlayer);
        return HasPlayer(player);
    }
    /* HasPlayer as a full dword (the original's eax is 0 or 1): the Lua callers keep it */
    uint32_t CallHasPlayerWord(int player) { return HasPlayer(player) ? 1u : 0u; }
    /* slot 11 for callers that keep eax; the slot has no result, so 0 */
    uint32_t CallEvent(uint32_t type, int32_t a, int32_t b, int32_t c)
    {
        Event(static_cast<int>(type), a, b, c);
        return 0;
    }
    void CallForwardPlayerRecordField(uint32_t player)
    {
        S4R_COUNT_WRAPPER(CAIMain_ForwardPlayerRecordField);
        ForwardPlayerRecordField(static_cast<int>(player));
    }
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
    /* the body of slot 13 (0x50B3F0): the static object of a kind code: kind 0x1D gives 0x7D8FA8, 0x20 gives 0x7D8F98, 0x34 gives
     * 0x7D8968, 0x35 gives 0x7D8FC8, 0x36 gives 0x7D8FB8, every other kind gives null. Static. */
    static void *GlobalForKind(int kind);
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

    uint8_t     active;                              /* +0x04: the manager is running (set by Start, cleared by Stop) */
    uint8_t     pad[3];
    uint32_t    flags;                               /* +0x08: bit p set = player p has an AI object (cleared by PlayerRemoved) */
    players::CAIPlayerAI *players[9];                /* +0x0C: the AI object of player p at index p (index 0 unused, 1..8) */
    uint8_t     scheduler[0x2C];                     /* +0x30: the scheduler (CAIScheduler.hpp, 0x2C bytes; typed by Scheduler()) */

    /* the scheduler object: a CAIScheduler (its list helpers are rebuilt; the byte array keeps CAIMain standard-layout) */
    agents::CAIScheduler *Scheduler() { return reinterpret_cast<agents::CAIScheduler *>(scheduler); }
    /* +0x5C: the evaluation sub-object, a CAIAgentEvaluation (CAIAgentEvaluation.hpp, 0x2C bytes: its CAIAgent part,
       then its index at +0x80 and its entries pointer at +0x84). Its index is the dword that Start sets to 1 (the
       original's "started" is this field; see BUGS.md row 108). */
    union { agents::CAIAgentEvaluation evaluation; }; /* built and destroyed by the constructor and destructor */

    /* the sub-object as its CAIAgent base (the scheduler's Init and the base's body take an agent) */
    agents::CAIAgent *SubObject() { return &evaluation; }
};
}

/* CAIMain is polymorphic, so offsetof is used on purpose here */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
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

static_assert(sizeof(game::ai::CAIMain) == sizeof S4R_AIMainStorage, "CAIMain size");

#endif
