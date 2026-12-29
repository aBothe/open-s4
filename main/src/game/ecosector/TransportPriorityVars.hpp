/* game/ecosector/TransportPriorityVars.hpp - TransportPriorityVars: the 117 variables of the section TransportPriority, by
   their key <TRIBE>_<GOOD> (names as in config/configvars.inc) */
#ifndef S4R_TRANSPORTPRIORITYVARS_HPP
#define S4R_TRANSPORTPRIORITYVARS_HPP

#include "config/ConfigVariables.hpp"
#include "config/CConfigVar.hpp"

namespace game::ecosector {

struct TransportPriorityVars {
    static const config::CStaticConfigVarInt &MayaAgave() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_AGAVE); }
    static const config::CStaticConfigVarInt &MayaArmor() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_ARMOR); }
    static const config::CStaticConfigVarInt &MayaAxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_AXE); }
    static const config::CStaticConfigVarInt &MayaBlowgun() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_BLOWGUN); }
    static const config::CStaticConfigVarInt &MayaBoard() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_BOARD); }
    static const config::CStaticConfigVarInt &MayaBow() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_BOW); }
    static const config::CStaticConfigVarInt &MayaBread() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_BREAD); }
    static const config::CStaticConfigVarInt &MayaCoal() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_COAL); }
    static const config::CStaticConfigVarInt &MayaFish() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_FISH); }
    static const config::CStaticConfigVarInt &MayaFlour() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_FLOUR); }
    static const config::CStaticConfigVarInt &MayaGoat() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_GOAT); }
    static const config::CStaticConfigVarInt &MayaGoldbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_GOLDBAR); }
    static const config::CStaticConfigVarInt &MayaGoldore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_GOLDORE); }
    static const config::CStaticConfigVarInt &MayaGrain() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_GRAIN); }
    static const config::CStaticConfigVarInt &MayaGunpowder() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_GUNPOWDER); }
    static const config::CStaticConfigVarInt &MayaHammer() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_HAMMER); }
    static const config::CStaticConfigVarInt &MayaIronbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_IRONBAR); }
    static const config::CStaticConfigVarInt &MayaIronore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_IRONORE); }
    static const config::CStaticConfigVarInt &MayaLog() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_LOG); }
    static const config::CStaticConfigVarInt &MayaMeat() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_MEAT); }
    static const config::CStaticConfigVarInt &MayaPickaxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_PICKAXE); }
    static const config::CStaticConfigVarInt &MayaRod() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_ROD); }
    static const config::CStaticConfigVarInt &MayaSaw() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_SAW); }
    static const config::CStaticConfigVarInt &MayaScythe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_SCYTHE); }
    static const config::CStaticConfigVarInt &MayaShovel() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_SHOVEL); }
    static const config::CStaticConfigVarInt &MayaStone() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_STONE); }
    static const config::CStaticConfigVarInt &MayaSulfur() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_SULFUR); }
    static const config::CStaticConfigVarInt &MayaSword() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_SWORD); }
    static const config::CStaticConfigVarInt &MayaTequila() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_TEQUILA); }
    static const config::CStaticConfigVarInt &MayaWater() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_MAYA_WATER); }
    static const config::CStaticConfigVarInt &RomanAmmo() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_AMMO); }
    static const config::CStaticConfigVarInt &RomanArmor() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_ARMOR); }
    static const config::CStaticConfigVarInt &RomanAxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_AXE); }
    static const config::CStaticConfigVarInt &RomanBoard() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_BOARD); }
    static const config::CStaticConfigVarInt &RomanBow() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_BOW); }
    static const config::CStaticConfigVarInt &RomanBread() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_BREAD); }
    static const config::CStaticConfigVarInt &RomanCoal() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_COAL); }
    static const config::CStaticConfigVarInt &RomanFish() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_FISH); }
    static const config::CStaticConfigVarInt &RomanFlour() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_FLOUR); }
    static const config::CStaticConfigVarInt &RomanGoldbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_GOLDBAR); }
    static const config::CStaticConfigVarInt &RomanGoldore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_GOLDORE); }
    static const config::CStaticConfigVarInt &RomanGrain() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_GRAIN); }
    static const config::CStaticConfigVarInt &RomanHammer() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_HAMMER); }
    static const config::CStaticConfigVarInt &RomanIronbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_IRONBAR); }
    static const config::CStaticConfigVarInt &RomanIronore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_IRONORE); }
    static const config::CStaticConfigVarInt &RomanLog() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_LOG); }
    static const config::CStaticConfigVarInt &RomanMeat() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_MEAT); }
    static const config::CStaticConfigVarInt &RomanPickaxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_PICKAXE); }
    static const config::CStaticConfigVarInt &RomanRod() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_ROD); }
    static const config::CStaticConfigVarInt &RomanSaw() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_SAW); }
    static const config::CStaticConfigVarInt &RomanScythe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_SCYTHE); }
    static const config::CStaticConfigVarInt &RomanSheep() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_SHEEP); }
    static const config::CStaticConfigVarInt &RomanShovel() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_SHOVEL); }
    static const config::CStaticConfigVarInt &RomanStone() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_STONE); }
    static const config::CStaticConfigVarInt &RomanSulfur() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_SULFUR); }
    static const config::CStaticConfigVarInt &RomanSword() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_SWORD); }
    static const config::CStaticConfigVarInt &RomanWater() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_WATER); }
    static const config::CStaticConfigVarInt &RomanWine() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_ROMAN_WINE); }
    static const config::CStaticConfigVarInt &TrojanArmor() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_ARMOR); }
    static const config::CStaticConfigVarInt &TrojanAxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_AXE); }
    static const config::CStaticConfigVarInt &TrojanBackpackcatapult() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_BACKPACKCATAPULT); }
    static const config::CStaticConfigVarInt &TrojanBoard() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_BOARD); }
    static const config::CStaticConfigVarInt &TrojanBow() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_BOW); }
    static const config::CStaticConfigVarInt &TrojanBread() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_BREAD); }
    static const config::CStaticConfigVarInt &TrojanCoal() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_COAL); }
    static const config::CStaticConfigVarInt &TrojanExplosivearrow() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_EXPLOSIVEARROW); }
    static const config::CStaticConfigVarInt &TrojanFish() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_FISH); }
    static const config::CStaticConfigVarInt &TrojanFlour() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_FLOUR); }
    static const config::CStaticConfigVarInt &TrojanGoldbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_GOLDBAR); }
    static const config::CStaticConfigVarInt &TrojanGoldore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_GOLDORE); }
    static const config::CStaticConfigVarInt &TrojanGoose() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_GOOSE); }
    static const config::CStaticConfigVarInt &TrojanGrain() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_GRAIN); }
    static const config::CStaticConfigVarInt &TrojanHammer() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_HAMMER); }
    static const config::CStaticConfigVarInt &TrojanIronbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_IRONBAR); }
    static const config::CStaticConfigVarInt &TrojanIronore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_IRONORE); }
    static const config::CStaticConfigVarInt &TrojanLog() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_LOG); }
    static const config::CStaticConfigVarInt &TrojanMeat() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_MEAT); }
    static const config::CStaticConfigVarInt &TrojanPickaxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_PICKAXE); }
    static const config::CStaticConfigVarInt &TrojanRod() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_ROD); }
    static const config::CStaticConfigVarInt &TrojanSaw() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SAW); }
    static const config::CStaticConfigVarInt &TrojanScythe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SCYTHE); }
    static const config::CStaticConfigVarInt &TrojanShovel() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SHOVEL); }
    static const config::CStaticConfigVarInt &TrojanStone() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_STONE); }
    static const config::CStaticConfigVarInt &TrojanSulfur() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SULFUR); }
    static const config::CStaticConfigVarInt &TrojanSunflower() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SUNFLOWER); }
    static const config::CStaticConfigVarInt &TrojanSunfloweroil() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SUNFLOWEROIL); }
    static const config::CStaticConfigVarInt &TrojanSword() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_SWORD); }
    static const config::CStaticConfigVarInt &TrojanWater() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_TROJAN_WATER); }
    static const config::CStaticConfigVarInt &VikingArmor() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_ARMOR); }
    static const config::CStaticConfigVarInt &VikingAxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_AXE); }
    static const config::CStaticConfigVarInt &VikingBattleaxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_BATTLEAXE); }
    static const config::CStaticConfigVarInt &VikingBoard() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_BOARD); }
    static const config::CStaticConfigVarInt &VikingBow() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_BOW); }
    static const config::CStaticConfigVarInt &VikingBread() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_BREAD); }
    static const config::CStaticConfigVarInt &VikingCoal() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_COAL); }
    static const config::CStaticConfigVarInt &VikingFish() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_FISH); }
    static const config::CStaticConfigVarInt &VikingFlour() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_FLOUR); }
    static const config::CStaticConfigVarInt &VikingGoldbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_GOLDBAR); }
    static const config::CStaticConfigVarInt &VikingGoldore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_GOLDORE); }
    static const config::CStaticConfigVarInt &VikingGrain() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_GRAIN); }
    static const config::CStaticConfigVarInt &VikingHammer() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_HAMMER); }
    static const config::CStaticConfigVarInt &VikingHoney() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_HONEY); }
    static const config::CStaticConfigVarInt &VikingIronbar() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_IRONBAR); }
    static const config::CStaticConfigVarInt &VikingIronore() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_IRONORE); }
    static const config::CStaticConfigVarInt &VikingLog() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_LOG); }
    static const config::CStaticConfigVarInt &VikingMead() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_MEAD); }
    static const config::CStaticConfigVarInt &VikingMeat() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_MEAT); }
    static const config::CStaticConfigVarInt &VikingPickaxe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_PICKAXE); }
    static const config::CStaticConfigVarInt &VikingPig() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_PIG); }
    static const config::CStaticConfigVarInt &VikingRod() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_ROD); }
    static const config::CStaticConfigVarInt &VikingSaw() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_SAW); }
    static const config::CStaticConfigVarInt &VikingScythe() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_SCYTHE); }
    static const config::CStaticConfigVarInt &VikingShovel() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_SHOVEL); }
    static const config::CStaticConfigVarInt &VikingStone() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_STONE); }
    static const config::CStaticConfigVarInt &VikingSulfur() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_SULFUR); }
    static const config::CStaticConfigVarInt &VikingSword() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_SWORD); }
    static const config::CStaticConfigVarInt &VikingWater() { return config::ConfigVariables::At(config::ConfigVariable::TransportPriority_VIKING_WATER); }
};

}

#endif
