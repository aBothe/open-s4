/*
 * EcoNode.hpp - a node of an EcoNodeList in EconomyAI.dll. Field names are guesses from the ported functions (where a
 * field is only read or written with a value, it is named after that use). Only the offsets the ported code touches are
 * declared; unknown00, unknown18 and so on are gaps the code does not read. The record is larger than the last field.
 */
#ifndef S4R_ECONOMYAI_ECONODE_HPP
#define S4R_ECONOMYAI_ECONODE_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoNodeGroup;

struct EcoNode {
    int32_t unknown00;             /* +0x00 */
    EcoNode *next;                 /* +0x04 next node in the list, NULL at the end */
    int32_t index;                 /* +0x08 position number, renumbered by the list */
    int32_t id;                    /* +0x0C */
    int32_t kind;                  /* +0x10 EcoNodeKind */
    int32_t stateFlag;             /* +0x14 */
    int32_t field18;               /* +0x18: returned by EcoNodeRegistry::FindField18ByKeyAndId (meaning not known) */
    int32_t value1C;               /* +0x1C: the sixth argument of AddNumberedNode (meaning not known) */
    int32_t linkedId;              /* +0x20 id of the node this one links to */
    uint8_t unknown24[4];          /* +0x24 */
    uint8_t flag28;                /* +0x28: the fifth argument of AddNumberedNode; ScoreNode reads it signed */
    uint8_t unknown29[3];          /* +0x29 */
    int32_t field2C;               /* +0x2C */
    int32_t field30;               /* +0x30 */
    int32_t field34;               /* +0x34 */
    int32_t field38;               /* +0x38 */
    int32_t field3C;               /* +0x3C */
    int32_t field40;               /* +0x40 */
    int32_t state44;               /* +0x44 */
    union {
        int32_t state48;           /* +0x48 for the kinds that store a state here (5) */
        EcoNodeGroup *group48;     /* +0x48 for kind B: a group whose mode24 is read */
    };
    int32_t idListHead;            /* +0x4C zero-terminated list of ids; the list continues at +0x50, +0x54, ... */
    uint8_t unknown50[4];          /* +0x50 */
    int32_t field54;               /* +0x54: an entry of the id list at idListHead; CountKind2RecordsByKey54 compares it with its key */
    int32_t state58;               /* +0x58 */
    int32_t field5C;               /* +0x5C */
    int32_t field60;               /* +0x60 */
    EcoNodeGroup *group64;         /* +0x64 group whose mode24 is read for kind A */
    uint8_t unknown68[4];          /* +0x68 */
    int32_t field6C;               /* +0x6C */
};

static_assert(offsetof(EcoNode, value1C) == 0x1C, "EcoNode::value1C");
static_assert(offsetof(EcoNode, flag28) == 0x28, "EcoNode::flag28");
static_assert(offsetof(EcoNode, next) == 0x04, "EcoNode::next");
static_assert(offsetof(EcoNode, index) == 0x08, "EcoNode::index");
static_assert(offsetof(EcoNode, id) == 0x0C, "EcoNode::id");
static_assert(offsetof(EcoNode, kind) == 0x10, "EcoNode::kind");
static_assert(offsetof(EcoNode, stateFlag) == 0x14, "EcoNode::stateFlag");
static_assert(offsetof(EcoNode, linkedId) == 0x20, "EcoNode::linkedId");
static_assert(offsetof(EcoNode, field2C) == 0x2C, "EcoNode::field2C");
static_assert(offsetof(EcoNode, field30) == 0x30, "EcoNode::field30");
static_assert(offsetof(EcoNode, field34) == 0x34, "EcoNode::field34");
static_assert(offsetof(EcoNode, field38) == 0x38, "EcoNode::field38");
static_assert(offsetof(EcoNode, field3C) == 0x3C, "EcoNode::field3C");
static_assert(offsetof(EcoNode, field40) == 0x40, "EcoNode::field40");
static_assert(offsetof(EcoNode, state44) == 0x44, "EcoNode::state44");
static_assert(offsetof(EcoNode, state48) == 0x48, "EcoNode::state48");
static_assert(offsetof(EcoNode, idListHead) == 0x4C, "EcoNode::idListHead");
static_assert(offsetof(EcoNode, state58) == 0x58, "EcoNode::state58");
static_assert(offsetof(EcoNode, field5C) == 0x5C, "EcoNode::field5C");
static_assert(offsetof(EcoNode, field60) == 0x60, "EcoNode::field60");
static_assert(offsetof(EcoNode, group64) == 0x64, "EcoNode::group64");
static_assert(offsetof(EcoNode, field6C) == 0x6C, "EcoNode::field6C");

} /* namespace engine::economyai */

#endif
