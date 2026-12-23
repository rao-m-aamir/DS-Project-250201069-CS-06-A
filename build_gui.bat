@echo off
setlocal

rem Builds the raylib dashboard: build\dashboard.exe

set VCVARS="C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist %VCVARS% (
    call %VCVARS% >nul
)

rem raylib is downloaded once into third_party\raylib (it is not stored in git).
rem The SHA-256 check makes sure the downloaded file is the official release.
set RAYLIB=third_party\raylib
if exist %RAYLIB%\include\raylib.h goto build

echo Downloading raylib 6.2 ...
if not exist third_party mkdir third_party
powershell -NoProfile -Command "$ErrorActionPreference = 'Stop'; $zip = 'third_party\raylib.zip'; Invoke-WebRequest -Uri 'https://github.com/raysan5/raylib/releases/download/6.2/raylib-6.2_win64_msvc16.zip' -OutFile $zip; if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne '8467B5DD6DB4D7AB942F3148A3D30D93BE6ED9B2FAB88069D177E59604268EBD') { Remove-Item $zip; throw 'raylib download has the wrong checksum' }; Expand-Archive $zip third_party -Force; Rename-Item 'third_party\raylib-6.2_win64_msvc16' 'raylib'; Remove-Item $zip"
if errorlevel 1 (
    echo Could not download raylib.
    exit /b 1
)

:build
if not exist build\gui mkdir build\gui

cl /nologo /std:c++17 /O2 /EHsc /W4 /MD /Iinclude /I%RAYLIB%\include ^
    gui\Dashboard.cpp ^
    gui\Widgets.cpp ^
    src\CSVLoader.cpp ^
    src\DynamicArrayStore.cpp ^
    src\AVLTreeStore.cpp ^
    src\HashTableStore.cpp ^
    src\Benchmark.cpp ^
    /Fo:build\gui\ /Fe:build\dashboard.exe ^
    /link /LIBPATH:%RAYLIB%\lib raylib.lib opengl32.lib gdi32.lib winmm.lib user32.lib shell32.lib ^
    /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup

if %errorlevel% neq 0 (
    echo Build failed.
    exit /b %errorlevel%
)

echo Built build\dashboard.exe successfully.
