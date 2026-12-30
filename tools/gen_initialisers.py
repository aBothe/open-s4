#!/usr/bin/env python3
"""Writes main/src/startup/InitialiserList.inc: the static initializers of S4_Main.exe as C++, in the order of the exe's
table, so that the game starts without running them (docs/independence.md, step 1).

usage: gen_initialisers.py <S4_Main.exe 2.50.1516>

The table (0x625000 to 0x626500) holds VC6 initializers: an entry calls a constructor stub and jumps to a registrar
that passes a destructor to atexit. An entry becomes a call of the rebuilt function hooked there, of a rebuilt
constructor with the stub's arguments, or the stub's stores written out. What the generator cannot write is named
Initialise_<address> or Destroy_<address> and written by hand in main/src/startup/CustomInitialisers_*.cpp; the
generator prints that list. The file it writes is included by GameStart.cpp, which sees all the declarations.
"""
import bisect
import collections
import os
import re
import struct
import sys

import capstone
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(HERE, "..", "main", "src")
TABLE = range(0x625000, 0x626500, 4)
ATEXIT = 0x5B0204

# the CRT's __stdcall helpers that are rebuilt (the array constructor and destructor iterators); every other rebuilt
# function a stub calls with ecx set is __thiscall
STANDARD_CALLS = {0x5B0286, 0x5B03B6}

# Hooked functions whose C++ signature is not "this pointer, then the pushed values".
# These take what the original found in a leftover register or stack byte; the game does not use it, 0 stands for it.
LEFTOVER_ARGUMENT = re.compile(r"S4R_(StaticStringInit_(?!4D6280|4DCF20|4DE410|4E9DC0)\w+|ByteKeyTreeInsert\w+|InitTables4B0AA0)$")
# these ignore the object the stub loads into ecx
WITHOUT_THIS = {"S4R_ClearFlagByteAt6E4F74_420960", "S4R_ShipRegistry_DecCounter"}
# these are declared __fastcall, so the object is their first parameter
# IncCounter only hands its argument back, which the list does not read: 0, not the address of the exe's object
FASTCALL = {"S4R_ShipRegistry_IncCounter": "0", "S4R_CTiling_ResetBlockTable": "reinterpret_cast<void *>(0x%08Xu)"}

# Constructor stubs left out, with their destructors: the static objects of the old XML parser. The parser is replaced
# (tools/excluded.txt); what still reads their addresses only compares them.
DROPPED = {0x58E3B0, 0x58E4D0, 0x58E5F0, 0x58E760, 0x58E940, 0x590FD0}

# Constructors of converted classes: no hook row (the object is ours), but the start-up list still calls them.
CONSTRUCTORS = {0x4E1990: "game::info::CInstallationInfo::ConstructInstance();",
                0x4F0660: "game::CMapCheck::ConstructInstance();",
                0x4F0650: "game::CMapCheck::ConstructInstance();",
                0x4BBE20: "game::CTutorial::ConstructInstance();",
                0x4E3B20: "CErrorMessages::ConstructInstance();",
                0x4E2590: "S4R_CClipboard_ConstructInstance();",
                0x004A8CA0: "game::info::CInfoExchangeEx::ConstructInstance();",
                0x004A8CE0: "game::info::CInfoExchangeInt::ConstructInstance();",
                0x004A8D20: "game::info::CBuildingInfoEx::ConstructInstance();",
                0x004A8D60: "game::info::CBuildingSiteInfo::ConstructInstance();",
                0x004A8DA0: "game::info::CResourceCollectorInfo::ConstructInstance();",
                0x004A8DE0: "game::info::CResourceUpgradeInfo::ConstructInstance();",
                0x004A8E20: "game::info::CMilitaryBuildingInfo::ConstructInstance();",
                0x004A8E60: "game::info::CPortInfo::ConstructInstance();",
                0x004A8EA0: "game::info::CStorageInfo::ConstructInstance();",
                0x004A8EE0: "game::info::CSmallTempleInfo::ConstructInstance();",
                0x004A8F20: "game::info::CBarracksInfo::ConstructInstance();",
                0x004A8F60: "game::info::CVehicleProductionInfo::ConstructInstance();",
                0x004A8FA0: "game::info::CSoldierInfo::ConstructInstance();",
                0x004A8FE0: "game::info::CSpecialistsInfo::ConstructInstance();",
                0x004A9020: "game::info::CVehicleInfo::ConstructInstance();",
                0x004A9060: "game::info::CVehicleLoadInfo::ConstructInstance();",
                0x004A90A0: "game::info::CFerryLoadInfo::ConstructInstance();",
                0x004A9120: "game::info::CSettlerStatisticInfo::ConstructInstance();",
                0x004A9160: "game::info::CSettlerProductionInfo::ConstructInstance();",
                0x004A91A0: "game::info::CFreeCarrierInfo::ConstructInstance();",
                0x004A91E0: "game::info::CGoodsStatisticInfo::ConstructInstance();",
                0x004A9220: "game::info::CTransportpriorityInfo::ConstructInstance();",
                0x004A9260: "game::info::CGoodDistributionInfo::ConstructInstance();",
                0x004A92B0: "game::info::CEconomyGameInfo::ConstructInstance();",
                0x004A92F0: "game::info::CExtendedMenuInfo::ConstructInstance();",
                0x004A9330: "game::info::CMagicSpellSideBarInfo::ConstructInstance();",
                0x004A9370: "game::info::CGroupSideBarInfo::ConstructInstance();",
                0x004A93B0: "game::info::CAddSoldierSideBarInfo::ConstructInstance();",
                0x004A93F0: "game::info::CAddToolSideBarInfo::ConstructInstance();",
                0x004A9430: "game::info::CWeaponSideBarInfo::ConstructInstance();",
                0x004A9470: "game::info::CPortGoodsOutBarInfo::ConstructInstance();",
                0x004A94B0: "game::info::CPortGoodsTradeBarInfo::ConstructInstance();",
                0x004A94F0: "game::info::CEyeCatcherBarInfo::ConstructInstance();",
                0x004A9530: "game::info::CStorageSideBarInfo::ConstructInstance();",
                0x004A9570: "game::info::CAddVehicleBarInfo::ConstructInstance();"}

