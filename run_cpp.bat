@echo off
setlocal
cd /d "%~dp0"
if not exist "build" mkdir "build"
call "FullStack_Web\detect_cpp_compiler.bat"
if errorlevel 1 goto fail
where g++ >nul 2>nul
if not errorlevel 1 (
    g++ -std=c++17 -O2 "Standalone_CPP\SmartPark.cpp" -o "build\smartpark_cpp.exe"
    goto ready
)
where cl >nul 2>nul
if not errorlevel 1 (
    cl /nologo /std:c++17 /EHsc /O2 /Fo"build\\" "Standalone_CPP\SmartPark.cpp" /Fe"build\smartpark_cpp.exe"
    goto ready
)
goto fail
:ready
if errorlevel 1 goto fail
pushd "Standalone_CPP"
if not exist "data" mkdir "data"
"..\build\smartpark_cpp.exe"
popd
pause
exit /b 0
:fail
echo C++ build failed. Check compiler installation and output.
pause
exit /b 1
