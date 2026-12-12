@echo off
cd /d %~dp0
set "GCC="
where gcc >nul 2>nul && set "GCC=gcc"
if not defined GCC for /d %%d in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.*") do if exist "%%d\mingw64\bin\gcc.exe" set "GCC=%%d\mingw64\bin\gcc.exe"
if not defined GCC if exist "%USERPROFILE%\mingw64\mingw64\bin\gcc.exe" set "GCC=%USERPROFILE%\mingw64\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\mingw64\mingw64\bin\gcc.exe" set "GCC=C:\mingw64\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\msys64\mingw64\bin\gcc.exe" set "GCC=C:\msys64\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\TDM-GCC-64\bin\gcc.exe" set "GCC=C:\TDM-GCC-64\bin\gcc.exe"
if not defined GCC (
    echo 找不到 gcc，先装一个：
    echo   winget install BrechtSanders.WinLibs.POSIX.UCRT
    pause
    exit /b 1
)
echo 正在编译 B.L. 编译器 ...
echo 用的是：%GCC%
"%GCC%" -std=c99 -O2 -Wall -Wextra -I..\bl-src -o blc.exe main.c codegen.c ..\bl-src\lexer.c ..\bl-src\parser.c ..\bl-src\value.c

if errorlevel 1 (
    echo.
    echo 编译失败了，上面是 gcc 的报错
    pause
    exit /b 1
)

copy /y blc.exe ..\blc.exe >nul

echo.
echo 编好了：%cd%\blc.exe
echo 用法：blc 程序.bl    生成 程序.exe
pause