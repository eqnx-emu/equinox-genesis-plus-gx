cmake_minimum_required(VERSION 3.16)

# Two targets:
#   equinox-genesis-plus-gx  the Switch .nro (built with the devkitPro toolchain file)
#   eqx_tests       host unit tests, with -DEQX_HOST_TESTS=ON

project(equinox-genesis-plus-gx LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(VERSION_MAJOR "1")
set(VERSION_MINOR "0")
set(VERSION_ALTER "0")
set(APP_TITLE "Equinox Mega Drive")
set(APP_AUTHOR "Equinox")
set(APP_VERSION "${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_ALTER}")
set(APP_ICON ${CMAKE_CURRENT_SOURCE_DIR}/icon.jpg)

option(EQX_HOST_TESTS "Build the host unit tests" OFF)

file(GLOB_RECURSE EQX_ALL_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
set(EQX_LOGIC_SRC ${EQX_ALL_SRC})
list(FILTER EQX_LOGIC_SRC EXCLUDE REGEX "/src/platform/")
# core.cpp calls into the libretro core, which is only linked for the Switch.
list(FILTER EQX_LOGIC_SRC EXCLUDE REGEX "/src/core\\.cpp$")

# Vendored miniz (MIT): memory APIs only, and no zlib-name clashes with portlibs zlib.
add_compile_definitions(MINIZ_NO_STDIO MINIZ_NO_TIME MINIZ_NO_ZLIB_COMPATIBLE_NAMES)
set(EQX_MINIZ_SRC ${CMAKE_CURRENT_SOURCE_DIR}/extern/miniz/miniz.c)
# Vendored LZMA SDK (public domain): the .7z decoder.
file(GLOB EQX_LZMA_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/extern/lzma/*.c)

if (EQX_HOST_TESTS)
    enable_testing()
    file(GLOB EQX_TEST_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
    add_executable(eqx_tests ${EQX_LOGIC_SRC} ${EQX_TEST_SRC} ${EQX_MINIZ_SRC} ${EQX_LZMA_SRC})
    target_include_directories(eqx_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/extern
        ${CMAKE_CURRENT_SOURCE_DIR}/extern/lzma)
    find_package(Threads REQUIRED)
    target_link_libraries(eqx_tests PRIVATE Threads::Threads)
    target_compile_definitions(eqx_tests PRIVATE EQX_ROMFS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/romfs")
    add_test(NAME eqx_tests COMMAND eqx_tests)
endif ()

if (NINTENDO_SWITCH)
    set(PORTLIBS_SWITCH /opt/devkitpro/portlibs/switch)

    # The libnx core is built with STATIC_LINKING: the frontend supplies the
    # libretro-common files that libretro/Makefile.common leaves out for it.
    set(RC ${CMAKE_CURRENT_SOURCE_DIR}/extern/genesis-plus-gx/libretro/libretro-common)
    set(EQX_LIBRETRO_COMMON_SRC
        ${RC}/compat/compat_posix_string.c ${RC}/compat/compat_strcasestr.c
        ${RC}/compat/compat_snprintf.c ${RC}/compat/compat_strl.c ${RC}/compat/fopen_utf8.c
        ${RC}/encodings/encoding_utf.c
        ${RC}/file/file_path.c ${RC}/file/retro_dirent.c
        ${RC}/lists/string_list.c ${RC}/lists/dir_list.c ${RC}/memmap/memalign.c
        ${RC}/streams/file_stream.c ${RC}/streams/file_stream_transforms.c
        ${RC}/string/stdstring.c
        ${RC}/vfs/vfs_implementation.c)
    # As RetroArch builds them for libnx: no sys/mman.h on the Switch.
    set_source_files_properties(${EQX_LIBRETRO_COMMON_SRC} PROPERTIES COMPILE_DEFINITIONS "SWITCH;HAVE_LIBNX")

    add_executable(equinox-genesis-plus-gx ${EQX_ALL_SRC} ${EQX_MINIZ_SRC} ${EQX_LZMA_SRC} ${EQX_LIBRETRO_COMMON_SRC})
    target_link_directories(equinox-genesis-plus-gx PRIVATE ${PORTLIBS_SWITCH}/lib)
    target_include_directories(equinox-genesis-plus-gx PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/extern
        ${CMAKE_CURRENT_SOURCE_DIR}/extern/lzma
        ${PORTLIBS_SWITCH}/include
        ${PORTLIBS_SWITCH}/include/SDL2
        ${CMAKE_CURRENT_SOURCE_DIR}/extern/genesis-plus-gx/libretro/libretro-common/include)
    target_link_libraries(equinox-genesis-plus-gx PRIVATE
        ${EQX_CORE_LIB} SDL2_ttf SDL2 freetype harfbuzz freetype png bz2 z EGL glapi drm_nouveau nx)

    target_compile_definitions(equinox-genesis-plus-gx PRIVATE EQX_APP_VERSION="${APP_VERSION}")

    nx_generate_nacp(equinox-genesis-plus-gx.nacp NAME "${APP_TITLE}" AUTHOR "${APP_AUTHOR}" VERSION "${APP_VERSION}")
    nx_create_nro(equinox-genesis-plus-gx NACP equinox-genesis-plus-gx.nacp ICON ${APP_ICON}
        ROMFS ${CMAKE_CURRENT_SOURCE_DIR}/romfs)
endif ()
