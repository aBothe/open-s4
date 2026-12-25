/**
 * @file PriestSpellEvent_4B7850.cpp
 * @brief S4R_PriestSpellEvent_4B7850 (0x4B7850, cdecl, three stack arguments, plain ret; PriestSpellEvent_4B7850.hpp)
 * @details
 *   Listing, in order (arguments: objectId at +4, arg4 at +8, arg5 at +0xC of the entry stack):
 *   - player = low byte of arg4; the player must be 1..NumPlayers (unsigned test); otherwise eax = NumPlayers and the
 *     function returns.
 *   - race = Info(player).race (the 0x30 record of 0x7D19B4).
 *   - spell = second byte of arg4; value = dword 2 + spell of the row at 0x5D78EC[race], clamped to 0..30 (a negative value
 *     gives 0).
 *   - duration = CPriestRole::SpellDuration(race, spell), then amount = CPriestRole::SpellAmount(race, spell) (its random
 *     number is drawn after the duration).
 *   - a 36-byte record (PriestSpellEventRecord) is filled and the thiscall handler 0x5D79C8[spell + 8 * race] is called with
 *     it (ecx = the record, no stack arguments).
 *   - SendTableEvent (0x4B4D50, the rebuilt S4R_EventSendTables_4B4D50) is called with (race, spell, high word of arg4,
 *     low word of arg5).
 *   The return: the original returns the eax of the last call (0x4B4D50). The rebuilt sender is void, so the valid path
 *   returns 0. Its only caller, the expiry table of CFutureEvents (Sweep), discards the result.
 */
#include "msvc6.h"
#include "game/CPlayerManager.hpp"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/PriestSpellEventRecord.hpp"
#include "game/roles/settlers/PriestSpellEvent_4B7850.hpp"
#include "game/simulation/EventSendTables.hpp"

/* the row pointers by race (dword at 0x5D78EC + 4 * race) and the thiscall handlers by [spell + 8 * race] (dword at 0x5D79C8) */
#define PRIEST_ROW_POINTERS   0x005D78ECu
#define PRIEST_HANDLER_TABLE  0x005D79C8u
/* the clamp of the row value (the original's 0x1E) */
#define PRIEST_VALUE_MAX      30u

int32_t CC_CDECL S4R_PriestSpellEvent_4B7850(uint32_t objectId, uint32_t arg4, uint32_t arg5)
{
    using game::CPlayerManager;
    using game::roles::settlers::CPriestRole;
    using game::roles::settlers::PriestSpellEventRecord;

    const uint32_t player = arg4 & 0xFFu;
    const uint32_t spell = (arg4 >> 8) & 0xFFu;
    const uint32_t argHighWord = arg4 >> 16;
    const uint32_t lowWordArg5 = arg5 & 0xFFFFu;
    const uint32_t highWordArg5 = arg5 >> 16;

    /* the player test is unsigned, as the original's jae: player 0 fails it */
    const uint32_t numPlayers = static_cast<uint32_t>(CPlayerManager::NumPlayers());
    if (player - 1u >= numPlayers)
        return static_cast<int32_t>(numPlayers);

    const uint32_t race = static_cast<uint32_t>(CPlayerManager::Info(static_cast<int>(player)).race);

    /* the row of the race: dword 2 + spell (the row's header is 8 bytes) */
    const uint32_t *row = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(
        reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(PRIEST_ROW_POINTERS))[race]));
    const int32_t rawValue = static_cast<int32_t>(row[2u + spell]);
    uint32_t clamped = 0;
    if (rawValue >= 0)
        clamped = (rawValue > static_cast<int32_t>(PRIEST_VALUE_MAX)) ? PRIEST_VALUE_MAX : static_cast<uint32_t>(rawValue);

    const int32_t duration = CPriestRole::SpellDuration(static_cast<int32_t>(race), static_cast<int32_t>(spell));
    const int32_t amount = CPriestRole::SpellAmount(static_cast<int32_t>(race), static_cast<int32_t>(spell));

    PriestSpellEventRecord rec;
    rec.player = player;
    rec.race = race;
    rec.argHighWord = argHighWord;
    rec.lowWordArg5 = lowWordArg5;
    rec.clampedValue = clamped;
    rec.amount = static_cast<uint32_t>(amount);
    rec.duration = static_cast<uint32_t>(duration);
    rec.highWordArg5 = highWordArg5;
    rec.objectId = objectId;

    /* the handler of (race, spell): thiscall with the record as this and no stack arguments */
    void *const *handlers = reinterpret_cast<void *const *>(static_cast<uintptr_t>(PRIEST_HANDLER_TABLE));
    void *handler = handlers[spell + 8u * race];
    reinterpret_cast<void(CC_THISCALL *)(void *)>(handler)(&rec);

    /* SendTableEvent (the original pushes arg5's low word first and the race last; the arguments are (race, spell, high arg4,
       low arg5) in the callee's order) */
    S4R_EventSendTables_4B4D50(static_cast<int>(race), static_cast<int>(spell), static_cast<int>(argHighWord),
                               static_cast<int>(lowWordArg5));
    return 0;
}
