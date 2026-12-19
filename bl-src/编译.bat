@echo off
cd /d %~dp0

rem 先看 PATH 里有没有 gcc，没有就去 winget 装的那份里找
set "GCC=gcc"
where gcc >nul 2>nul
if errorlevel 1 (
    for /d %%d in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.*") do (
        if exist "%%d\mingw64\bin\gcc.exe" set "GCC=%%d\mingw64\bin\gcc.exe"
    )
)

echo 正在用 gcc 编译 B.L. ...
echo 编译器：%GCC%
"%GCC%" -std=c99 -O2 -Wall -Wextra -o bl.exe main.c value.c lexer.c parser.c interp.c

if errorlevel 1 (
    echo.
    echo 编译失败，请检查上面的报错
    pause
    exit /b 1
)

copy /y bl.exe ..\bl.exe >nul

echo.
echo 编译成功：%cd%\bl.exe
echo 上一级目录也放了一份，试试：..\bl.exe ..\examples\hello.bl
pause