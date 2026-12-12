/* game/movement/WalkKinds.hpp - the walker kinds: the constructor and the end of state 6 of each kind, looked up by kind.
   CWalking::Create (0x5257F0) and CWalkingBase::Walk (0x5240CA) use only this table. The parent folder registers its own
   kinds (RegisterBuiltin); a subfolder registers its kind at startup (the ship: game::movement::ship::CWalkingShip::RegisterKind),
   so the parent never includes a subfolder's header. */
#ifndef S4R_WALKKINDS_HPP
#define S4R_WALKKINDS_HPP

#include "msvc6.h"

namespace game {
namespace movement {

class CWalking;
struct WalkFrame;

/* builds a walker of a kind in the allocated 0xC0-byte object; arg is the argument Create got (a kind that takes none ignores it) */
typedef CWalking *(*WalkConstructor)(CWalking *self, int arg);
/* the end of state 6 of a kind (CWalking_Walk.cpp, WalkCommon): true when the call ends with the value ret */
typedef bool (*WalkEndHandler)(CWalking *w, WalkFrame &f, int &ret, int dir);

class WalkKinds {
public:
    /* the kinds of the parent folder: 0 (Normal), 1 (Worker) and 3 (Catapult); no end handler */
    static void RegisterBuiltin();
    /* registers a kind: its constructor and its end handler (NULL when the base's end of state 6 is kept). Kinds outside 0..7 are ignored */
    static void Register(int kind, WalkConstructor construct, WalkEndHandler walkEnd);
    /* the constructor of a kind, NULL for a kind that is not registered */
    static WalkConstructor Constructor(int kind);
    /* the end handler of a kind, NULL when the kind has none */
    static WalkEndHandler WalkEnd(int kind);

    /* the original's switch took the kinds 0, 1, 3 and 4 */
    static const int KIND_COUNT = 8;

private:
    static WalkConstructor sConstructors[KIND_COUNT];
    static WalkEndHandler sWalkEnd[KIND_COUNT];
};

}
}

#endif