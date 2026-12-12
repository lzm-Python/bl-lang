@echo off
setlocal
set PATH=C:\Users\Administrator\mingw64\mingw64\bin;%PATH%
set ROOT=C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2
cd /d "%ROOT%\blc-src"

if not exist "%ROOT%\out" mkdir "%ROOT%\out"

rem ---------------- 0.6.0 ----------------
if not exist "%ROOT%\out\v060" mkdir "%ROOT%\out\v060"
gcc -std=c99 -O2 -static -w -DBL_STAGE=1 -I"%ROOT%\bl-src" -o "%ROOT%\out\v060\blc.exe" main.c codegen.c lang.c pack.c "%ROOT%\bl-src\lexer.c" "%ROOT%\bl-src\parser.c" "%ROOT%\bl-src\value.c" "%ROOT%\blc-res.o"
if errorlevel 1 goto fail
cd /d "%ROOT%\bl-src"
gcc -std=c99 -O2 -static -w -DBL_STAGE=1 -o "%ROOT%\out\v060\bl.exe" main.c value.c lexer.c parser.c interp.c "%ROOT%\bl-res.o"
if errorlevel 1 goto fail

rem ---------------- 0.7.0 ----------------
cd /d "%ROOT%\blc-src"
if not exist "%ROOT%\out\v070" mkdir "%ROOT%\out\v070"
gcc -std=c99 -O2 -static -w -DBL_STAGE=2 -I"%ROOT%\bl-src" -Ithird_party\quickjs -o "%ROOT%\out\v070\blc.exe" main.c codegen.c lang.c pack.c js.c "%ROOT%\bl-src\lexer.c" "%ROOT%\bl-src\parser.c" "%ROOT%\bl-src\value.c" "%ROOT%\blc-res.o" third_party\quickjs\libquickjs.a -lws2_32 -lwinmm
if errorlevel 1 goto fail
cd /d "%ROOT%\bl-src"
gcc -std=c99 -O2 -static -w -DBL_STAGE=2 -o "%ROOT%\out\v070\bl.exe" main.c value.c lexer.c parser.c interp.c "%ROOT%\bl-res.o"
if errorlevel 1 goto fail

rem ---------------- 0.8.0 ----------------
cd /d "%ROOT%\blc-src"
if not exist "%ROOT%\out\v080" mkdir "%ROOT%\out\v080"
gcc -std=c99 -O2 -static -w -DBL_STAGE=3 -I"%ROOT%\bl-src" -Ithird_party\quickjs -o "%ROOT%\out\v080\blc.exe" main.c codegen.c lang.c pack.c js.c "%ROOT%\bl-src\lexer.c" "%ROOT%\bl-src\parser.c" "%ROOT%\bl-src\value.c" "%ROOT%\blc-res.o" third_party\quickjs\libquickjs.a -lws2_32 -lwinmm
if errorlevel 1 goto fail
cd /d "%ROOT%\bl-src"
gcc -std=c99 -O2 -static -w -DBL_STAGE=3 -o "%ROOT%\out\v080\bl.exe" main.c value.c lexer.c parser.c interp.c "%ROOT%\bl-res.o"
if errorlevel 1 goto fail

echo BUILD_ALL_OK
exit /b 0
:fail
echo BUILD_FAIL
exit /b 1
