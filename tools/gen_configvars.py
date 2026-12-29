# gen_configvars.py out.inc - write the CONFIG_VAR table from cfgvars2.json
import json, sys

rows = json.load(open('cfgvars2.json'))
rows.sort(key=lambda r: r['thunk'])
BS = chr(92)


def q(s):
    return '"' + s.replace(BS, BS + BS).replace('"', BS + '"') + '"'


out = """/*
 * configvars.inc - the 219 global integer configuration variables of S4_Main.exe
 * (generated from the static initializers of the original by tools/gen_configvars.py; do not edit by hand)
 * ShowVideos is entry 178.
 *
 * CONFIG_VAR(index, crt thunk, (first 5 bytes of the thunk), name, section, key, default)
 * The original CRT calls the thunk from its initializer table before WinMain. The thunk constructs the variable
 * (registering it with the config manager) and registers its destructor with atexit. The rebuild keeps the variables
 * itself (ConfigVariables); the comment has the variable's address in the exe.
 */""".split("\n")
for n, r in enumerate(rows):
    b = ', '.join('0x%02X' % x for x in r['bytes'])
    out.append('CONFIG_VAR(%3d, 0x%06X, (%s), %s, %s, %s, %d) /* 0x%06X; init 0x%06X, dtor 0x%06X */' % (
        n, r['thunk'], b, r['section'] + '_' + r['key'], q(r['section']), q(r['key']), r['default'], r['var'],
        r['init'], r['dtor']))
open(sys.argv[1], 'w', newline='\n').write('\n'.join(out) + '\n')
print(len(rows))
