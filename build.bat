@echo off
setlocal

set VCVARS="C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist %VCVARS% (
    call %VCVARS% >nul
)

if not exist build mkdir build

cl /nologo /std:c++17 /O2 /EHsc /W4 /Iinclude ^
    src\main.cpp ^
    src\CSVLoader.cpp ^
    src\DynamicArrayStore.cpp ^
    src\AVLTreeStore.cpp ^
    src\HashTableStore.cpp ^
    src\Benchmark.cpp ^
    /Fo:build\ /Fe:build\marginpulse.exe

if %errorlevel% neq 0 (
    echo Build failed.
    exit /b %errorlevel%
)

echo Built build\marginpulse.exe successfully.
