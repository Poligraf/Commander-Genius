# Pandory DX build of Commander Genius. Included from the top-level CMakeLists.txt when -DPANDORY=ON.
# SDL2 and SDL2_image are the device's own libraries (and so are libz, freetype and libstdc++ 6);
# SDL2_mixer 2.0.4 (with libogg/libvorbis) and SDL2_ttf 2.0.15 are built from source and linked in.
# PANDORY_DEPS is prepared by ports/pandory/build.sh.
# With -DCG_TEST=ON and no toolchain file it builds a PC test program (tests/).
enable_language(C CXX)
option(CG_TEST "PC build with scripted keys and a state probe (never for the device)" OFF)
set(PANDORY_SDK "/opt/pandorydx" CACHE PATH "pandorydx-toolchain checkout")
set(PANDORY_DEPS "" CACHE PATH "dependency sources (ports/pandory/build.sh)")
set(PANDORY_VERSION "dev" CACHE STRING "version shown in the log")
if(NOT EXISTS "${PANDORY_DEPS}/include/SDL2/SDL_mixer.h")
    message(FATAL_ERROR "PANDORY_DEPS is not prepared: use ports/pandory/build.sh")
endif()
set(_PORT "${CMAKE_CURRENT_SOURCE_DIR}/ports/pandory")

add_definitions(-DCG_PANDORY -DPANDORY_VERSION="${PANDORY_VERSION}" -D_REENTRANT)
if(CG_TEST)
    add_definitions(-DCG_TEST)
endif()
include_directories(BEFORE "${_PORT}" "${PANDORY_DEPS}/include" "${PANDORY_DEPS}/include/SDL2")
# <string_view>/<optional> for GCC 6; char is signed on the PC the game was written on
add_compile_options(-fsigned-char)
if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 7)
    include_directories(SYSTEM "${_PORT}/compat")
endif()

set(_D "${PANDORY_DEPS}")
if(CMAKE_CROSSCOMPILING)
    set(_L "${PANDORY_SDK}/libraries_from_pandoradx")
    set(_SDL2 "${_L}/libSDL2-2.0.so.0")
    set(_SDL2_IMAGE "${_L}/libSDL2_image-2.0.so.0")
    set(_FREETYPE "${_L}/libfreetype.so.6")
    set(ZLIB_INCLUDE_DIR "${_D}/zlib" CACHE PATH "" FORCE)
    set(ZLIB_LIBRARY "${_L}/libz.so.1" CACHE FILEPATH "" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath-link,${_L} -Wl,--allow-shlib-undefined")
else()
    find_library(_SDL2 SDL2 REQUIRED)
    find_library(_SDL2_IMAGE SDL2_image REQUIRED)
    find_library(_FREETYPE freetype REQUIRED)
endif()

# libogg + libvorbis (music and the trophy sound)
file(GLOB _OGG "${_D}/ogg/src/*.c")
add_library(cg_ogg STATIC ${_OGG})
target_include_directories(cg_ogg PUBLIC "${_D}/ogg/include")
set(_V "${_D}/vorbis/lib")
add_library(cg_vorbis STATIC ${_V}/analysis.c ${_V}/bitrate.c ${_V}/block.c ${_V}/codebook.c
    ${_V}/envelope.c ${_V}/floor0.c ${_V}/floor1.c ${_V}/info.c ${_V}/lookup.c ${_V}/lpc.c
    ${_V}/lsp.c ${_V}/mapping0.c ${_V}/mdct.c ${_V}/psy.c ${_V}/registry.c ${_V}/res0.c
    ${_V}/sharedbook.c ${_V}/smallft.c ${_V}/synthesis.c ${_V}/window.c ${_V}/vorbisfile.c)
target_include_directories(cg_vorbis PUBLIC "${_D}/vorbis/include" PRIVATE "${_V}")
target_compile_options(cg_vorbis PRIVATE -include alloca.h)
target_link_libraries(cg_vorbis cg_ogg m)

file(GLOB _MIX "${_D}/SDL_mixer/*.c")
list(FILTER _MIX EXCLUDE REGEX "/(playmus|playwave)\\.c$")
add_library(SDL2_mixer STATIC ${_MIX})
target_compile_definitions(SDL2_mixer PRIVATE MUSIC_WAV MUSIC_OGG)
target_link_libraries(SDL2_mixer cg_vorbis "${_SDL2}" m dl)

add_library(SDL2_ttf STATIC "${_D}/SDL_ttf/SDL_ttf.c")
target_include_directories(SDL2_ttf PRIVATE "${_D}/freetype/include")
if(CMAKE_CROSSCOMPILING)  # SDL_ceilf is newer than the device's SDL 2.0.7
    target_compile_options(SDL2_ttf PRIVATE -DSDL_ceilf=ceilf -include math.h)
endif()
target_link_libraries(SDL2_ttf "${_SDL2}" "${_FREETYPE}" m)
# the top-level file adds -std=c99 to CMAKE_C_FLAGS; these libraries need the GNU dialect
set_target_properties(cg_ogg cg_vorbis SDL2_mixer SDL2_ttf PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)

# What the project's own Find modules ask for
set(SDL2_INCLUDE_DIR "${_D}/include/SDL2" CACHE PATH "" FORCE)
set(SDL2_LIBRARY_TEMP "${_SDL2}" CACHE INTERNAL "" FORCE)
set(SDL2_LIBRARY "${_SDL2}" CACHE STRING "" FORCE)
set(SDL2_IMAGE_INCLUDE_DIR "${_D}/include/SDL2" CACHE PATH "" FORCE)
set(SDL2_IMAGE_LIBRARY "${_SDL2_IMAGE}" CACHE FILEPATH "" FORCE)
set(SDL2_MIXER_INCLUDE_DIR "${_D}/include/SDL2" CACHE PATH "" FORCE)
set(SDL2_MIXER_LIBRARY SDL2_mixer CACHE STRING "" FORCE)
set(SDL2_TTF_INCLUDE_DIR "${_D}/include/SDL2" CACHE PATH "" FORCE)
set(SDL2_TTF_LIBRARY SDL2_ttf CACHE STRING "" FORCE)
