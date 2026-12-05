#!/bin/bash
# SX C2 Server — Setup & Build
set -e

echo "┌──────────────────────────────────────────┐"
echo "│         SX C2 Server Setup               │"
echo "└──────────────────────────────────────────┘"

# Check Go
if ! command -v go &> /dev/null; then
    echo "[!] Go not found. Install Go 1.21+"
    echo "    wget https://go.dev/dl/go1.21.linux-amd64.tar.gz"
    echo "    tar -C /usr/local -xzf go1.21.linux-amd64.tar.gz"
    echo "    export PATH=\$PATH:/usr/local/go/bin"
    exit 1
fi

GO_VERSION=$(go version | awk '{print $3}' | sed 's/go//')
echo "[+] Go version: ${GO_VERSION}"

# Check gcc (required for go-sqlite3 CGO)
if ! command -v gcc &> /dev/null; then
    echo "[!] gcc not found — required for go-sqlite3"
    echo "    apt-get install -y gcc libsqlite3-dev"
    exit 1
fi
echo "[+] gcc found"

# Fetch dependencies
echo "[*] Fetching Go dependencies..."
cd "$(dirname "$0")/.."
go mod tidy
echo "[+] Dependencies ready"

# Build
echo "[*] Building sx-c2..."
cd cnc
go build -ldflags "-s -w" -o sx-c2 .
echo "[+] Build complete: cnc/sx-c2"
echo ""
echo "Run with:"
echo "  cd cnc && ./sx-c2"
echo ""
echo "Root credentials will be printed on first run."
