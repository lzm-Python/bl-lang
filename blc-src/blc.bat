@echo off
rem 不切目录：你在哪个目录用 blc，生成的文件就落在哪个目录
set "DIR=%~dp0"
if "%DIR:~-1%"=="\" set "DIR=%DIR:~0,-1%"

set "GCC="
where gcc >nul 2>nul && set "GCC=gcc"
if not defined GCC for /d %%d in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.*") do if exist "%%d\mingw64\bin\gcc.exe" set "GCC=%%d\mingw64\bin\gcc.exe"
if not defined GCC if exist "%USERPROFILE%\mingw64\mingw64\bin\gcc.exe" set "GCC=%USERPROFILE%\mingw64\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\mingw64\mingw64\bin\gcc.exe" set "GCC=C:\mingw64\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\msys64\mingw64\bin\gcc.exe" set "GCC=C:\msys64\mingw64\bin\gcc.exe"
if not defined GCC (
    echo 找不到 gcc，先装一个：
    echo   winget install BrechtSanders.WinLibs.POSIX.UCRT
    pause
    exit /b 1
)

"%DIR%\blc.exe" --cc "%GCC%" --rt "%DIR%" %*