pe = pefile.PE(sys.argv[1])
assert pe.sections[0].Misc_VirtualSize == 0x1BF737, "not the exe of 2.50.1516"
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
imports = {i.address: (i.name or b"").decode() for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
with open(os.path.join(SOURCES, "engine", "versions", "Starts1516.inc")) as include:
    starts = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8}),", include.read())]
with open(os.path.join(SOURCES, "config", "configvars.inc")) as include:
    config_variables = {int(a, 16): int(n) for n, a in re.findall(r"CONFIG_VAR\(\s*(\d+), (0x[0-9A-F]+),", include.read())}
with open(os.path.join(SOURCES, "GameStart.cpp"), encoding="latin-1") as source:
    hooks = dict(
        (int(address, 16), function)
        for address, function in re.findall(
            r"^\s*\{0x(00[0-9A-F]{6}), \{[^}]*\}, \(void \*\)([\w:]+),", source.read(), re.M
        )
    )
disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def body(address):
    """[(mnemonic, operands)] up to the padding or the next function"""
    end = starts[bisect.bisect_right(starts, address)]
    result = []
    for instruction in disassembler.disasm(image[address - base : end - base], address):
        if instruction.mnemonic in ("nop", "int3"):
            break
        result.append((instruction.mnemonic, instruction.op_str))
    return result


def number(text):
    return int(text, 0) if re.fullmatch(r"-?(0x[0-9a-f]+|\d+)", text) else None


def dword(address):
    return struct.unpack_from("<I", image, address - base)[0]


def c_string(address):
    raw = image[address - base : image.find(b"\0", address - base)]
    text = "".join("\\" + chr(b) if b in b'"\\' else chr(b) if 32 <= b < 127 else "\\%03o" % b for b in raw)
    return '"%s"' % text


# what a stub passes on for an import slot of the exe: the element constructor or destructor of msvc6::BasicString
IMPORT_SLOTS = {0x005C139C: "MsvcWString::ConstructElement", 0x005C1410: "MsvcWString::DestroyElement",
                0x005C14CC: "MsvcString::ConstructElement", 0x005C1530: "MsvcString::DestroyElement"}


def signed(value):
    value &= 0xFFFFFFFF
    return str(value - (1 << 32)) if value >= 0x80000000 else str(value)


def hooked_call(function):
    return "%s(%s);" % (function, "0" if LEFTOVER_ARGUMENT.match(function) else "")


def c_argument(value):
    """a pushed constant: the rebuilt function at that address, the text it points to, or the number"""
    if value in hooks:
        return "(void *)&%s" % hooks[value]  # the exe's code is not mapped as executable: never pass its address
    if 0x5C1000 <= value < 0x682000:
        raw = image[value - base : image.find(b"\0", value - base)]
        if all(32 <= b < 127 for b in raw):
            return c_string(value)
    return signed(value) if value < 0x400000 or value >= 0xFF000000 else "0x%08Xu" % value


