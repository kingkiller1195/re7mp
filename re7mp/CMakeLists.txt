cmake_minimum_required(VERSION 3.20)
project(re7mp LANGUAGES CXX)
if(WIN32)
  enable_language(RC)  # for the embedded Lua script (src/app.rc)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Engine + transport + game locator, shared by the GUI, the CLI and the tests.
add_library(re7mp_core STATIC
  src/engine.cpp
  src/tcp_transport.cpp
  src/steam_transport.cpp
  src/ip_link.cpp
  src/game_locator.cpp
  src/save_sync.cpp
  src/coop_folder.cpp
  src/local_coop.cpp src/local_pads.cpp
  src/save_resign.cpp
  src/zip_extract.cpp
  src/updater.cpp
  src/installer.cpp
  src/re8_coop.cpp
  src/biorand_seed.cpp
  src/seed_share.cpp
  src/creator_pass.cpp)
target_include_directories(re7mp_core PUBLIC src)
find_package(Threads REQUIRED)
target_link_libraries(re7mp_core PUBLIC Threads::Threads)
if(WIN32)
  target_link_libraries(re7mp_core PUBLIC ws2_32 bcrypt)
endif()

# Headless front end and tests (cross-platform).
add_executable(re7mp_cli src/cli_main.cpp)
target_link_libraries(re7mp_cli PRIVATE re7mp_core)
add_executable(re7mp_tests tests/core_tests.cpp)
target_link_libraries(re7mp_tests PRIVATE re7mp_core)
# The tests read the Lua script to check its release number matches src/version.hpp.
target_compile_definitions(re7mp_tests PRIVATE RE7MP_LUA_PATH="${CMAKE_CURRENT_SOURCE_DIR}/lua/re7mp.lua"
                           RE7MP_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/tests/data"
                           RE7MP_MODELS_ZIP="${CMAKE_CURRENT_SOURCE_DIR}/modpack/third-person-full-models.zip")

# The GUI: the exe you actually use. Lua script is embedded via src/app.rc.
if(WIN32)
  add_executable(re7mp WIN32 src/gui_win.cpp src/banner_art_win.cpp src/http_win.cpp src/steam_dyn_win.cpp src/local_games_win.cpp src/local_pads_win.cpp src/voice_win.cpp src/app.rc)
  target_link_libraries(re7mp PRIVATE re7mp_core winhttp advapi32 comdlg32 ole32 windowscodecs hid cfgmgr32 winmm)
  # (12.31, 29 Nov) The program is called Molded Together Launcher now (RE7 is ours, RE8 is croissant's, BioRand comes later: one launcher for all of them). Only the
  # FILE name changes; the target stays "re7mp" so the build scripts and tests keep working, and re7mp.ini (the settings) keeps its name so nobody loses them.
  set_target_properties(re7mp PROPERTIES OUTPUT_NAME "Molded Together Launcher")
  # 10.13: the full character models are INSIDE the exe now (resource 103, modpack/third-person-full-models.zip, made by tools/pack_models.py), so
  # nothing is copied beside it any more. (An older exe looked in a modpack folder next to itself; the installer still does, as a fallback.)
  set_source_files_properties(src/app.rc PROPERTIES OBJECT_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/lua/re7mp.lua;${CMAKE_CURRENT_SOURCE_DIR}/data/re7mp/defaults.json;${CMAKE_CURRENT_SOURCE_DIR}/modpack/third-person-full-models.zip;${CMAKE_CURRENT_SOURCE_DIR}/data/re7mp_icon.ico;${CMAKE_CURRENT_SOURCE_DIR}/tools/probes/re7mp_probe.lua;${CMAKE_CURRENT_SOURCE_DIR}/addons/friend.lua;${CMAKE_CURRENT_SOURCE_DIR}/addons/vr.lua;${CMAKE_CURRENT_SOURCE_DIR}/data/portraits/ethan.jpg;${CMAKE_CURRENT_SOURCE_DIR}/data/badges/re7.png;${CMAKE_CURRENT_SOURCE_DIR}/data/badges/re8.png;${CMAKE_CURRENT_SOURCE_DIR}/data/badges/more.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/window.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/start.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/plate.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/card.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/red.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/brush.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/blob.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/rank0.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/rank1.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/rank2.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/rank3.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/rank4.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/frost.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/gold.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/goldbrush.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/rime.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/stickers.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/shell.jpg;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/shell_tint.jpg;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/reels.jpg;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/label.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/label_tint.jpg;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/polaroid.png;${CMAKE_CURRENT_SOURCE_DIR}/data/mold/tapebit.png")
endif()

foreach(t re7mp_core re7mp_cli re7mp_tests re7mp)
  if(TARGET ${t})
    if(MSVC)
      target_compile_options(${t} PRIVATE /W4 /permissive- /utf-8)
      # Static CRT so the exe runs on a friend's PC without the VC++ redistributable.
      set_property(TARGET ${t} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else()
      target_compile_options(${t} PRIVATE -Wall -Wextra)
    endif()
  endif()
endforeach()
