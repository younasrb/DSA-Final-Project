@echo off
echo Compiling Hajj Crowd Management ^& Safety System...
g++ -std=c++17 -Wall -Wextra -O2 -Iinclude src/CSVLoader.cpp src/ZoneLinkedList.cpp src/GateQueue.cpp src/MedicalTriageHeap.cpp src/PilgrimHashTable.cpp src/PilgrimAVLTree.cpp src/HajjGraph.cpp src/Algorithms.cpp src/HajjSystem.cpp src/HajjSystemApi.cpp src/WebServer.cpp src/main.cpp -o hajj_system.exe -lws2_32
if %ERRORLEVEL% NEQ 0 (
    echo Build FAILED!
    exit /b 1
)
echo Build SUCCESS!
echo   Console menu     : hajj_system.exe
echo   Web control room : hajj_system.exe --web   (then open http://localhost:8080)
echo   Self-test        : hajj_system.exe --verify