def translate(instructions):
    """the statements of a straight stub: constant stores and calls of rebuilt functions; None for anything else"""
    registers, stack, statements = {}, [], []
    sizes = {"byte": 8, "word": 16, "dword": 32}
    low = {"al": "eax", "cl": "ecx", "dl": "edx", "ax": "eax", "cx": "ecx", "dx": "edx"}
    for index, (mnemonic, operands) in enumerate(instructions):
        parts = [p.strip() for p in operands.split(",")] if operands else []
        memory = re.fullmatch(r"(byte|word|dword) ptr \[(0x[0-9a-f]+)\]", parts[0]) if parts else None
        target = number(operands)
        if mnemonic == "ret" and index == len(instructions) - 1:
            break
        if mnemonic in ("push", "pop") and operands == "ecx" and "ecx" not in registers:
            continue  # room for a local
        if mnemonic == "pop" and operands == "ecx":
            continue
        if mnemonic == "push" and target is not None:
            stack.append(c_argument(target))
        elif mnemonic == "push" and isinstance(registers.get(operands), str):
            stack.append(registers[operands])
        elif mnemonic == "xor" and len(parts) == 2 and parts[0] == parts[1]:
            registers[parts[0]] = 0
        elif mnemonic == "or" and len(parts) == 2 and number(parts[1]) is not None and number(parts[1]) & 0xFFFFFFFF == 0xFFFFFFFF:
            registers[parts[0]] = 0xFFFFFFFF
        elif mnemonic == "mov" and len(parts) == 2 and parts[1] == "byte ptr [esp + 3]":
            # the byte of a register the compiler never set (VC6 copies an empty allocator); 0 stands for it
            registers[low.get(parts[0], parts[0])] = 0
        elif mnemonic == "mov" and memory:
            value = number(parts[1])
            if value is None:
                value = registers.get(low.get(parts[1], parts[1]))
                if not isinstance(value, int):
                    return None
            width = sizes[memory[1]]
            statements.append("GAME_VAR(uint%d_t, 0x%08Xu) = 0x%Xu;" % (width, int(memory[2], 16), value & ((1 << width) - 1)))
        elif mnemonic == "mov" and len(parts) == 2 and not memory:
            imported = re.fullmatch(r"dword ptr \[(0x[0-9a-f]+)\]", parts[1])
            if number(parts[1]) is not None:
                registers[low.get(parts[0], parts[0])] = number(parts[1])
            elif imported and int(imported[1], 16) in imports:
                registers[parts[0]] = "reinterpret_cast<void *>(&msvc6::%s)" % IMPORT_SLOTS[int(imported[1], 16)]
            else:
                return None
        elif mnemonic in ("call", "jmp") and target in hooks:
            arguments = list(reversed(stack))
            function = hooks[target]
            if target in STANDARD_CALLS:
                statements.append("startup::CallStandard(%s);" % ", ".join([function] + arguments))
            elif "ecx" in registers and function in WITHOUT_THIS:
                statements.append("%s();" % function)
            elif "ecx" in registers and function in FASTCALL:
                statements.append("%s(%s);" % (function, FASTCALL[function].replace("%08X", "%08X" % registers["ecx"])))
            elif "ecx" in registers:
                this = "0x%08Xu" % registers["ecx"]
                statements.append("startup::CallThis(%s);" % ", ".join([function, this] + arguments))
            elif not arguments:
                statements.append(hooked_call(function))
            else:
                return None
            stack, registers = [], {}
        else:
            return None
    return None if stack else statements


# the once-guard bytes of the destructors that a moved object owns (the byte is a variable now, not an exe address)
GUARDS = {
    0x7793E8 + i: "reinterpret_cast<uintptr_t>(&game::ecosector::supply::SupplyPriorityVars::DestructionFlags(%d))" % i
    for i in range(5)
}


def destroy_statements(address):
    """the statements of a destructor stub, or None"""
    instructions = body(address)
    guard = []
    text = " ; ".join("%s %s" % i for i in instructions)
    match = re.match(
        r"mov cl, byte ptr \[(0x\w+)\] ; mov al, (\w+) ; test al, cl ; jne 0x\w+ ; or cl, al ; mov byte ptr \[0x\w+\], cl ; ",
        text,
    )
    if match:
        guard = [match[1], match[2]]
        instructions = instructions[6:]
    statements = translate(instructions)
    if statements is None or not guard or not statements:
        return statements
    guard_address = int(guard[0], 16)
    guard_text = GUARDS.get(guard_address, "0x%08Xu" % guard_address)
    return ["if (startup::FirstDestruction(%s, 0x%02X)) {" % (guard_text, number(guard[1]))] + [
        "    " + statement for statement in statements
    ] + ["}"]


table = [t for t in (dword(a) for a in TABLE) if t]
functions = []  # destructor functions of this file
calls = []  # the body of RunStaticInitialisers
custom = []
kinds = collections.Counter()
constructed = set()


def destructor_of(address):
    """the name of the function atexit gets, or None when there is nothing to do"""
    if address in hooks:
        return hooks[address]
    statements = destroy_statements(address)
    if statements == []:
        return None
    name = "Destroy_%08X" % address
    if statements is None:
        custom.append(name)
    elif not any(name + "()" in f for f in functions):
        functions.append("static void CC_CDECL %s()\n{\n%s}\n" % (name, "".join("    %s\n" % s for s in statements)))
    return name


