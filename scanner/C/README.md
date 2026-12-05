# SXIoTScanner — C (Cross-Platform)

Brute-force module for Telnet and HTTP targets. Runs on Linux and Windows. 63 Mirai credential pairs, threaded worker pool, full IAC negotiation, Basic + Form-based HTTP auth.

---

## Structure

```
C/
├── include/
│   ├── platform.h      ← portability layer (sockets, threads, atomics, mutexes)
│   ├── creds.h         ← Mirai credential table + port classifiers
│   ├── netutil.h       ← connect/send/recv/base64/html helpers
│   ├── http.h          ← HTTP auth types and attempt functions
│   └── telnet.h        ← Telnet brute attempt function
├── src/
│   ├── main.c          ← entry point, queue, worker pool
│   ├── netutil.c       ← socket connect, read/write, base64, html parse
│   ├── telnet.c        ← IAC negotiation + state machine brute
│   └── http.c          ← auth detect, Basic try, Form try
├── Makefile            ← Linux build
├── build_mingw.bat     ← Windows build (MinGW/GCC)
├── build_windows.bat   ← Windows build (MSVC)
└── for-windows-in-linux.md ← cross-compile Linux→Windows
```

---

## Build

### Linux

```bash
make
```

Release (native-tuned, no debug):

```bash
make release
make strip
```

Static binary (no libc dependency on target):

```bash
make static
```

Output: `SXIoTBrute`

---

### Windows — MinGW (from Windows)

Requires MinGW-w64 in PATH.

```bat
build_mingw.bat
```

Output: `SXIoTBrute.exe`

---

### Windows — MSVC (from Windows)

Run from Developer Command Prompt for VS.

```bat
build_windows.bat
```

Output: `SXIoTBrute.exe`

---

### Cross-compile Linux → Windows

```bash
sudo apt install mingw-w64

x86_64-w64-mingw32-gcc \
  -std=c11 -O2 -Wall -Iinclude \
  -D_WIN32_WINNT=0x0601 -DWIN32_LEAN_AND_MEAN \
  src/main.c src/netutil.c src/telnet.c src/http.c \
  -o SXIoTBrute.exe \
  -lws2_32 -static

file SXIoTBrute.exe
```

Add to `Makefile`:

```makefile
CC_WIN    = x86_64-w64-mingw32-gcc
CFLAGS_W  = -std=c11 -O2 -Wall -Iinclude -D_WIN32_WINNT=0x0601 -DWIN32_LEAN_AND_MEAN
LDFLAGS_W = -lws2_32 -static

windows:
	$(CC_WIN) $(CFLAGS_W) $(SRCS) -o SXIoTBrute.exe $(LDFLAGS_W)
	strip SXIoTBrute.exe
```

```bash
make windows
```

---

## Usage

```
SXIoTBrute [OPTIONS]

  --brt  <file>    Input file  (default: scanneds.txt)
  -out   <file>    Output file (default: bruted.txt)
  --workers <n>    Thread count (default: 50, max 500)
  --timeout <ms>   Socket timeout ms (default: 3000)
```

Input format — one `ip:port` per line:

```
192.168.1.1:23
10.0.0.5:8080
172.16.0.1:2323
```

Output format:

```
ip:port:user:pass
```

---

## Examples

Standard run:

```bash
./SXIoTBrute --brt scanneds.txt -out bruted.txt
```

More threads, slower devices:

```bash
./SXIoTBrute --brt scanneds.txt -out bruted.txt --workers 100 --timeout 5000
```

---

## Supported Ports

| Type   | Ports |
|--------|-------|
| Telnet | 23, 2323, 7547, 48101, 23231, 7574 |
| HTTP   | 80–85, 8000, 8008, 8080–8090, 8181, 8443, 8888, 9000, 9090, 9999, 443, 4443 |

Unknown ports fall back to Telnet.

---

## Auth Logic

**Telnet** — full RFC 854 IAC negotiation. State machine: banner → username → password → shell prompt verify → `sh` secondary verify.

**HTTP Basic** — `Authorization: Basic <base64>`, checks 200/302/redirect target.

**HTTP Form** — probes target once with `GET /` to detect `<form>` structure, extracts `action`, `name` fields for user/pass, then `POST`s. Checks response body for dashboard/fail keywords.

Unknown HTTP targets fall back to Basic.

---

## Credentials

63 Mirai pairs from `include/creds.h`. Edit the `MIRAI_CREDS[]` array to add or replace entries. `MIRAI_CREDS_COUNT` is computed automatically via `sizeof`.
