#!/bin/sh
# Build the device zip into ../dist. Usage: sh ports/pandory/package.sh [--sdk DIR]
set -e
SDK=/opt/pandorydx
[ "$1" = --sdk ] && SDK=$2
SRC=$(cd "$(dirname "$0")/../.." && pwd)
DIST=$(dirname "$SRC")/dist
B=$SRC/build/pandory
rm -rf "$B"
sh "$SRC/ports/pandory/build.sh" --sdk "$SDK"
STAGE=$(mktemp -d)
G=$STAGE/cgenius/pandory/cgenius
L=$STAGE/cgenius/roms_pandory/scripts
mkdir -p "$G/games" "$G/licenses" "$G/libs" "$L"
cp "$B/src/CGeniusExe" "$G/"
"$SDK/existing_toolchain_gcc_6.3.1_linaro/bin/arm-linux-gnueabihf-strip" "$G/CGeniusExe"
cp -r "$SRC/vfsroot/global" "$SRC/vfsroot/scripts" "$G/"
cp "$SRC/ports/pandory/README.txt" "$G/"
cp "$SRC/LICENSE" "$G/LICENSE.txt"
cp "$SRC/src/engine/cosmos/LICENSE" "$G/licenses/cosmos.txt"
D=$B/deps
cp "$D/SDL_mixer/COPYING.txt" "$G/licenses/SDL_mixer.txt"
cp "$D/SDL_ttf/COPYING.txt" "$G/licenses/SDL_ttf.txt"
cp "$D/ogg/COPYING" "$G/licenses/libogg.txt"
cp "$D/vorbis/COPYING" "$G/licenses/libvorbis.txt"
# the Pandora Box DX 1.1 (board K6216) has no SDL2_image
cp "$SDK/libraries_from_pandoradx/libSDL2_image-2.0.so.0.0.1" "$G/libs/libSDL2_image-2.0.so.0"
cp "$SRC/ports/pandory/licenses/SDL2_image.txt" "$G/licenses/"
echo "Put one folder per game here (see README.txt)." > "$G/games/put_your_games_here.txt"
cp "$SRC/ports/pandory/cgenius_launcher.sh" "$L/"
chmod 755 "$G/CGeniusExe" "$L/cgenius_launcher.sh"
mkdir -p "$DIST"
rm -f "$DIST/cgenius.zip"
(cd "$STAGE" && zip -q -r -X "$DIST/cgenius.zip" cgenius)
rm -rf "$STAGE"
echo "packaged: $DIST/cgenius.zip"
