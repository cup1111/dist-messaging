@echo off
REM Windows project verification script

setlocal EnableDelayedExpansion

echo ==========================================
echo   Distributed Messaging System - Project Verification
echo ==========================================
echo.

REM Check project structure
echo 1. Checking project structure...

set "files=CMakeLists.txt README.md QUICKSTART.md PROJECT_SUMMARY.md LICENSE CONTRIBUTING.md .gitignore"

for %%f in (%files%) do (
    if exist "%%f" (
        echo [32m✓[0m %%f exists
    ) else (
        echo [31m✗[0m %%f missing
        exit /b 1
    )
)

set "dirs=common server producer client-qt docs examples scripts"

for %%d in (%dirs%) do (
    if exist "%%d\" (
        echo [32m✓[0m %%d\ directory exists
    ) else (
        echo [31m✗[0m %%d\ directory missing
        exit /b 1
    )
)

echo.

REM Check source files
echo 2. Checking source files...

set source_files=common\Protocol.h common\Message.h common\Message.cpp
set source_files=%source_files% server\Server.h server\Server.cpp
set source_files=%source_files% server\Session.h server\Session.cpp
set source_files=%source_files% server\Router.h server\Router.cpp
set source_files=%source_files% server\main.cpp producer\main.cpp
set source_files=%source_files% client-qt\ClientConnection.h client-qt\ClientConnection.cpp
set source_files=%source_files% client-qt\MainWindow.h client-qt\MainWindow.cpp
set source_files=%source_files% client-qt\main.cpp examples\test_message.cpp

for %%f in (%source_files%) do (
    if exist "%%f" (
        echo [32m✓[0m %%f
    ) else (
        echo [31m✗[0m %%f missing
        exit /b 1
    )
)

echo.

REM Check documentation
echo 3. Checking documentation...

if exist "docs\ARCHITECTURE.md" (
    echo [32m✓[0m docs\ARCHITECTURE.md
) else (
    echo [31m✗[0m docs\ARCHITECTURE.md missing
)

if exist "docs\USAGE_EXAMPLES.md" (
    echo [32m✓[0m docs\USAGE_EXAMPLES.md
) else (
    echo [31m✗[0m docs\USAGE_EXAMPLES.md missing
)

echo.

REM Code statistics
echo 4. Code statistics...

set cpp_count=0
set h_count=0

for /r %%f in (*.cpp) do set /a cpp_count+=1
for /r %%f in (*.h) do set /a h_count+=1

echo    C++ source files: %cpp_count%
echo    Header files: %h_count%

echo.

REM Try to build
echo 5. Attempting CMake configuration...

if exist "build\" (
    echo Cleaning old build directory...
    rmdir /s /q build
)

mkdir build

cmake -S . -B build -G "Visual Studio 17 2022" -A x64 > build\cmake_output.log 2>&1

if %ERRORLEVEL% EQU 0 (
    echo [32m✓[0m CMake configuration successful
    
    echo.
    echo 6. Attempting to build project...
    
    cmake --build build --config Release > build\build_output.log 2>&1
    
    if %ERRORLEVEL% EQU 0 (
        echo [32m✓[0m Project build successful
        
        echo.
        echo 7. Checking executable files...
        
        if exist "build\bin\Release\server.exe" (
            echo [32m✓[0m server.exe generated
        ) else (
            echo [31m✗[0m server.exe not generated
        )
        
        if exist "build\bin\Release\producer.exe" (
            echo [32m✓[0m producer.exe generated
        ) else (
            echo [31m✗[0m producer.exe not generated
        )
        
        if exist "build\bin\Release\test_message.exe" (
            echo [32m✓[0m test_message.exe generated
        ) else (
            echo [31m✗[0m test_message.exe not generated
        )
        
        if exist "build\bin\Release\client-qt.exe" (
            echo [32m✓[0m client-qt.exe generated
        ) else (
            echo [33m➜[0m client-qt not built (Qt6 may not be installed)
        )
        
        echo.
        echo 8. Running test program...
        
        build\bin\Release\test_message.exe > build\test_output.log 2>&1
        
        if %ERRORLEVEL% EQU 0 (
            echo [32m✓[0m Test program ran successfully
            echo.
            type build\test_output.log
        ) else (
            echo [31m✗[0m Test program failed
            type build\test_output.log
        )
        
    ) else (
        echo [31m✗[0m Project build failed
        type build\build_output.log | more
        exit /b 1
    )
    
) else (
    echo [31m✗[0m CMake configuration failed
    type build\cmake_output.log
    exit /b 1
)

echo.
echo ==========================================
echo [32m✓ Project verification complete![0m
echo ==========================================
echo.
echo Project statistics:
echo   - Source files: %cpp_count% + %h_count% files
echo   - Documentation: (see docs\ directory)
echo.
echo Next steps:
echo   1. Run demo: scripts\run_demo.bat
echo   2. Read documentation: type README.md
echo   3. View quick start: type QUICKSTART.md
echo.

pause
