# ============================================================================
#  Game Boy project template (GBDK-2020 + CMake)
#
#  Build:   cmake -S . -B build -G Ninja
#           cmake --build build              -> build/<project>.gb
#  Play:    cmake --build build --target run (opens the ROM in mGBA)
#
#  To start a new game: copy this folder, change the project() name and
#  GAME_TITLE below, and put your .c/.h files in src/.
# ============================================================================
cmake_minimum_required(VERSION 3.20)

# LANGUAGES NONE: GBDK's lcc is not a normal C compiler, so CMake's own
# compiler checks would fail. We call lcc ourselves with custom commands.
project(Focus LANGUAGES NONE)

# ---- Game settings ----------------------------------------------------------
set(GAME_TITLE "MYGAME" CACHE STRING "Cartridge title in the ROM header (max 11 letters, A-Z 0-9)")
option(GB_COLOR "Make the ROM Game Boy Color compatible (still runs on the original Game Boy)" OFF)
# Cartridge type: 0x00 = plain 32 KB ROM. For bigger games use an MBC, e.g. 0x19 = MBC5
# (also set GB_ROM_BANKS). See the GBDK manual, "ROM/RAM banking and MBCs".
set(GB_CART_TYPE "" CACHE STRING "Cartridge/MBC type, e.g. 0x19 for MBC5 (empty = plain 32 KB ROM)")
set(GB_ROM_BANKS "" CACHE STRING "Number of ROM banks when using an MBC, e.g. 4 (empty = auto)")

# ---- Tools -------------------------------------------------------------------
# GBDK location: -DGBDK_ROOT=..., or the GBDK_HOME environment variable, or ~/gbdk
if (DEFINED ENV{GBDK_HOME})
    set(_gbdk_default "$ENV{GBDK_HOME}")
elseif (WIN32)
    file(TO_CMAKE_PATH "$ENV{USERPROFILE}/gbdk" _gbdk_default)
else ()
    set(_gbdk_default "$ENV{HOME}/gbdk")
endif ()
set(GBDK_ROOT "${_gbdk_default}" CACHE PATH "Folder where GBDK-2020 is installed")

find_program(LCC lcc PATHS "${GBDK_ROOT}/bin" NO_DEFAULT_PATH)
if (NOT LCC)
    message(FATAL_ERROR "Couldn't find lcc in ${GBDK_ROOT}/bin. Install GBDK-2020 or pass -DGBDK_ROOT=<folder>.")
endif ()

find_program(EMULATOR NAMES mGBA mgba mgba-qt
        PATHS "C:/Program Files/mGBA" "/Applications/mGBA.app/Contents/MacOS")

# ---- Compiler / linker flags -------------------------------------------------
set(LCC_CFLAGS "" CACHE STRING "Extra compiler flags for lcc, e.g. -Wf--max-allocs-per-node50000 (slower build, smaller code)")
separate_arguments(LCC_CFLAGS)
# -Wm... options go to makebin, which writes the ROM header.
# -Wl-m / -Wl-j also write a .map and .noi symbol file next to the ROM: debugging
# emulators such as Emulicious or BGB use them to show your function names.
set(LCC_LDFLAGS "-Wm-yn${GAME_TITLE}" -Wl-m -Wl-j)
if (GB_COLOR)
    list(APPEND LCC_LDFLAGS -Wm-yc)
endif ()
if (GB_CART_TYPE)
    list(APPEND LCC_LDFLAGS "-Wl-yt${GB_CART_TYPE}")
endif ()
if (GB_ROM_BANKS)
    list(APPEND LCC_LDFLAGS "-Wl-yo${GB_ROM_BANKS}")
endif ()

# Visual Studio sets INCLUDE/LIB to the Windows C headers and libraries, and GBDK's
# compiler would use them instead of its own. Run lcc with those cleared.
set(RUN_LCC ${CMAKE_COMMAND} -E env --unset=INCLUDE --unset=LIB "${LCC}")

# ---- Sources -----------------------------------------------------------------
# Every .c file in src/ is part of the game. CONFIGURE_DEPENDS makes CMake notice
# new files on the next build.
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.c")
file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.h")

# Compile each .c to its own .o, so only changed files are recompiled.
# (Any header change recompiles everything: simple and always correct.)
set(GAME_OBJECTS "")
foreach (src IN LISTS GAME_SOURCES)
    file(RELATIVE_PATH rel "${CMAKE_SOURCE_DIR}/src" "${src}")
    string(REGEX REPLACE "\\.c$" ".o" rel_obj "${rel}")
    set(obj "${CMAKE_BINARY_DIR}/obj/${rel_obj}")
    get_filename_component(obj_dir "${obj}" DIRECTORY)
    add_custom_command(
            OUTPUT "${obj}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${obj_dir}"
            COMMAND ${RUN_LCC} ${LCC_CFLAGS} -I "${CMAKE_SOURCE_DIR}/src" -c -o "${obj}" "${src}"
            DEPENDS "${src}" ${GAME_HEADERS}
            COMMENT "Compiling ${rel}"
            VERBATIM)
    list(APPEND GAME_OBJECTS "${obj}")
endforeach ()

# Link all objects into the ROM.
set(GAME_ROM "${CMAKE_BINARY_DIR}/${PROJECT_NAME}.gb")
add_custom_command(
        OUTPUT "${GAME_ROM}"
        COMMAND ${RUN_LCC} ${LCC_LDFLAGS} -o "${GAME_ROM}" ${GAME_OBJECTS}
        DEPENDS ${GAME_OBJECTS}
        COMMENT "Linking ${PROJECT_NAME}.gb"
        VERBATIM)

# "rom" is built by default (cmake --build build).
add_custom_target(rom ALL DEPENDS "${GAME_ROM}" SOURCES ${GAME_SOURCES} ${GAME_HEADERS})

# "run" builds the ROM, then opens it in the emulator.
if (EMULATOR)
    add_custom_target(run
            COMMAND "${EMULATOR}" "${GAME_ROM}"
            DEPENDS rom
            COMMENT "Starting ${PROJECT_NAME}.gb in mGBA"
            USES_TERMINAL VERBATIM)
else ()
    message(STATUS "mGBA not found: the 'run' target is disabled. Pass -DEMULATOR=<path> to enable it.")
endif ()

message(STATUS "GBDK: ${GBDK_ROOT}   ROM: ${GAME_ROM}")