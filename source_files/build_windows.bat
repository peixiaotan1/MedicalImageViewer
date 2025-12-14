@echo off
echo ========================================
echo Medical Image Viewer - Windows Build Script
echo ========================================
echo.

REM Clean previous build directory if it exists
if exist build (
    echo Removing old build directory...
    rmdir /s /q build
)

REM Create build directory
echo Creating build directory...
mkdir build
cd build

REM Find Qt6 installation path
echo Searching for Qt6 installation...
set QT_PATH=
for /d %%i in ("C:\Qt\6.*") do (
    for /d %%j in ("%%i\msvc*") do (
        if exist "%%j\bin\qmake.exe" (
            set QT_PATH=%%j
            goto :found_qt
        )
    )
)

:found_qt
if "%QT_PATH%"=="" (
    echo Error: Qt6 installation not found!
    echo Please make sure Qt6 is installed in C:\Qt
    pause
    exit /b 1
)

echo Found Qt6 at: %QT_PATH%

REM Check if vcpkg is integrated
echo Checking vcpkg integration...
where vcpkg >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo Warning: vcpkg not found in PATH
    echo Make sure you have run 'vcpkg integrate install'
)

REM Configure CMake
echo Configuring CMake...
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT_PATH%" -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake

if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    echo Note: If vcpkg path is different, update CMAKE_TOOLCHAIN_FILE path
    pause
    exit /b 1
)

REM Build project
echo Building project...
cmake --build . --config Release

if %ERRORLEVEL% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo ========================================
echo Build completed successfully!
echo Executable location: build\Release\MedicalImageViewer.exe
echo ========================================

REM Copy required DLLs to output directory
echo Copying Qt DLLs...
copy "%QT_PATH%\bin\Qt6Core.dll" "Release\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Widgets.dll" "Release\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Gui.dll" "Release\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6OpenGLWidgets.dll" "Release\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6OpenGL.dll" "Release\" >nul 2>&1

REM Create platforms folder and copy Qt platform plugin
if not exist "Release\platforms" mkdir "Release\platforms"
copy "%QT_PATH%\plugins\platforms\qwindows.dll" "Release\platforms\" >nul 2>&1

REM Copy vcpkg DCMTK DLLs
echo Copying DCMTK DLLs...
copy "C:\vcpkg\installed\x64-windows\bin\*.dll" "Release\" >nul 2>&1

echo.
echo You can now run the program:
echo Release\MedicalImageViewer.exe
echo.
pause