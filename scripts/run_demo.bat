@echo off
REM Windows demo script

setlocal EnableDelayedExpansion

set BUILD_DIR=build
set BIN_DIR=%BUILD_DIR%\bin\Release

echo === Distributed Messaging System Demo ===
echo.

REM Check executable files
if not exist "%BIN_DIR%\server.exe" (
    echo Error: Cannot find server.exe
    echo Please build first: cmake --build build --config Release
    pause
    exit /b 1
)

REM Start server
echo Starting server...
start "Messaging Server" "%BIN_DIR%\server.exe" --port 5555 --threads 4
timeout /t 2 /nobreak > nul

REM Start producers
echo Starting producers (3 different sources)...
start "Producer-cam_1" "%BIN_DIR%\producer.exe" --source cam_1 --rate 5
start "Producer-cam_2" "%BIN_DIR%\producer.exe" --source cam_2 --rate 3
start "Producer-cam_3" "%BIN_DIR%\producer.exe" --source cam_3 --rate 8
timeout /t 1 /nobreak > nul

REM Start client
if exist "%BIN_DIR%\client-qt.exe" (
    echo Starting Qt client...
    start "Qt Client" "%BIN_DIR%\client-qt.exe" --host 127.0.0.1 --port 5555
) else (
    echo Qt client not built
)

echo.
echo === System Started ===
echo Closing this window will not stop the launched programs
echo To stop all programs, please close each window manually
echo.
pause
