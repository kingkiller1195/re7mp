#!/bin/sh
# (12.52, 4 Dec) Builds "Molded Together Launcher.exe" for Windows from Linux (or a Steam Deck), with no Visual Studio:
# the zig compiler (pip install ziglang) cross-compiles to x86_64-windows-gnu and ships the MinGW Windows headers and libraries.
#   pip install ziglang        (once)
#   sh tools/build_windows_zig.sh
# The exe lands in build-win/. It is statically linked (no extra DLLs; it uses Windows' own Universal C Runtime, part of Windows 10/11 and of Wine/Proton).
# MSVC's build (CMakeLists.txt) is unchanged; differences of this one: MinGW ignores gui_win.cpp's "#pragma comment(linker, /manifestdependency ...)",
# so build-win/app_mingw.rc embeds the same Common Controls 6 manifest (build-win/app.manifest) next to everything app.rc embeds.
set -e
cd "$(dirname "$0")/.."
mkdir -p build-win
cd build-win
[ -f app.manifest ] || { echo "build-win/app.manifest is missing"; exit 1; }
[ -f app_mingw.rc ] || { echo "build-win/app_mingw.rc is missing"; exit 1; }
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -I../src \
  ../src/engine.cpp ../src/tcp_transport.cpp ../src/steam_transport.cpp ../src/ip_link.cpp ../src/game_locator.cpp ../src/save_sync.cpp ../src/coop_folder.cpp ../src/local_coop.cpp ../src/local_pads.cpp ../src/save_resign.cpp \
  ../src/zip_extract.cpp ../src/updater.cpp ../src/installer.cpp ../src/re8_coop.cpp ../src/biorand_seed.cpp ../src/seed_share.cpp ../src/creator_pass.cpp \
  ../src/gui_win.cpp ../src/banner_art_win.cpp ../src/http_win.cpp ../src/steam_dyn_win.cpp ../src/local_games_win.cpp ../src/local_pads_win.cpp ../src/voice_win.cpp app_mingw.rc \
  -lwinhttp -ladvapi32 -luser32 -lgdi32 -lcomctl32 -lcomdlg32 -lbcrypt -lshell32 -lole32 -lwindowscodecs -luuid -lws2_32 -lhid -lcfgmgr32 -lwinmm -Wl,--subsystem,windows -static \
  -o "Molded Together Launcher.exe"
echo "built build-win/Molded Together Launcher.exe"
