#!/usr/bin/env python3
"""Picture placement in the PC build: integer mode must give exact n x n blocks, centred, black around.

Usage: python3 -I ports/pandory/tests/scaling_test.py KEEN4_DIR [--build DIR]   (needs Pillow)
"""
import os, re, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import buttons_test as bt
from PIL import Image

GAME = ['40:down', '70:down', '120:A', '500:A', '600:A', '700:A', '800:A', '900:A', '1000:A', '1150:A', '1400:A']
fails = 0


def check(ok, what):
    global fails
    print(('ok    ' if ok else 'FAIL  ') + what)
    fails += not ok


def main():
    args = sys.argv[1:]
    build = os.path.join(bt.SRC, 'build', 'pandory-test')
    if '--build' in args:
        i = args.index('--build')
        build = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    if len(args) != 1:
        sys.exit(__doc__)
    for size in ('640x480', '1280x720'):
        W, H = map(int, size.split('x'))
        game, code, log, _, _ = bt.run(build, args[0], GAME, 1500, shots=(110, 1450), size=size)
        for shot, gw, gh, name in ((110, 320, 240, 'launcher'), (1450, 320, 200, 'game')):
            n = min(W // gw, H // gh)
            x, y, w, h = (W - n * gw) // 2, (H - n * gh) // 2, n * gw, n * gh
            line = f'display: {size}, game {gw}x{gh}, integer {n}x ({w}x{h})'
            check(line in log, f'{size} {name}: log says "{line}"')
            img = Image.open(f'{game}/{shot}.bmp').convert('RGB')
            pic = img.crop((x, y, x + w, y + h))
            small = pic.resize((gw, gh), Image.NEAREST)
            check(small.resize((w, h), Image.NEAREST).tobytes() == pic.tobytes(),
                  f'{size} {name}: every pixel is a {n}x{n} block')
            border = img.copy()
            border.paste((0, 0, 0), (x, y, x + w, y + h))
            check(border.getbbox() is None, f'{size} {name}: black outside {w}x{h} at {x},{y}')
            check(pic.getbbox() is not None and len(small.getcolors(1 << 20)) > 4, f'{size} {name}: not a blank picture')
        shutil.rmtree(game)
    print('scaling: %s' % ('%d FAILED' % fails if fails else 'all passed'))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
