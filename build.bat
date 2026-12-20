@echo off
setlocal

echo ============================================
echo   GrooveDust VST3 - Windows Release Build
echo ============================================
echo.

where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] CMake not found. Please install CMake and add it to PATH.
    pause
    exit /b 1
)

where git >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] Git not found. CMake needs Git to download JUCE 8.0.4 automatically.
    pause
    exit /b 1
)

echo [1/2] Configuring CMake project (first run will fetch JUCE 8.0.4)...
cmake -B build -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 (
    echo [ERROR] CMake configure failed. Make sure Visual Studio C++ Build Tools are installed.
    pause
    exit /b 1
)

echo.
echo [2/2] Building VST3 and Standalone...
cmake --build build --config Release --parallel
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo.
echo ============================================
echo   Build Succeeded!
echo ============================================
echo.
echo VST3 Plugin location:
echo   build\GrooveDust_artefacts\Release\VST3\GrooveDust.vst3
echo.
echo Standalone App (for quick testing):
echo   build\GrooveDust_artefacts\Release\Standalone\GrooveDust.exe
echo.
echo To install in your DAW, copy GrooveDust.vst3 to:
echo   C:\Program Files\Common Files\VST3\
echo.
pause
