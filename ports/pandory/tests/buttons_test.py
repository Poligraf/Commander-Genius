#!/usr/bin/env python3
"""Every cabinet button, pushed through the game's own input path in a PC build.

Usage: python3 -I ports/pandory/tests/buttons_test.py KEEN4_DIR [--build DIR] [--keep]
KEEN4_DIR holds Keen 4 v1.4 (your own, or the shareware episode). Its files are only linked to.
Build first: sh ports/pandory/build.sh --test
"""
import glob, os, re, shutil, subprocess, sys, tempfile

SC = {'A': 4, 'B': 5, 'C': 6, 'D': 7, 'E': 8, 'F': 9, 'up': 82, 'down': 81, 'left': 80, 'right': 79,
      'start': 30, 'start2': 31, 'sel': 12, 'sel2': 38, 'P': 19, 'K': 14, 'home': 74}
SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..'))
# from the launcher to inside the first level (Border Village), by cabinet buttons only
# The launcher lists the game twice (keen4a, keen4b): up, down, up must end on the second one.
ENTER = ['40:up', '70:down', '100:up', '130:A', '500:A', '600:A', '700:A', '800:A', '900:A', '1000:A',
         '1150:A', '1400:A', '1500:up:40', '1545:left:75', '1625:up:60', '1700:A', '1900:A']

fails = []


def check(ok, what):
    print(('ok    ' if ok else 'FAIL  ') + what)
    if not ok:
        fails.append(what)


def run(build, keen4, steps, end, shots=(), size='640x480', kill=None):
    game = tempfile.mkdtemp(prefix='cg-test-')
    for d in ('global', 'scripts'):
        shutil.copytree(os.path.join(SRC, 'vfsroot', d), os.path.join(game, d))
    for name in ('keen4a', 'keen4b'):
        os.makedirs(os.path.join(game, 'games', name))
        for f in os.listdir(keen4):
            os.symlink(os.path.abspath(os.path.join(keen4, f)), os.path.join(game, 'games', name, f))
    keys = []
    for s in steps:
        p = s.split(':')
        at, sc, hold = int(p[0]), SC[p[1]], int(p[2]) if len(p) > 2 else 3
        keys += [f'{at}:{sc}:d', f'{at + hold}:{sc}:u']
    env = dict(os.environ, SDL_VIDEODRIVER='offscreen', CG_TEST_KILL='' if kill is None else str(kill), SDL_RENDER_DRIVER='software',
               SDL_AUDIODRIVER='disk', SDL_DISKAUDIOFILE='/dev/null', HOME=game,
               CG_TEST_SIZE=size, CG_TEST_STATE='5', CG_TEST_KEYS=';'.join(keys),
               CG_TEST_EXIT=str(end),
               CG_TEST_SHOTS=''.join(f'{n}:{game}/{n}.bmp;' for n in shots))
    try:
        r = subprocess.run([os.path.join(build, 'src', 'CGeniusExe')], cwd=game, env=env,
                           capture_output=True, text=True, errors='replace', timeout=300)
        code, log = r.returncode, r.stdout + r.stderr
    except subprocess.TimeoutExpired:
        code, log = 'timeout', ''
    state, probe = {}, {}
    for line in log.splitlines():
        if line.startswith('state: poll '):
            n, rest = line[12:].split(':', 1)
            state[int(n)] = {k: int(v) for k, v in (w.split('=') for w in rest.split())}
        elif line.startswith('probe: poll '):
            n, rest = line[12:].split(':', 1)
            probe[int(n)] = rest.strip()
    return game, code, log, state, probe


def dying_save(build, keen4):
    """A hit between E and the writing of the file must not replace the save: loading that broke the game."""
    steps = ENTER + ['2100:E:5', '2250:E:5', '2900:A']          # save; E again, hit in the same moment; "Quickload!"
    game, code, log, st, _ = run(build, keen4, steps, 3400, kill=2)
    saved = [open(f, errors='replace').read() for f in glob.glob(game + '/save/**/cksaveQuick.*', recursive=True)]
    before = [st[n] for n in st if 2000 <= n <= 2100]
    after = [st[n] for n in st if 3200 <= n <= 3400]
    check('test: kill at quicksave' in log and len(saved) == 1, 'died right after E, with a quicksave on disk')
    where = before and 'x="%d" y="%d"' % (before[-1]['x'], before[-1]['y'])
    # Keen is sprite 2 in the level; action 29 is his death in Keen 4
    keen = re.search(r'<Sprite id="2" [^>]*%s>\s*<Actionumber>(\d+)<' % where, saved[0]) if where and saved else None
    check(bool(keen) and keen.group(1) != '29', 'the dying Keen is not written over the save')
    check(bool(before) and bool(after) and after[-1]['x'] == before[-1]['x'] and after[-1]['y'] == before[-1]['y'],
          'Quickload after dying puts Keen back')
    shutil.rmtree(game)


