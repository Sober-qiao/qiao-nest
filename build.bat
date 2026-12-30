@echo off
setlocal
cd /d "%~dp0"

if not exist "src\main.cpp" (
  echo [build failed] cannot find src\main.cpp
  exit /b 1
)

rem ---- locate a MinGW-w64 / TDM-GCC toolchain ----
set "TOOLCHAIN="
for /f "delims=" %%I in ('where g++ 2^>nul') do if not defined TOOLCHAIN set "TOOLCHAIN=%%~dpI"
if not defined TOOLCHAIN if exist "D:\development\Dev-Cpp\MinGW64\bin\g++.exe" set "TOOLCHAIN=D:\development\Dev-Cpp\MinGW64\bin\"
if not defined TOOLCHAIN (
  echo [build failed] g++ not found. Install MinGW-w64 / TDM-GCC and add its bin folder to PATH.
  exit /b 1
)
if not exist "build" mkdir "build"

rem ---- icon assets: app.ico (embedded in exe) and logo.png (sidebar logo) ----
rem They are generated from tools\mkicon.cpp, so the repo only needs the source.
if not exist "src\app.ico" goto gen_icons
if not exist "src\logo.png" goto gen_icons
goto have_icons

:gen_icons
echo [build] generating icon resources from tools\mkicon.cpp ...
"%TOOLCHAIN%g++.exe" -std=c++14 -O2 -municode -DUNICODE -D_UNICODE -finput-charset=UTF-8 -fexec-charset=UTF-8 tools\mkicon.cpp -o "build\mkicon.exe" -lgdiplus -lole32 -lgdi32 -luuid
if errorlevel 1 (
  echo [build failed] cannot compile tools\mkicon.cpp
  exit /b 1
)
"build\mkicon.exe" src\app.ico docs\icon_preview.png
if errorlevel 1 (
  echo [build failed] icon generation failed
  exit /b 1
)
if not exist "src\logo.png" "build\mkicon.exe" logo 192 src\logo.png

:have_icons
rem ---- resource object (app icon + version info) ----
"%TOOLCHAIN%windres.exe" -I src src\app.rc -O coff -o "build\res.o"
if errorlevel 1 (
  echo [build failed] windres error
  exit /b 1
)

rem ---- main program ----
"%TOOLCHAIN%g++.exe" -std=c++14 -O2 -mwindows -municode -DUNICODE -D_UNICODE -finput-charset=UTF-8 -fexec-charset=UTF-8 -Isrc src\main.cpp src\app.cpp src\pages.cpp src\store.cpp "build\res.o" -o "build\app.exe" -lgdiplus -lcomctl32 -lole32 -lshlwapi -lgdi32 -luser32 -lshell32
if errorlevel 1 (
  echo [build failed] compile error
  exit /b 1
)

rem ---- copy to the final exe name (U+4FA8 U+306E U+5C0F U+5D1C) without non-ASCII bytes in this file ----
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -Command "$ErrorActionPreference='Stop'; $n=-join([char]0x4FA8,[char]0x306E,[char]0x5C0F,[char]0x7A9D); Copy-Item -LiteralPath 'build\app.exe' -Destination ($n+'.exe') -Force"
if errorlevel 1 (
  echo [copy failed] close the running program first
  exit /b 1
)
echo [build ok] built exe next to build.bat
exit /b 0
