# gen_configvars.py out.inc - write the CONFIG_VAR table from cfgvars2.json
import json, sys

rows = json.load(open('cfgvars2.json'))
rows.sort(key=lambda r: r['thunk'])
BS = chr(92)


def q(s):
    return '"' + s.replace(BS, BS + BS).replace('"', BS + '"') + '"'


out = ['/*',
       ' * configvars.inc - the 219 global integer configuration variables of S4_Main.exe',
       ' * (generated from the static initializers of the original; do not edit by hand)',
       ' *',
       ' * CONFIG_VAR(index, crt thunk, (first 5 bytes of the thunk), variable, section, key, default,',
       ' *            atexit guard byte, guard bit)',
       ' * The CRT calls the thunk from its initializer table before WinMain. The thunk constructs',
       ' * the variable (registering it with the config manager) and registers its destructor with',
       ' * atexit; the destructor runs once, guarded by a bit of the guard byte (0 = unguarded).',
       ' */']
for n, r in enumerate(rows):
    b = ', '.join('0x%02X' % x for x in r['bytes'])
    out.append('CONFIG_VAR(%3d, 0x%06X, (%s), 0x%06X, %s, %s, %d, 0x%06X, 0x%02X) /* init 0x%06X, dtor 0x%06X */' % (
        n, r['thunk'], b, r['var'], q(r['section']), q(r['key']), r['default'], r['guard'], r['bit'], r['init'],
        r['dtor']))
open(sys.argv[1], 'w', newline='\n').write('\n'.join(out) + '\n')
print(len(rows))