def main():
    args = sys.argv[1:]
    keep = '--keep' in args
    args = [a for a in args if a != '--keep']
    build = os.path.join(SRC, 'build', 'pandory-test')
    if '--build' in args:
        i = args.index('--build')
        build = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    if len(args) != 1:
        sys.exit(__doc__)
    keen4 = args[0]

    steps = ENTER + [
        '2100:left:25', '2200:E:40', '2300:left:40', '2400:F',           # walk, save, walk, load
        '2750:A:25', '2950:B:8', '3150:B:8', '3400:C', '3550:D:20',          # jump, pogo, shoot, run
        '3700:sel', '3800:left:30', '3900:A', '4000:left:20',            # status screen and back
        '4100:start', '4200:start', '4350:start2', '4450:start2',        # menu, both players
        '4550:K:3', '4600:home:3', '4650:P',                             # player 2's keys
        '4800:start:60', '4820:D']                                       # hold Start + button 4: quit
    game, code, log, st, pr = run(build, keen4, steps, 5200, shots=(3750,))

    def at(poll, key):
        near = [n for n in st if poll - 30 <= n <= poll]
        return st[max(near)][key] if near else None

    def span(a, b, key):
        return [v[key] for n, v in st.items() if a <= n <= b]

    def seen(a, b, word):
        return any(word in v for n, v in pr.items() if a <= n <= b)

    check(at(2090, 'x') is not None, 'in the level (position is reported)')
    x0, ground = at(2090, 'x'), at(2740, 'y')
    xs = at(2195, 'x')
    check(x0 is not None and xs is not None and xs < x0, f'left moves Keen ({x0} -> {xs})')
    saves = [f for f in glob.glob(game + '/save/**/*', recursive=True) if os.path.isfile(f)]
    check(len(saves) > 0, f'E quicksaves (files: {len(saves)})')
    check(len(saves) > 0 and all('/keen4b/' in f for f in saves), 'the launcher started the game picked with up/down')
    check(log.count('saveGameQuick') <= 1, 'one quicksave per press')
    xw, xl = at(2395, 'x'), at(2700, 'x')
    check(None not in (xs, xw, xl) and xw < xs and abs(xl - xs) <= 64,
          f'F quickloads the saved position (saved {xs}, walked to {xw}, after load {xl})')
    ground = at(2740, 'y')
    jump = span(2750, 2860, 'y')
    check(bool(jump) and ground is not None and min(jump) < ground - 200, f'A jumps (ground {ground}, top {min(jump or [0])})')
    pogo = span(2960, 3140, 'y')
    ups = sum(1 for a, b, c in zip(pogo, pogo[1:], pogo[2:]) if b <= a and b < c)
    check(bool(pogo) and ups >= 2, f'B starts the pogo (bounces seen: {ups})')
    after = span(3300, 3390, 'y')
    check(bool(after) and max(after) == min(after), 'B again stops the pogo')
    a0, a1 = at(3395, 'ammo'), at(3540, 'ammo')
    check(None not in (a0, a1) and a1 == a0 - 1, f'C shoots (ammo {a0} -> {a1})')
    check(seen(3550, 3570, 'p1.run'), 'D is run')
    # the game takes the key as it opens the screen: check the effect (left is held, Keen does not move)
    # (the player reports a position only while the game runs)
    held = span(3720, 3890, 'x')
    check(at(3695, 'x') is not None and not held, 'Select opens the status screen, which holds the game')
    x1, x2 = at(3995, 'x'), at(4060, 'x')
    check(None not in (x1, x2) and x2 < x1, f'A closes the status screen (walks again {x1} -> {x2})')
    check(seen(4100, 4190, '[menu]'), 'Start opens the menu')
    check(seen(4200, 4300, '[no menu]'), 'Start closes the menu')
    check(seen(4350, 4440, '[menu]'), "player 2's Start opens the menu")
    check(seen(4450, 4540, '[no menu]'), "player 2's Start closes the menu")
    check(seen(4550, 4553, 'p2.jump') and seen(4600, 4603, 'p2.left') and seen(4650, 4653, 'p2.qload'),
          "player 2's K, Home and P")
    check('Start + button 4: quit' in log and 'test: exit at' not in log and code == 0,
          f'hold Start + D quits (exit {code})')
    check(not seen(4800, 4900, '[menu]'), 'the quit combination does not open the menu')

    dying_save(build, keen4)

    if keep or fails:
        open(game + '/log.txt', 'w').write(log)
        print('game folder kept:', game)
    else:
        shutil.rmtree(game)
    print('buttons: %s' % ('%d FAILED' % len(fails) if fails else 'all passed'))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
