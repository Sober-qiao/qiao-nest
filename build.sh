#!/usr/bin/env bash
# 侨の小窝 - 一键构建脚本（MSYS2 / Git Bash / GitHub Actions）
# 依赖：MinGW-w64 g++ 与 windres（TDM-GCC 或 MSYS2 的 mingw-w64-ucrt-x86_64-gcc 均可）
# 用法：bash build.sh        产物：build/app.exe（Windows 下 build.bat 会再复制为 侨の小窝.exe）
set -euo pipefail
cd "$(dirname "$0")"

CXX="${CXX:-g++}"
WINDRES="${WINDRES:-windres}"
CXXFLAGS=(-std=c++14 -O2 -DUNICODE -D_UNICODE -finput-charset=UTF-8 -fexec-charset=UTF-8)

mkdir -p build

# 1) 图标资源：app.ico（windres 用）与 logo.png（侧栏 Logo），缺失时由 tools/mkicon.cpp 生成
if [ ! -f src/app.ico ] || [ ! -f src/logo.png ]; then
  echo "[build] generating icon resources from tools/mkicon.cpp ..."
  "$CXX" "${CXXFLAGS[@]}" -municode tools/mkicon.cpp -o build/mkicon.exe -lgdiplus -lole32 -lgdi32 -luuid
  ./build/mkicon.exe src/app.ico docs/icon_preview.png
  [ -f src/logo.png ] || ./build/mkicon.exe logo 192 src/logo.png
fi

# 2) 资源目标文件（图标 + 版本信息）
"$WINDRES" -I src src/app.rc -O coff -o build/res.o

# 3) 主程序
"$CXX" "${CXXFLAGS[@]}" -mwindows -municode -Isrc \
  src/main.cpp src/app.cpp src/pages.cpp src/store.cpp build/res.o \
  -o build/app.exe \
  -lgdiplus -lcomctl32 -lole32 -lshlwapi -lgdi32 -luser32 -lshell32 \
  -static-libgcc -static-libstdc++

echo "[build ok] build/app.exe"
