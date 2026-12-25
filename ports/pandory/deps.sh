#!/bin/sh
# Fetch the pinned dependency sources and lay them out. Usage: sh deps.sh <dir> [--sdk DIR] [--host]
# --host: PC test build (the PC's SDL2 headers instead of 2.0.7).
set -e
D=$1; shift; HOSTSDL=
while [ $# -gt 0 ]; do
    case $1 in
        --sdk) shift 2 ;;
        --host) HOSTSDL=1; shift ;;
        *) echo "usage: $0 <dir> [--sdk DIR] [--host]" >&2; exit 2 ;;
    esac
done
mkdir -p "$D/dl"
get() { # file sha256 url
    [ -f "$D/dl/$1" ] || curl -fsSL -o "$D/dl/$1" "$3"
    echo "$2  $D/dl/$1" | sha256sum -c --quiet
}
get SDL_mixer-2.0.4.tar.gz 5605b6f230717acf6d09549671f7fe03f006700c61a61b86042888f81792e2b3 https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/release-2.0.4.tar.gz
get SDL_ttf-2.0.15.tar.gz 02e887b560faf398cbd60f56ce0a1cbaf96012dd4ddaa455f8307cb4911c86cc https://github.com/libsdl-org/SDL_ttf/archive/refs/tags/release-2.0.15.tar.gz
get freetype-2.8.1.tar.gz 876711d064a6a1bd74beb18dd37f219af26100f72daaebd2d86cb493d7cd7ec6 https://download.savannah.gnu.org/releases/freetype/freetype-2.8.1.tar.gz
get SDL2-2.0.7.tar.gz ee35c74c4313e2eda104b14b1b86f7db84a04eeab9430d56e001cea268bf4d5e https://www.libsdl.org/release/SDL2-2.0.7.tar.gz
get SDL_image.h 196f19cc2069bcbb4f94c213781ec5311769bf092c19855dfbe0883e4ed2dbc5 https://raw.githubusercontent.com/libsdl-org/SDL_image/release-2.0.1/SDL_image.h
get libogg-1.3.5.tar.gz 0eb4b4b9420a0f51db142ba3f9c64b333f826532dc0f48c6410ae51f4799b664 https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.gz
get libvorbis-1.3.7.tar.gz 0e982409a9c3fc82ee06e08205b1355e5c6aa4c36bca58146ef399621b0ce5ab https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.gz
get zlib-1.2.11.tar.gz 629380c90a77b964d896ed37163f5c3a34f6e6d897311f1df2a7016355c45eff https://github.com/madler/zlib/archive/refs/tags/v1.2.11.tar.gz
unpack() { rm -rf "$D/$1"; mkdir -p "$D/$1"; tar -xzf "$D/dl/$2" -C "$D/$1" --strip-components=1; }
unpack SDL_mixer SDL_mixer-2.0.4.tar.gz
unpack SDL_ttf SDL_ttf-2.0.15.tar.gz
unpack freetype freetype-2.8.1.tar.gz
unpack sdl2 SDL2-2.0.7.tar.gz
unpack ogg libogg-1.3.5.tar.gz
unpack vorbis libvorbis-1.3.7.tar.gz
unpack zlib zlib-1.2.11.tar.gz
# libogg's generated header
printf '%s\n' '#ifndef __CONFIG_TYPES_H__' '#define __CONFIG_TYPES_H__' '#include <stdint.h>' \
    'typedef int16_t ogg_int16_t;' 'typedef uint16_t ogg_uint16_t;' 'typedef int32_t ogg_int32_t;' \
    'typedef uint32_t ogg_uint32_t;' 'typedef int64_t ogg_int64_t;' 'typedef uint64_t ogg_uint64_t;' \
    '#endif' > "$D/ogg/include/ogg/config_types.h"
rm -rf "$D/include"; mkdir -p "$D/include/SDL2"
if [ -n "$HOSTSDL" ]; then
    cp /usr/include/SDL2/*.h "$D/include/SDL2/"
else
    cp "$D"/sdl2/include/*.h "$D/include/SDL2/"
    cp "$D/dl/SDL_image.h" "$D/include/SDL2/SDL_image.h"
fi
cp "$D/SDL_mixer/SDL_mixer.h" "$D/SDL_ttf/SDL_ttf.h" "$D/include/SDL2/"