def emit(entry):
    if entry in config_variables:
        kinds["configuration variable"] += 1
        return ["S4R_ConfigVarInit_%d();" % config_variables[entry]]
    instructions = body(entry)
    # an entry that registers a destructor is translated: its hook may pass the exe's destructor to atexit
    if entry in CONSTRUCTORS:
        kinds["hooked function"] += 1
        return [CONSTRUCTORS[entry]]
    if entry in hooks and [m for m, _ in instructions] != ["call", "jmp"]:
        kinds["hooked function"] += 1
        return [hooked_call(hooks[entry])]
    stub, registrar = entry, None
    if [m for m, _ in instructions] == ["call", "jmp"]:
        stub, registrar = number(instructions[0][1]), number(instructions[1][1])
    elif [m for m, _ in instructions] == ["jmp"]:
        stub = number(instructions[0][1])
    destructor = None
    if registrar:
        pushed = [number(o) for m, o in body(registrar) if m == "push"]
        assert len(pushed) == 1 and ("call", "0x%x" % ATEXIT) in body(registrar), "%X: registrar not understood" % entry
        destructor = pushed[0]
    if stub in DROPPED:
        kinds["old XML parser, dropped"] += 1
        return ["/* %08X: dropped, a static object of the old XML parser */" % stub]
    if stub in CONSTRUCTORS:
        kinds["hooked function"] += 1
        result = [CONSTRUCTORS[stub]]
    elif stub in hooks:
        kinds["hooked function"] += 1
        result = [hooked_call(hooks[stub])]
    else:
        instructions = body(stub)
        imported = re.fullmatch(r"mov ecx, (0x\w+) ; jmp dword ptr \[(0x\w+)\]", " ; ".join("%s %s" % i for i in instructions))
        if imported:
            # a C++ library object (std::ios_base::Init, std::_Winit): constructor and destructor are imports
            kinds["library object"] += 1
            released = re.fullmatch(r"mov ecx, (0x\w+) ; jmp dword ptr \[(0x\w+)\]", " ; ".join("%s %s" % i for i in body(destructor)))
            assert released and released[1] == imported[1], "%X: destructor not understood" % entry
            name = imports[int(imported[2], 16)]
            function = "ConstructIosInit" if "Init@ios_base" in name else "ConstructWideInit"
            assert "Init@ios_base" in name or "_Winit" in name, "%X: unknown library object %s" % (entry, name)
            if function in constructed:
                return []  # it only counts references: one object of each is enough
            constructed.add(function)
            return ["startup::%s();" % function]
        written = translate(instructions)
        if written is not None:
            kinds["translated"] += 1
            result = written
        else:
            kinds["by hand"] += 1
            custom.append("Initialise_%08X" % stub)
            result = ["Initialise_%08X();" % stub]
    if destructor:
        name = destructor_of(destructor)
        if name:
            result.append("msvc6::AtExit(%s);" % name)
    return result


for entry in table:
    calls.extend(emit(entry))

