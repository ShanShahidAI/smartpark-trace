@echo off
setlocal
cd /d "%~dp0"
if not exist "build" mkdir "build"
echo Building SmartPark C++ API engine...
set "SOURCES=backend\bridge\web_bridge.cpp backend\parking\Vehicle.cpp backend\parking\ParkingSlot.cpp backend\parking\ParkingLot.cpp backend\linear\LinkedList.cpp backend\linear\VehicleQueue.cpp backend\linear\VehicleStack.cpp backend\linear\PriorityQueue.cpp backend\algorithms\Search.cpp backend\algorithms\Sort.cpp backend\billing\FeeCalculator.cpp backend\linear\DoublyLinkedList.cpp backend\linear\CircularLinkedList.cpp backend\linear\DynamicVehicleArray.cpp backend\parking\ParkingSystem.cpp backend\trees\BST.cpp backend\trees\AVLTree.cpp"
call "%~dp0detect_cpp_compiler.bat"
if errorlevel 1 goto no_compiler
where g++ >nul 2>nul
if not errorlevel 1 (
    g++ -std=c++17 -O2 -Ibackend/trees -Ibackend/linear -Ibackend/algorithms -Ibackend/parking -Ibackend/billing -Ibackend/analytics -Ibackend/ccp -Ibackend/bridge %SOURCES% -o "build\smartpark_bridge.exe"
    goto result
)
where cl >nul 2>nul
if not errorlevel 1 (
    cl /nologo /std:c++17 /EHsc /O2 /Ibackend\trees /Ibackend\linear /Ibackend\algorithms /Ibackend\parking /Ibackend\billing /Ibackend\analytics /Ibackend\ccp /Ibackend\bridge /Fo"build\\" %SOURCES% /Fe"build\smartpark_bridge.exe"
    goto result
)
goto no_compiler
:no_compiler
echo ERROR: No C++17 compiler found on PATH.
echo Install MinGW-w64 g++ or open a Visual Studio x64 Native Tools Command Prompt.
if not "%~1"=="-nopause" pause
exit /b 1
:result
if errorlevel 1 (
    echo ERROR: C++ bridge compilation failed.
    if not "%~1"=="-nopause" pause
    exit /b 1
)
echo SUCCESS: build\smartpark_bridge.exe
if not "%~1"=="-nopause" pause
exit /b 0
