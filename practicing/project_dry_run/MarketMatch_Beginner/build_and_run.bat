@echo off
setlocal

echo Building MarketMatch...
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o MarketMatch.exe
if errorlevel 1 (
    echo.
    echo Build failed. Check that MinGW g++ is installed and available in PATH.
    pause
    exit /b 1
)

echo.
echo Build successful. Starting MarketMatch...
echo.
MarketMatch.exe
pause