# objects that are variables of the rebuild now (engine/MovedGlobals.cpp): their address is taken from the variable
MOVED = {0x795938: "reinterpret_cast<uintptr_t>(&game::statistics::CStatistic::Instance())",
         0x6E4F80: "reinterpret_cast<uintptr_t>(&game::buildings::CBuildingLists::s_instance)",
         0x72C450: "reinterpret_cast<uintptr_t>(&game::simulation::CSettlers::s_instance)",
         0x779890: "reinterpret_cast<uintptr_t>(&game::ecosector::CEcoSectorManager::s_instance)",
         0x789C40: "reinterpret_cast<uintptr_t>(&game::CEndStatistic::Instance())",
         0x68CDB8: "reinterpret_cast<uintptr_t>(&game::animals::CAnimalManager::s_instance)",
         0x7D19B0: "reinterpret_cast<uintptr_t>(game::CPlayerManager::Instance().players)",
         0x7D1B60: "reinterpret_cast<uintptr_t>(game::CPlayerManager::Instance().gameData)",
         0x7B8770: "reinterpret_cast<uintptr_t>(util::MapFileNameFormats::missionCd2)",
         0x7B8968: "reinterpret_cast<uintptr_t>(util::MapFileNameFormats::missionCd3)",
         0x7B8ED0: "reinterpret_cast<uintptr_t>(&game::CGameSettings::s_instance)",
         0xA18278: "reinterpret_cast<uintptr_t>(&CMenuItemList::s_instance)",
         0x79F3C8: "reinterpret_cast<uintptr_t>(&game::statistics::CStatisticArchive::Instance())",
         0x794B98: "reinterpret_cast<uintptr_t>(&game::CInputProcessor::Instance())",
         0x793F20: "reinterpret_cast<uintptr_t>(&game::info::CResourceCollectorInfo::Instance())",
         0x793F38: "reinterpret_cast<uintptr_t>(&game::info::CPortGoodsOutBarInfo::Instance())",
         0x793F70: "reinterpret_cast<uintptr_t>(&game::info::CFreeCarrierInfo::Instance())",
         0x793FA8: "reinterpret_cast<uintptr_t>(&game::info::SBuildingMenu::s_instance)",
         0x794058: "reinterpret_cast<uintptr_t>(&game::info::CVehicleInfo::Instance())",
         0x794078: "reinterpret_cast<uintptr_t>(&game::info::CStorageSideBarInfo::Instance())",
         0x7940D8: "reinterpret_cast<uintptr_t>(&game::info::CInfoExchangeEx::Instance())",
         0x7940E0: "reinterpret_cast<uintptr_t>(&game::info::CInfoExchangeInt::Instance())",
         0x7940F0: "reinterpret_cast<uintptr_t>(&game::info::CAddSoldierSideBarInfo::Instance())",
         0x794108: "reinterpret_cast<uintptr_t>(&game::info::CSettlerProductionInfo::Instance())",
         0x7941A8: "reinterpret_cast<uintptr_t>(&game::info::CMagicSpellSideBarInfo::Instance())",
         0x794230: "reinterpret_cast<uintptr_t>(&game::info::CBarracksInfo::Instance())",
         0x794250: "reinterpret_cast<uintptr_t>(&game::info::CMilitaryBuildingInfo::Instance())",
         0x794290: "reinterpret_cast<uintptr_t>(&game::info::CVehicleLoadInfo::Instance())",
         0x794398: "reinterpret_cast<uintptr_t>(&game::info::CGoodDistributionInfo::Instance())",
         0x7943E0: "reinterpret_cast<uintptr_t>(&game::info::CEyeCatcherBarInfo::Instance())",
         0x7944A8: "reinterpret_cast<uintptr_t>(&game::info::CSmallTempleInfo::Instance())",
         0x7944C8: "reinterpret_cast<uintptr_t>(&game::info::CTransportpriorityInfo::Instance())",
         0x794550: "reinterpret_cast<uintptr_t>(&game::info::CSpecialistsInfo::Instance())",
         0x794598: "reinterpret_cast<uintptr_t>(&game::info::CStorageInfo::Instance())",
         0x7945C0: "reinterpret_cast<uintptr_t>(&game::info::CAddVehicleBarInfo::Instance())",
         0x7945D8: "reinterpret_cast<uintptr_t>(&game::info::CFerryLoadInfo::Instance())",
         0x794610: "reinterpret_cast<uintptr_t>(&game::info::CExtendedMenuInfo::Instance())",
         0x794648: "reinterpret_cast<uintptr_t>(&game::info::CBuildingInfoEx::Instance())",
         0x794660: "reinterpret_cast<uintptr_t>(&game::info::CPortInfo::Instance())",
         0x794698: "reinterpret_cast<uintptr_t>(&game::info::CVehicleProductionInfo::Instance())",
         0x7946C0: "reinterpret_cast<uintptr_t>(&game::info::CGoodsStatisticInfo::Instance())",
         0x794828: "reinterpret_cast<uintptr_t>(&game::info::CWeaponSideBarInfo::Instance())",
         0x794868: "reinterpret_cast<uintptr_t>(&game::info::CSettlerStatisticInfo::Instance())",
         0x7949B0: "reinterpret_cast<uintptr_t>(&game::info::CEconomyGameInfo::Instance())",
         0x794A10: "reinterpret_cast<uintptr_t>(&game::info::CAddToolSideBarInfo::Instance())",
         0x794A20: "reinterpret_cast<uintptr_t>(&game::info::CSoldierInfo::Instance())",
         0x794AB8: "reinterpret_cast<uintptr_t>(&game::info::CResourceUpgradeInfo::Instance())",
         0x794AF0: "reinterpret_cast<uintptr_t>(&game::info::CBuildingSiteInfo::Instance())",
         0x794B18: "reinterpret_cast<uintptr_t>(&game::info::CPortGoodsTradeBarInfo::Instance())",
         0x794B58: "reinterpret_cast<uintptr_t>(&game::info::CGroupSideBarInfo::Instance())"}
for address, name in sorted({
    0x7793F0: "CoalGoldmelt",
    0x779410: "LogAmmomakerhut",
    0x779430: "CoalToolsmith",
    0x779450: "GrainDonkeyfarm",
    0x779470: "IronbarWeaponsmith",
    0x779490: "FishGoldmine",
    0x7794B0: "FishIronmine",
    0x7794D0: "IronbarShipyard",
    0x7794F0: "WaterBakery",
    0x779510: "WaterTequilamakehut",
    0x779530: "MeatGoldmine",
    0x779550: "IronbarToolsmith",
    0x779570: "WaterDonkeyfarm",
    0x779590: "GrainAnimalranch",
    0x7795B0: "BreadCoalmine",
    0x7795D8: "CoalIronmelt",
    0x7795F8: "IronbarVehiclehall",
    0x779618: "BreadGoldmine",
    0x779638: "GrainMill",
    0x779658: "FishStonemine",
    0x779678: "WaterMeadmakerhut",
    0x779698: "MeatSulfurmine",
    0x7796B8: "BreadSulfurmine",
    0x7796D8: "MeatStonemine",
    0x7796F8: "WaterAnimalfarm",
    0x779718: "MeatCoalmine",
    0x779738: "BreadIronmine",
    0x779758: "LogSawmill",
    0x779778: "MeatIronmine",
    0x779798: "BreadStonemine",
    0x7797B8: "CoalAmmomakerhut",
    0x7797D8: "FishCoalmine",
    0x7797F8: "FishSulfurmine",
    0x779818: "CoalWeaponsmith",
    0x779838: "LogCharcoalmaker",
}.items()):
    MOVED[address] = ("reinterpret_cast<uintptr_t>(&game::ecosector::supply::SupplyPriorityVars::At("
                      "game::ecosector::supply::SupplyPriorityVariable::%s))" % name)
