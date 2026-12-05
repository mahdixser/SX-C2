# SX C2 — Client

Admin terminal client written in **Go**. The server address is embedded into the binary at compile time. Produces two binaries: Linux and Windows.

---

## How It Works

```
Run client binary
      ↓
TCP connect to hardcoded ServerAddr:Port
      ↓
Server: display ASCII banner
      ↓
Server: display captcha
      ↓
Enter captcha → username → password
      ↓
SX C2 panel with live dashboard
```

All rendering is done by the **server**. The client is a pure TCP passthrough — it forwards stdin to the socket and writes socket output to stdout.

---

## Requirements

```bash
# Go 1.21+
go version

# Dependencies are fetched automatically
cd client && go mod tidy
```

---

## Build

### Using build script (recommended)

```bash
cd client
go mod tidy
chmod +x build.sh
./build.sh <SERVER_IP>:<PORT>
```

**Example:**
```bash
./build.sh 1.2.3.4:666
```

**Output:**
```
┌──────────────────────────────────────────┐
│         SX C2 Client Builder             │
└──────────────────────────────────────────┘
 Server  : 1.2.3.4:666

[*] Fetching dependencies...
[+] Dependencies ready

[*] Building Linux (amd64)...
[+] sx-client-linux — 2.1M

[*] Building Windows (amd64)...
[+] sx-client.exe — 2.3M

[*] Building Linux (arm64)...
[+] sx-client-linux-arm64 — 2.0M
```

### Manual build

```bash
# Linux amd64
GOOS=linux GOARCH=amd64 go build \
    -ldflags "-X main.ServerAddr=1.2.3.4:666 -s -w" \
    -o sx-client-linux main.go

# Windows amd64
GOOS=windows GOARCH=amd64 go build \
    -ldflags "-X main.ServerAddr=1.2.3.4:666 -s -w" \
    -o sx-client.exe main.go

# macOS amd64
GOOS=darwin GOARCH=amd64 go build \
    -ldflags "-X main.ServerAddr=1.2.3.4:666 -s -w" \
    -o sx-client-mac main.go

# Linux ARM (Raspberry Pi etc.)
GOOS=linux GOARCH=arm GOARM=7 go build \
    -ldflags "-X main.ServerAddr=1.2.3.4:666 -s -w" \
    -o sx-client-arm main.go
```

---

## Changing the Server Address

The server address is embedded at **compile time**. No config file — the binary is self-contained.

To change it, rebuild with the new address:
```bash
./build.sh 5.6.7.8:666
```

---

## Usage

**Linux:**
```bash
chmod +x sx-client-linux
./sx-client-linux
```

**Windows:**
Run `sx-client.exe`. Use **Windows Terminal** for correct color and Unicode rendering.

---

## What the Client Displays

### Pre-connection banner (local render)
```
  ███████╗██╗  ██╗     ██████╗██████╗
  ██╔════╝╚██╗██╔╝    ██╔════╝╚════██╗
  ███████╗ ╚███╔╝     ██║      █████╔╝
  ╚════██║ ██╔██╗     ██║     ██╔═══╝
  ███████║██╔╝ ██╗    ╚██████╗███████╗
  ╚══════╝╚═╝  ╚═╝     ╚═════╝╚══════╝

Connecting to 1.2.3.4:666...
[+] Connected
```

### After login (server renders)
```
╔══════════════════════════════════════════════╗
║  Welcome, username                           ║
╠══════════════════════════════════════════════╣
║  Bots Online           1247                  ║
║  Global Slots          3 / 50                ║
║  Daily Attacks         7 / 100               ║
║  Max Duration          120s                  ║
║  Cooldown              60s                   ║
║  Subscription          29d 11h               ║
╚══════════════════════════════════════════════╝

(username@SX-C2) › _
```

### Terminal title bar (live, updates every second)
```
SX C2 | Bots: 1247 | Slots: 1/50 | Attacks: 3/100 | Expires: 29d 11h
```

---

## Source Code Reference — `main.go`

**Server address variable** (overridden at build time):
```go
var ServerAddr = "127.0.0.1:666"
```

**Connection timeout:**
```go
conn, err := net.DialTimeout("tcp", ServerAddr, 10*time.Second)
//                                               ^^ change timeout here
```

**Reconnect on disconnect:**
The goroutine reading from the socket calls `os.Exit(0)` on error. If you want auto-reconnect, wrap the main function in a `for` loop with a `time.Sleep`.

---

## Windows Notes

For correct rendering on Windows:

1. **Windows Terminal** (recommended) — download from Microsoft Store
2. **ConEmu** with UTF-8 mode
3. Legacy CMD (`cmd.exe`) may display broken colors and box-drawing characters

To set UTF-8 in CMD (temporary):
```cmd
chcp 65001
sx-client.exe
```

---

## Troubleshooting

| Issue | Cause | Fix |
|-------|-------|-----|
| `Cannot connect to server` | Wrong IP/port or firewall | Verify IP and port, check `ufw` on server |
| Colors not rendering (Windows) | Old terminal | Use Windows Terminal |
| `permission denied` (Linux) | Missing execute bit | `chmod +x sx-client-linux` |
| Binary is large | Missing strip flags | Rebuild with `-ldflags "-s -w"` |
| `go: module not found` | Missing go.sum | Run `go mod tidy` first |
