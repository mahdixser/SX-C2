@echo off
setlocal

set TARGET=SXIoTBrute.exe
set CC=gcc
set SRCS=src/main.c src/netutil.c src/telnet.c src/http.c
set CFLAGS=-std=c11 -O2 -Wall -Iinclude -D_WIN32_WINNT=0x0601 -DWIN32_LEAN_AND_MEAN
set LDFLAGS=-lws2_32 -lwinpthread

echo.
echo  ╔═══════════════════════════════════════════╗
echo  ║   SXIoTScanner — MinGW Build              ║
echo  ╚═══════════════════════════════════════════╝
echo.

where gcc >nul 2>&1
if errorlevel 1 (
    echo  [!] gcc not found. Install MinGW-w64 and add to PATH.
    pause
    exit /b 1
)

echo  [*] Compiling with GCC (MinGW)...
%CC% %CFLAGS% %SRCS% -o %TARGET% %LDFLAGS%

if errorlevel 1 (
    echo.
    echo  [!] Build FAILED.
    pause
    exit /b 1
)

echo.
echo  [✓] Build OK: %TARGET%
echo.
strip %TARGET%
echo  [✓] Stripped.
echo.

endlocal
pause