MOVED[0x841D30] = "reinterpret_cast<uintptr_t>(game::map::CTilingState::Instance().sectorSlots)"
for address, colour in ((0x7D14C0, "blue"), (0x7D14D8, "green"), (0x7D14F0, "red")):
    MOVED[address] = "reinterpret_cast<uintptr_t>(game::MiniMapPaletteState::Instance().%sVariable)" % colour
for address, name in ((0x7B4430, "CampaignMapFormats"), (0x7B4490, "CampaignSpeechFormats")):
    MOVED[address] = "reinterpret_cast<uintptr_t>(game::states::campaigns::CStateBriefing::%s())" % name
for address, name in ((0x7B75D8, "connectNameLimit"), (0x7B7618, "summaryRecord"), (0x7B76E8, "mapScreenObject"), (0x7B7758, "singleText")):
    MOVED[address] = "reinterpret_cast<uintptr_t>(&game::LobbyScreenState::Instance().%s)" % name
MOVED[0x681E00] = "reinterpret_cast<uintptr_t>(&game::map::LandscapeState::Instance().worldManagerVtable)"
MOVED[0x794F38] = "reinterpret_cast<uintptr_t>(&game::simulation::CLogic::StartupTimer())"
MOVED[0x794F60] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentChancesViking())"
MOVED[0x794F88] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellDurationsViking())"
MOVED[0x794FB0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMinMaya())"
MOVED[0x794FD8] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentChancesMaya())"
MOVED[0x795000] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellEffectsViking())"
MOVED[0x795028] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellDurationsDark())"
MOVED[0x795080] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellSoundEffectsDark())"
MOVED[0x7950A8] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMinTrojan())"
MOVED[0x7950D0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellCostsTrojan())"
MOVED[0x795108] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellEffectsDark())"
MOVED[0x795140] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMaxMaya())"
MOVED[0x795168] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentAmountsRoman())"
MOVED[0x7951C0] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentGoodsDark())"
MOVED[0x7951F8] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMaxViking())"
MOVED[0x795220] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellCostsDark())"
MOVED[0x795248] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMaxRoman())"
MOVED[0x795270] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMinRoman())"
MOVED[0x795298] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentGoodsMaya())"
MOVED[0x7952E0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellRadiiTrojan())"
MOVED[0x795308] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMaxDark())"
MOVED[0x795350] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellSoundEffectsTrojan())"
MOVED[0x795378] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentAmountsTrojan())"
MOVED[0x7953D0] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentGoodsTrojan())"
MOVED[0x795408] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellRadiiDark())"
MOVED[0x795430] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentAmountsMaya())"
MOVED[0x795468] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentChancesDark())"
MOVED[0x795490] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellDurationsTrojan())"
MOVED[0x7954B8] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentChancesTrojan())"
MOVED[0x7954E0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellSoundEffectsMaya())"
MOVED[0x795508] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellCostsRoman())"
MOVED[0x795530] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellEffectsMaya())"
MOVED[0x795568] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellEffectsTrojan())"
MOVED[0x795590] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellSoundEffectsViking())"
MOVED[0x7955E8] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellCostsViking())"
MOVED[0x795610] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMinViking())"
MOVED[0x795638] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMinDark())"
MOVED[0x7956A0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellLimitsMaxTrojan())"
MOVED[0x7956C8] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellDurationsMaya())"
MOVED[0x7956F0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellDurationsRoman())"
MOVED[0x795718] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellRadiiViking())"
MOVED[0x795740] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellEffectsRoman())"
MOVED[0x795778] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellRadiiRoman())"
MOVED[0x7957A0] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellSoundEffectsRoman())"
MOVED[0x7957D8] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentAmountsViking())"
MOVED[0x795800] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentAmountsDark())"
MOVED[0x795838] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellRadiiMaya())"
MOVED[0x795870] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentChancesRoman())"
MOVED[0x795898] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentGoodsViking())"
MOVED[0x7958D0] = "reinterpret_cast<uintptr_t>(&config::PresentConfigs::PresentGoodsRoman())"
MOVED[0x7958F8] = "reinterpret_cast<uintptr_t>(&config::SpellConfigs::SpellCostsMaya())"
MOVED[0x7B8AD8] = "reinterpret_cast<uintptr_t>(&util::SSystemInfo::Block())"
MOVED[0x7B8BA8] = "reinterpret_cast<uintptr_t>(config::CConfigManager::AiNames())"
MOVED[0x7B8E90] = "reinterpret_cast<uintptr_t>(&game::trace::TraceText::Current())"
MOVED[0x7B8EB0] = "reinterpret_cast<uintptr_t>(&game::trace::FrameStatisticsLine::StatisticsText())"
MOVED[0x7B8EA0] = "reinterpret_cast<uintptr_t>(&game::trace::FrameStatisticsLine::CombinedText())"
MOVED[0x72C360] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManakopterRequiredBoardsVar())"
MOVED[0x72C370] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManakopterRequiredIronVar())"
MOVED[0x72C380] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManakopterRequiredManaVar())"
MOVED[0x731DA0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManaCostRotVar())"
MOVED[0x731DB0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManaCostTeleportVar())"
MOVED[0x731DC0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManaCostEnslaveVar())"
MOVED[0x731DD0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTShamanManaPoolVar())"
MOVED[0x732C60] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManakopterArmorVar())"
MOVED[0x732C70] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTManakopterHitpointsVar())"
MOVED[0x7D2820] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTMaxSoldiersPerTaskForceVar())"
MOVED[0x7D2838] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTGardenerMax1BVar())"
MOVED[0x7D2848] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTGardenerMax2BVar())"
MOVED[0x7D2858] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTShamanMax1BVar())"
MOVED[0x7D2868] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTShamanMax2BVar())"
MOVED[0x7D2878] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTGardenerMax1A256Var())"
MOVED[0x7D2888] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTShamanMax1A256Var())"
MOVED[0x7D2898] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTGardenerMax2A256Var())"
MOVED[0x7D28A8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTBowmanToSwordsmanRatio256Var())"
MOVED[0x7D28B8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTShamanMax2A256Var())"
MOVED[0x7D28C8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTGardenerMaxVar())"
MOVED[0x7D28D8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTShamanMaxVar())"
MOVED[0x7D28E8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTFightersMinVar())"
MOVED[0x7D2900] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::SquadMinFightersVar())"
MOVED[0x7D2910] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::SquadMinExtraFightersVar())"
MOVED[0x7D2920] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::SquadMaxRecruitsVar())"
MOVED[0x7D8958] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTMushroomFarmDelayVar())"
MOVED[0x7D8968] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTCostDarkGardenerVar())"
MOVED[0x7D8F98] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTCostBowmanVar())"
MOVED[0x7D8FA8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTCostSwordmanVar())"
MOVED[0x7D8FB8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTCostShamanVar())"
MOVED[0x7D8FC8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::DTCostMushroomFarmerVar())"
MOVED[0x806FE8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::MaxNoWarShipsMode1Var())"
MOVED[0x806FF8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::MinNoWarShipsMode1Var())"
MOVED[0x807008] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::PortTowerMaxDistVar())"
MOVED[0x807018] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::UseWarMachinesVar())"
MOVED[0x807028] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::ProtectPortsVar())"
MOVED[0x807038] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::UseWarShipsModeVar())"
MOVED[0x807280] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::VikingMilitarySpellChanceNoneVar())"
MOVED[0x807290] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::VikingMilitarySpellChanceDefenceVar())"
MOVED[0x8072A0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::VikingMilitarySpellChanceSoldierVar())"
MOVED[0x8072B0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceNoneVar())"
MOVED[0x8072C0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::VikingMilitarySpellThorsHammerVar())"
MOVED[0x8072D0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::RomanMilitarySpellChanceAttackVar())"
MOVED[0x8072E0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::RomanMilitarySpellChanceDefenceVar())"
MOVED[0x8072F0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::RomanMilitarySpellChanceNoneVar())"
MOVED[0x807300] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::MayaMilitarySpellChanceSoldierVar())"
MOVED[0x807310] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::MayaMilitarySpellChanceDefenceVar())"
MOVED[0x807320] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::MayaMilitarySpellChanceNoneVar())"
MOVED[0x807330] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::MayaMilitarySpellChanceAttackVar())"
MOVED[0x807340] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceDefenceVar())"
MOVED[0x807350] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::RomanMilitarySpellChanceSoldierVar())"
MOVED[0x807360] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceSoldierVar())"
MOVED[0x807370] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigInt::VikingMilitarySpellChanceAttackVar())"
MOVED[0x805E50] = "reinterpret_cast<uintptr_t>(game::ai::CAIResourceMap::State().timer)"
MOVED[0x7B42C0] = "reinterpret_cast<uintptr_t>(game::states::addons::CStateAOBriefing::SpeechFormat())"
MOVED[0x7B4320] = "reinterpret_cast<uintptr_t>(game::states::addons::CStateAOBriefing::MapFormat())"
MOVED[0x7B43D8] = "reinterpret_cast<uintptr_t>(&game::unnamed::StaticStringsAt7B43D8::Instance())"
MOVED[0x7B65F0] = "reinterpret_cast<uintptr_t>(&game::states::menus::SaveListGlobals::Instance())"
MOVED[0x806CF0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::AttackThresholdTotalVar())"
MOVED[0x806CC0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::SoldierLimitAbsoluteVar())"
MOVED[0x806F10] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::SoldierLimitRelativeVar())"
MOVED[0x805EC8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::SpellMaskVar())"
MOVED[0x806F70] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTExtraManaLimitVar())"
MOVED[0x806F58] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTManakopterHallDelayVar())"
MOVED[0x806CA8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTManakopterDelayVar())"
MOVED[0x806F88] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::AttackModeVar())"
MOVED[0x806D88] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::AttackChancePartialVar())"
MOVED[0x805EE0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::AttackThresholdPartialVar())"
MOVED[0x806F28] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::AttackDelayVar())"
MOVED[0x806CD8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTManakopterLimitVar())"
MOVED[0x805F10] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTAttackCheckDelayVar())"
MOVED[0x806F40] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::WarmachineModeVar())"
MOVED[0x806D58] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::MagicModeVar())"
MOVED[0x805F28] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::SpellFlagsVar())"
MOVED[0x806D40] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTManaPerSphereVar())"
MOVED[0x806FA0] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTMaxFarmsBaseVar())"
MOVED[0x805EF8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTMaxFarmsPerHourVar())"
MOVED[0x806FB8] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTExtraManaBaseAmountVar())"
MOVED[0x806D70] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTExtraManaAmountPerFarm2Var())"
MOVED[0x806D28] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::DTExtraManaDelayVar())"
MOVED[0x806D08] = "reinterpret_cast<uintptr_t>(&game::ai::config::CAIConfigIntEx::UsePioneersVar())"
MOVED[0x807048] = "reinterpret_cast<uintptr_t>(&game::ai::darktribe::CAIShaman::Instance())"
MOVED[0x7D8FE0] = "reinterpret_cast<uintptr_t>(S4R_AIMainStorage)"
MOVED[0x68CF60] = "reinterpret_cast<uintptr_t>(game::simulation::CPileManager::Instance())"
MOVED[0x68CFAC] = "reinterpret_cast<uintptr_t>(&S4R_BuildingInfoOnceObject)"
MOVED[0x68CFB0] = "reinterpret_cast<uintptr_t>(&game::buildings::BuildingInfoMemory::Instance())"
MOVED[0xA0AD58] = "reinterpret_cast<uintptr_t>(&game::states::menus::CStateCredits::UnusedString())"
MOVED[0xA0AD78] = "reinterpret_cast<uintptr_t>(game::states::menus::StatDetailEntry::Table())"
MOVED[0xA0BB90] = "reinterpret_cast<uintptr_t>(&game::CLineList::Shared())"
MOVED[0x682A38] = "reinterpret_cast<uintptr_t>(&game::simulation::CDecoObjects::Instance())"
MOVED[0x72E144] = "reinterpret_cast<uintptr_t>(&game::roles::SettlerTables::Instance().sabotageChance)"
MOVED[0x72E148] = "reinterpret_cast<uintptr_t>(game::roles::SettlerTables::Instance().entries)"
MOVED[0x731EF8] = "reinterpret_cast<uintptr_t>(&game::simulation::OwnerTables::Instance())"
MOVED[0xA32A60] = "reinterpret_cast<uintptr_t>(&game::COwnedObjectList::NoneToken())"
MOVED[0x7B89B0] = "reinterpret_cast<uintptr_t>(io::CFileSystem::Current())"
MOVED[0x7D2088] = "reinterpret_cast<uintptr_t>(CRandomMaps::Instance())"
MOVED[0x81FE48] = "reinterpret_cast<uintptr_t>(game::map::CFogging::Current())"
MOVED[0x9A4160] = "reinterpret_cast<uintptr_t>(&game::unnamed::DwordQuadAt9A4160::Instance())"
MOVED[0xA32D10] = "reinterpret_cast<uintptr_t>(&io::archive::CLibraryArchive::Instance())"
# a value stored, not an address written to: the token of the old XML parser's static object 0xA32AC8
calls = [statement.replace("= 0xA32AC8u;", "= game::TypeTokens::Canonical();") for statement in calls]
for old, new in MOVED.items():
    calls = [statement.replace("0x%08Xu" % old, new) for statement in calls]
    functions = [function.replace("0x%08Xu" % old, new) for function in functions]

with open(os.path.join(SOURCES, "startup", "InitialiserList.inc"), "w", newline="\r\n") as out:
    out.write("/* generated by tools/gen_initialisers.py from the initializer table of 2.50.1516. Do not edit. */\n\n")
    for name in sorted(set(custom)):
        out.write("void CC_CDECL %s();\n" % name)
    out.write("\n" + "\n".join(functions))
    out.write("\nstatic void RunStaticInitialisers()\n{\n")
    out.write("".join("    %s\n" % statement for statement in calls))
    out.write("}\n")
print(len(table), "entries:", dict(kinds))
print("to write by hand (%d):" % len(set(custom)), " ".join(sorted(set(custom))))
