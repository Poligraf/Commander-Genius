#!/bin/sh
# Cross-build Commander Genius for the Pandory DX. Usage: sh ports/pandory/build.sh [--sdk DIR] [--out DIR] [--test]
# --test builds the PC test program instead (tests/buttons_test.sh uses it).
set -e
SDK=/opt/pandorydx; OUT=; TEST=
SRC=$(cd "$(dirname "$0")/../.." && pwd)
while [ $# -gt 0 ]; do
	case $1 in
		--sdk) SDK=$2; shift 2 ;;
		--out) OUT=$2; shift 2 ;;
		--test) TEST=1; shift ;;
		*) echo "usage: $0 [--sdk DIR] [--out DIR] [--test]" >&2; exit 2 ;;
	esac
done
git -C "$SRC" submodule update --init --recursive 2>/dev/null || true
VERSION=$(git -C "$SRC" describe --tags --always --dirty 2>/dev/null || echo release)
LAUNCHER="-DCMAKE_C_COMPILER_LAUNCHER= -DCMAKE_CXX_COMPILER_LAUNCHER="
command -v ccache >/dev/null 2>&1 && LAUNCHER="-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache"
if [ -n "$TEST" ]; then
	OUT=${OUT:-$SRC/build/pandory-test}
	sh "$SRC/ports/pandory/deps.sh" "$OUT/deps" --sdk "$SDK" --host
	TESTHOOKS=ON
	CONF=
else
	OUT=${OUT:-$SRC/build/pandory}
	sh "$SRC/ports/pandory/deps.sh" "$OUT/deps" --sdk "$SDK"
	TESTHOOKS=OFF
	CONF="-DCMAKE_TOOLCHAIN_FILE=$SRC/ports/pandory/linaro_armhf.cmake"
fi
cmake -S "$SRC" -B "$OUT" -G Ninja $LAUNCHER $CONF -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-DDOWNLOADER=OFF -DUSE_CRASHHANDLER=OFF -DUSE_VIRTUALPAD=OFF -DUSE_OPENGL=OFF -DUSE_BOOST=OFF \
	-DPANDORY=ON -DCG_TEST=$TESTHOOKS -DPANDORY_SDK="$SDK" -DPANDORY_DEPS="$OUT/deps" -DPANDORY_VERSION="$VERSION"
cmake --build "$OUT" --target CGeniusExe
echo "built: $(find "$OUT/src" -maxdepth 2 -name CGeniusExe -type f | head -1)"
