/*
 * ObjectProcSlot.hpp - which object draw of GfxHardwareState::ObjectProcs draws what. The names come from screenshots of
 * a map with one slot switched off at a time; the classes ObjectDrawSlot<n> / ObjectDrawHardwareSlot<n> keep the number.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTPROCSLOT_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTPROCSLOT_HPP

namespace engine::gfxengine {

enum class ObjectProcSlot : int {
    Settler = 0,         /* records of kind 1: the settlers and soldiers */
    MapObject = 1,       /* trees, bushes, stones; also the icons drawn for the GUI */
    Ship = 2,            /* the ships, drawn after the other objects by their id (carts and war machines not checked) */
    Building = 3,        /* buildings, and the single object of SetGfxObject */
    BorderMarker = 4,    /* the red border stones of a territory */
    BuildingSpot = 5,    /* the markers of the places where a building can be placed */
    GroundAnimation = 6  /* the ground draws of the cell kinds: the glitter on the water */
};

} /* namespace engine::gfxengine */

#endif
