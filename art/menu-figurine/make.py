"""Builds everything from the menu pictures to the walking sprites, running only what is out of date.

Run: python make.py [--force] [--model FILE] [--blender EXE] [options of game/render_game.py]
  0. game/sprites.py       the game's gfx.lib, Gfx/20.gfx   -> game/carrier/1/ (the original walk, for looking at)
     game/menu.py          the game's gfx.lib, Gfx/0, 18    -> gfx*.png (the menu pictures)
  1. raw/extract.py        menu pictures            -> raw/cut-*.png
  2. model/figurine.py     cut-out T-pose           -> model/figurine.blend, .glb, .obj
  3. game/render_game.py   model + carrier sprites  -> game/render/
  4. game/embed.py         game/render/             -> main/src/game/cheats/MenumanSprites.inc
The game's pictures are not in the repository. Without them steps 1 and 2 are skipped and the committed model
is rendered.
With --model another rigged model is rendered and steps 1 and 2 are skipped (see render_game.py for its
options: --config, --out, --scale, --directions, --race, --print-config).
Blender is taken from --blender, the BLENDER variable, the PATH or the usual folders.
"""
import argparse
import glob
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def here(*parts):
    return os.path.join(HERE, *parts)


def find_blender(asked):
    usual = glob.glob('C:/Program Files/Blender Foundation/*/blender.exe')
    for drive in 'ACDE':
        usual += glob.glob(drive + ':/Programs/blender*/blender.exe')
    for path in (asked, os.environ.get('BLENDER'), shutil.which('blender'), *sorted(usual, reverse=True)):
        if path and os.path.isfile(path):
            return path
    sys.exit('Blender not found: give --blender or set BLENDER')


def outdated(inputs, outputs):
    if not all(os.path.isfile(o) for o in outputs):
        return True
    return max(os.path.getmtime(i) for i in inputs) > min(os.path.getmtime(o) for o in outputs)


def run(blender, script, arguments=()):
    everything = '--print-config' in arguments
    print('==', os.path.relpath(script, HERE), flush=True)
    command = [blender, '-b', '--factory-startup', '--python-exit-code', '1', '--python', script, '--', *arguments]
    process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                               errors='replace')
    log = []
    for line in process.stdout:
        log.append(line)
        if everything or line.startswith('RESULT'):
            print(line, end='', flush=True)
    if process.wait():
        sys.exit(''.join(log[-30:]) + '\n%s failed' % script)


def main():
    parser = argparse.ArgumentParser(add_help=True, allow_abbrev=False)
    parser.add_argument('--force', action='store_true')
    parser.add_argument('--model')
    parser.add_argument('--blender')
    options, rest = parser.parse_known_args()
    blender = find_blender(options.blender)
    # the original art stays out of the repository: it is read from the game's own files again
    if options.force or outdated([here('game', 'sprites.py'), here('game', 'gamelib.py')],
                                 [here('game', 'carrier', '1', 'sheet.png')]):
        print('== game' + os.sep + 'sprites.py', flush=True)
        if subprocess.run([sys.executable, '-B', here('game', 'sprites.py')]).returncode:
            print('the game\'s carrier cannot be exported; rendering goes on without it')
    if options.model:
        rest = ['--model', os.path.abspath(options.model), *rest]
    else:
        pictures = glob.glob(here('gfx*.png'))
        if options.force or len(pictures) < 7:
            print('== game' + os.sep + 'menu.py', flush=True)
            if subprocess.run([sys.executable, '-B', here('game', 'menu.py')]).returncode:
                print('the menu pictures cannot be exported; rendering the model as it is')
            pictures = glob.glob(here('gfx*.png'))
        cut = here('raw', 'cut-gfx00-045.png')
        model = here('model', 'figurine.blend')
        if len(pictures) == 7:
            if options.force or outdated([here('raw', 'extract.py'), *pictures], [cut]):
                run(blender, here('raw', 'extract.py'))
            if options.force or outdated([here('model', 'figurine.py'), cut], [model]):
                run(blender, here('model', 'figurine.py'))
    # the render is cheap and depends on the options, so it always runs
    run(blender, here('game', 'render_game.py'), rest)
    # the game's copy of the frames: only of a normal render (all directions, original size, into render/)
    if not any(a.startswith(('--out', '--scale', '--directions', '--print-config')) for a in rest):
        print('== game' + os.sep + 'embed.py', flush=True)
        if subprocess.run([sys.executable, '-B', here('game', 'embed.py')]).returncode:
            sys.exit('game' + os.sep + 'embed.py failed')


if __name__ == '__main__':
    main()
