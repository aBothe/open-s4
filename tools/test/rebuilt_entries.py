# Where rebuilt code enters a hooked function without going through its original address. A direct call in the DLL goes to the
# hook's thunk, or (when the compiler inlined the thunk into a caller of the same file) to the member the thunk forwards to, so
# an emulator test that stubs a callee has to redirect these addresses as well.
import capstone


def rebuilt_entries(hooks, image, base, orig):
    """hooks: original address -> thunk address; image/base: the DLL's mapped image and its base address"""
    thunk = hooks.get(orig)
    if thunk is None:
        return []
    calls = []
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for i in md.disasm(image[thunk - base:thunk - base + 0x40], thunk):
        direct = int(i.op_str, 16) if i.op_str.startswith('0x') else None
        if i.mnemonic in ('ret', 'jmp'):
            if i.mnemonic == 'jmp':
                calls.append(direct)
            return [thunk] + calls if len(calls) == 1 and calls[0] else [thunk]
        if i.mnemonic == 'call':
            calls.append(direct)
        elif i.mnemonic[0] == 'j':    # a branch: the thunk has a body of its own, not a plain forward
            break
    return [thunk]
