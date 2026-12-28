/* game/ecosector/TransportPriorityVars.hpp - TransportPriorityVars: the 117 variables of the section TransportPriority, by
   their key <TRIBE>_<GOOD> (addresses and keys as in config/configvars.inc) */
#ifndef S4R_TRANSPORTPRIORITYVARS_HPP
#define S4R_TRANSPORTPRIORITYVARS_HPP

#include "config/CConfigVar.hpp"

namespace game::ecosector {

struct TransportPriorityVars {
    static const config::CStaticConfigVarInt &MayaAgave() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007938B0)); }
    static const config::CStaticConfigVarInt &MayaArmor() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793820)); }
    static const config::CStaticConfigVarInt &MayaAxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007937E0)); }
    static const config::CStaticConfigVarInt &MayaBlowgun() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793870)); }
    static const config::CStaticConfigVarInt &MayaBoard() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007938A0)); }
    static const config::CStaticConfigVarInt &MayaBow() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793EF0)); }
    static const config::CStaticConfigVarInt &MayaBread() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793BD0)); }
    static const config::CStaticConfigVarInt &MayaCoal() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793920)); }
    static const config::CStaticConfigVarInt &MayaFish() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C60)); }
    static const config::CStaticConfigVarInt &MayaFlour() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C80)); }
    static const config::CStaticConfigVarInt &MayaGoat() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007938D0)); }
    static const config::CStaticConfigVarInt &MayaGoldbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B60)); }
    static const config::CStaticConfigVarInt &MayaGoldore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793AB0)); }
    static const config::CStaticConfigVarInt &MayaGrain() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793BF0)); }
    static const config::CStaticConfigVarInt &MayaGunpowder() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793880)); }
    static const config::CStaticConfigVarInt &MayaHammer() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D60)); }
    static const config::CStaticConfigVarInt &MayaIronbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007937F0)); }
    static const config::CStaticConfigVarInt &MayaIronore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A10)); }
    static const config::CStaticConfigVarInt &MayaLog() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A80)); }
    static const config::CStaticConfigVarInt &MayaMeat() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E80)); }
    static const config::CStaticConfigVarInt &MayaPickaxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C00)); }
    static const config::CStaticConfigVarInt &MayaRod() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793CF0)); }
    static const config::CStaticConfigVarInt &MayaSaw() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793830)); }
    static const config::CStaticConfigVarInt &MayaScythe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A70)); }
    static const config::CStaticConfigVarInt &MayaShovel() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C40)); }
    static const config::CStaticConfigVarInt &MayaStone() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793EE0)); }
    static const config::CStaticConfigVarInt &MayaSulfur() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E20)); }
    static const config::CStaticConfigVarInt &MayaSword() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793800)); }
    static const config::CStaticConfigVarInt &MayaTequila() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C10)); }
    static const config::CStaticConfigVarInt &MayaWater() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007937D0)); }
    static const config::CStaticConfigVarInt &RomanAmmo() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793EA0)); }
    static const config::CStaticConfigVarInt &RomanArmor() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793960)); }
    static const config::CStaticConfigVarInt &RomanAxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793980)); }
    static const config::CStaticConfigVarInt &RomanBoard() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793CA0)); }
    static const config::CStaticConfigVarInt &RomanBow() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007939A0)); }
    static const config::CStaticConfigVarInt &RomanBread() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A60)); }
    static const config::CStaticConfigVarInt &RomanCoal() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793DF0)); }
    static const config::CStaticConfigVarInt &RomanFish() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E70)); }
    static const config::CStaticConfigVarInt &RomanFlour() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793900)); }
    static const config::CStaticConfigVarInt &RomanGoldbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A50)); }
    static const config::CStaticConfigVarInt &RomanGoldore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793910)); }
    static const config::CStaticConfigVarInt &RomanGrain() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793950)); }
    static const config::CStaticConfigVarInt &RomanHammer() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007939F0)); }
    static const config::CStaticConfigVarInt &RomanIronbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793930)); }
    static const config::CStaticConfigVarInt &RomanIronore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793DE0)); }
    static const config::CStaticConfigVarInt &RomanLog() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007939B0)); }
    static const config::CStaticConfigVarInt &RomanMeat() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E90)); }
    static const config::CStaticConfigVarInt &RomanPickaxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793BB0)); }
    static const config::CStaticConfigVarInt &RomanRod() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B20)); }
    static const config::CStaticConfigVarInt &RomanSaw() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D30)); }
    static const config::CStaticConfigVarInt &RomanScythe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B90)); }
    static const config::CStaticConfigVarInt &RomanSheep() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B50)); }
    static const config::CStaticConfigVarInt &RomanShovel() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793940)); }
    static const config::CStaticConfigVarInt &RomanStone() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C90)); }
    static const config::CStaticConfigVarInt &RomanSulfur() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793AC0)); }
    static const config::CStaticConfigVarInt &RomanSword() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B00)); }
    static const config::CStaticConfigVarInt &RomanWater() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B40)); }
    static const config::CStaticConfigVarInt &RomanWine() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793DD0)); }
    static const config::CStaticConfigVarInt &TrojanArmor() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793AE0)); }
    static const config::CStaticConfigVarInt &TrojanAxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793840)); }
    static const config::CStaticConfigVarInt &TrojanBackpackcatapult() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D20)); }
    static const config::CStaticConfigVarInt &TrojanBoard() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007939E0)); }
    static const config::CStaticConfigVarInt &TrojanBow() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007939C0)); }
    static const config::CStaticConfigVarInt &TrojanBread() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007939D0)); }
    static const config::CStaticConfigVarInt &TrojanCoal() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793860)); }
    static const config::CStaticConfigVarInt &TrojanExplosivearrow() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793F10)); }
    static const config::CStaticConfigVarInt &TrojanFish() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793CE0)); }
    static const config::CStaticConfigVarInt &TrojanFlour() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E60)); }
    static const config::CStaticConfigVarInt &TrojanGoldbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A90)); }
    static const config::CStaticConfigVarInt &TrojanGoldore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D70)); }
    static const config::CStaticConfigVarInt &TrojanGoose() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793850)); }
    static const config::CStaticConfigVarInt &TrojanGrain() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D90)); }
    static const config::CStaticConfigVarInt &TrojanHammer() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A20)); }
    static const config::CStaticConfigVarInt &TrojanIronbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793AF0)); }
    static const config::CStaticConfigVarInt &TrojanIronore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B30)); }
    static const config::CStaticConfigVarInt &TrojanLog() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793BA0)); }
    static const config::CStaticConfigVarInt &TrojanMeat() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793EC0)); }
    static const config::CStaticConfigVarInt &TrojanPickaxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E10)); }
    static const config::CStaticConfigVarInt &TrojanRod() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793CB0)); }
    static const config::CStaticConfigVarInt &TrojanSaw() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793ED0)); }
    static const config::CStaticConfigVarInt &TrojanScythe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793BC0)); }
    static const config::CStaticConfigVarInt &TrojanShovel() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007938F0)); }
    static const config::CStaticConfigVarInt &TrojanStone() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D80)); }
    static const config::CStaticConfigVarInt &TrojanSulfur() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A40)); }
    static const config::CStaticConfigVarInt &TrojanSunflower() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B10)); }
    static const config::CStaticConfigVarInt &TrojanSunfloweroil() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793DB0)); }
    static const config::CStaticConfigVarInt &TrojanSword() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793EB0)); }
    static const config::CStaticConfigVarInt &TrojanWater() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793AD0)); }
    static const config::CStaticConfigVarInt &VikingArmor() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793DA0)); }
    static const config::CStaticConfigVarInt &VikingAxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793DC0)); }
    static const config::CStaticConfigVarInt &VikingBattleaxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B80)); }
    static const config::CStaticConfigVarInt &VikingBoard() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E40)); }
    static const config::CStaticConfigVarInt &VikingBow() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793B70)); }
    static const config::CStaticConfigVarInt &VikingBread() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C70)); }
    static const config::CStaticConfigVarInt &VikingCoal() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793CC0)); }
    static const config::CStaticConfigVarInt &VikingFish() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D00)); }
    static const config::CStaticConfigVarInt &VikingFlour() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D10)); }
    static const config::CStaticConfigVarInt &VikingGoldbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793BE0)); }
    static const config::CStaticConfigVarInt &VikingGoldore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C30)); }
    static const config::CStaticConfigVarInt &VikingGrain() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C50)); }
    static const config::CStaticConfigVarInt &VikingHammer() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793990)); }
    static const config::CStaticConfigVarInt &VikingHoney() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E00)); }
    static const config::CStaticConfigVarInt &VikingIronbar() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793C20)); }
    static const config::CStaticConfigVarInt &VikingIronore() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793970)); }
    static const config::CStaticConfigVarInt &VikingLog() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E30)); }
    static const config::CStaticConfigVarInt &VikingMead() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793CD0)); }
    static const config::CStaticConfigVarInt &VikingMeat() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007938C0)); }
    static const config::CStaticConfigVarInt &VikingPickaxe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793810)); }
    static const config::CStaticConfigVarInt &VikingPig() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D40)); }
    static const config::CStaticConfigVarInt &VikingRod() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793F00)); }
    static const config::CStaticConfigVarInt &VikingSaw() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793E50)); }
    static const config::CStaticConfigVarInt &VikingScythe() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793AA0)); }
    static const config::CStaticConfigVarInt &VikingShovel() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A30)); }
    static const config::CStaticConfigVarInt &VikingStone() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x007938E0)); }
    static const config::CStaticConfigVarInt &VikingSulfur() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793A00)); }
    static const config::CStaticConfigVarInt &VikingSword() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793890)); }
    static const config::CStaticConfigVarInt &VikingWater() { return GAME_VAR(const config::CStaticConfigVarInt, EXE_ADDRESS(0x00793D50)); }
};

}

#endif
