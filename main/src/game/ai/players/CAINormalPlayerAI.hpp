/* game/ai/players/CAINormalPlayerAI.hpp - CAINormalPlayerAI (primary vtable 0x5F6B8C, secondary 0x5F6B80 at +4): the normal AI
   of one player. It adds no fields to CAIPlayerAI. Its Load and Save run the base's and then handle the sector list: each
   sector is made by the factory 0x510330 and loaded or saved through its vtable. Namespace game::ai::players. */
#ifndef S4R_CAINORMALPLAYERAI_HPP
#define S4R_CAINORMALPLAYERAI_HPP

#include "msvc6.h"
#include "game/ai/players/CAIPlayerAI.hpp"

namespace game::ai::players {
class CAINormalPlayerAI final : public CAIPlayerAI {
public:
    /* 0x50DB70 (thiscall, the player; ret 4; returns this): the base constructor with the flag 0 */
    explicit CAINormalPlayerAI(int32_t player);

    /* slot 2 (0x50DCB0, thiscall, ret 0): the base's Initialize, then AddFreeObjectsToSlotList and AddChainSectors */
    void Initialize() override;
    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* secondary slot 0 (0x50DBA0), ret 8 */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* secondary slot 1 (0x50DC40), ret 8 */

    /* 0x50CCE0 (thiscall, no arguments; ret 0; not virtual): the chain-sector helper of Initialize. Up to eight sectors of the
     * player: for the building chain kinds 0x30, 0x2F and 0x2E, each cell the cursor reports whose record low word (0x5080F0) is
     * not the sectorNumber of a listed sector gets a new sector (0x510330) at the end of the list. */
    void AddChainSectors();
};
}

static_assert(sizeof(game::ai::players::CAINormalPlayerAI) == 0x2AC, "CAINormalPlayerAI adds no fields");

/* hook entry points (the rebuilt code of CAINormalPlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAINormalPlayerAI_Load(io::ISaveChunkObject *self, io::stream::CMemStream *stream);                /* 0x50DBA0 (slot 0) */
void *CC_THISCALL S4R_CAINormalPlayerAI_Construct(void *object, int32_t player);                                        /* 0x50DB70 (thiscall, ret 4; eax) */
void CC_THISCALL S4R_CAINormalPlayerAI_AddChainSectors(game::ai::players::CAINormalPlayerAI *self); /* 0x50CCE0 (thiscall, ret 0) */
void CC_STDCALL S4R_CAINormalPlayerAI_Save(io::ISaveChunkObject *self, io::stream::CMemStream *stream);                 /* 0x50DC40 (slot 1) */
void CC_THISCALL S4R_CAINormalPlayerAI_Slot5(game::ai::players::CAINormalPlayerAI *self);                              /* 0x50DCB0 (slot 2, ret 0) */

#endif
