/* game/ai/IAIMain.hpp - IAIMain (RTTI name, vtable 0x5F6668): the interface of the AI manager. A chunk object (Load, Save)
   with thirteen further slots, all thiscall. Code outside the class calls some of them by their index, so the order is fixed.
   Method names other than those of the logged calls are guesses. */
#ifndef S4R_IAIMAIN_HPP
#define S4R_IAIMAIN_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "io/ISaveChunkObject.hpp"

namespace game::ai {
class IAIMain : public io::ISaveChunkObject {
public:
    virtual void Slot2() = 0;                               /* slot 2: forwards to the AI scripting object */
    virtual void Start() = 0;                               /* slot 3, ret 0 */
    virtual bool IsActive() = 0;                            /* slot 4, ret 0 */
    virtual void Stop() = 0;                                /* slot 5, ret 0 */
    virtual void Update() = 0;                              /* slot 6, ret 0 */
    virtual void PlayerAdded(int player) = 0;               /* slot 7, ret 4 */
    virtual void PlayerRemoved(int player) = 0;             /* slot 8, ret 4 */
    virtual void RemoveAllPlayers() = 0;                    /* slot 9, ret 0 */
    virtual bool HasPlayer(int player) = 0;                 /* slot 10, ret 4 */
    virtual void Event(int type, game::map::MapPosition a, int b, int c) = 0; /* slot 11, ret 0x10 */
    virtual void ForwardPlayerRecordField(int player) = 0;  /* slot 12, ret 4 */
    virtual void *ObjectForKind(int kind) = 0;              /* slot 13, ret 4 */
    virtual void NoOpSlot14(int arg) = 0;                   /* slot 14, ret 4 */
};
}

#endif
