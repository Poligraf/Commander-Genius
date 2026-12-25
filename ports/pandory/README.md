# Commander Genius on the Pandory DX

## Build
    sh ports/pandory/build.sh [--sdk /opt/pandorydx]     # ARM: build/pandory/src/CGeniusExe
    sh ports/pandory/package.sh [--sdk /opt/pandorydx]   # zip in ../dist/
`deps.sh` downloads the pinned library sources (SDL2_mixer, SDL2_ttf, ogg, vorbis, headers).
Linaro GCC 6.3.1 is enough: `compat/` maps `<string_view>` and `<optional>` to the experimental ones.

## Tests
    g++ -std=c++14 -Iports/pandory ports/pandory/tests/unit_test.cpp -o /tmp/unit && /tmp/unit
    sh ports/pandory/build.sh --test                     # PC build with test hooks
    python3 -I ports/pandory/tests/buttons_test.py  <keen4 folder>
    python3 -I ports/pandory/tests/scaling_test.py  <keen4 folder>    # needs Pillow
The button test needs Keen 4 v1.4 (the shareware episode will do). The files are only linked to.

## On the device
Player instructions, controls and switches: `README.txt` (shipped in the zip).
Log lines that matter: `display:`, `Renderer:`, `audio:`, `profile:`, and the exit code.
`CG_NO_CRASH_NOTE=1` turns the crash note off.
