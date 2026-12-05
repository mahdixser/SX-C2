# SXIoTScanner — Rust

Brute-force module for Telnet and HTTP targets. Single binary, channel-based worker pool, full IAC negotiation, Basic + Form-based HTTP auth, no dependencies beyond std.

---

## Structure

```
rust/
├── Cargo.toml
├── src/
│   └── main.rs     ← everything: IAC, telnet state machine, HTTP, worker pool, CLI
└── use.txt         ← usage examples
```

---

## Build

Requires Rust 1.65+ (2021 edition).

```bash
# debug
cargo build

# release (LTO, stripped, opt-level 3)
cargo build --release
```

Output: `target/release/SXIoTBrute`

---

### Cross-compile

**Linux → Windows (x86_64):**

```bash
rustup target add x86_64-pc-windows-gnu
sudo apt install gcc-mingw-w64-x86-64

cargo build --release --target x86_64-pc-windows-gnu
# → target/x86_64-pc-windows-gnu/release/SXIoTBrute.exe
```

**Linux → musl (fully static):**

```bash
rustup target add x86_64-unknown-linux-musl
sudo apt install musl-tools

cargo build --release --target x86_64-unknown-linux-musl
```

---

## Usage

```
SXIoTBrute [OPTIONS]

  --brt  <file>    Input file  (default: scanneds.txt)
  -out   <file>    Output file (default: bruted.txt)
  --workers <n>    Thread count (default: 50)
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
./SXIoTBrute --brt scanneds.txt --workers 100 -out bruted.txt --timeout 5000
```

Windows:

```
SXIoTBrute.exe --brt scanneds.txt --workers 50 -out bruted.txt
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

**Telnet** — RFC 854 IAC negotiation via `strip_iac`. State machine: banner wait → username send → password prompt wait → password send → shell/fail detect → `sh` secondary verify.

**HTTP Basic** — `Authorization: Basic <base64>`, checks 200/301/302 and redirect target for login/dashboard keywords.

**HTTP Form** — `GET /` probe detects `<form>` + password field, extracts `action`, `name` attributes, then `POST`s `user_field=…&pass_field=…`. Body and status code checked for success/failure.

Unknown HTTP targets fall back to Basic.

---

## Credentials

63 Mirai pairs hardcoded in `mirai_credentials()` in `src/main.rs`. Edit the `vec![]` to add or replace entries.
