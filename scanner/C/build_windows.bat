@echo off
setlocal

set TARGET=SXIoTBrute.exe
set SRCS=src\main.c src\netutil.c src\telnet.c src\http.c
set INCLUDES=/Iinclude
set CFLAGS=/O2 /W3 /nologo /MT /D_WIN32_WINNT=0x0601 /DWIN32_LEAN_AND_MEAN
set LDFLAGS=Ws2_32.lib

echo.
echo  ╔═══════════════════════════════════════════╗
echo  ║   SXIoTScanner — Windows Build            ║
echo  ╚═══════════════════════════════════════════╝
echo.

where cl >nul 2>&1
if errorlevel 1 (
    echo  [!] cl.exe not found.
    echo  [!] Run this from "Developer Command Prompt for VS"
    echo.
    pause
    exit /b 1
)

echo  [*] Compiling with MSVC...
cl %CFLAGS% %INCLUDES% %SRCS% /Fe:%TARGET% /link %LDFLAGS%

if errorlevel 1 (
    echo.
    echo  [!] Build FAILED.
    pause
    exit /b 1
)

echo.
echo  [✓] Build OK: %TARGET%
echo.

where llvm-strip >nul 2>&1
if not errorlevel 1 (
    echo  [*] Stripping binary...
    llvm-strip %TARGET%
    echo  [✓] Stripped.
    echo.
)

endlocal
pause
