#!/bin/bash
# SX C2 Client — Cross-compile build script
# Usage: ./build.sh <SERVER_IP:PORT>
# Example: ./build.sh 1.2.3.4:666

ADDR="${1:-127.0.0.1:666}"
LDFLAGS="-X main.ServerAddr=${ADDR} -s -w"

echo "┌──────────────────────────────────────────┐"
echo "│         SX C2 Client Builder             │"
echo "└──────────────────────────────────────────┘"
echo " Server  : ${ADDR}"
echo ""

# Ensure dependencies
echo "[*] Fetching dependencies..."
go mod tidy
echo "[+] Dependencies ready"
echo ""

# Linux amd64
echo "[*] Building Linux (amd64)..."
GOOS=linux GOARCH=amd64 go build \
    -ldflags "${LDFLAGS}" \
    -o sx-client-linux \
    main.go
echo "[+] sx-client-linux — $(du -sh sx-client-linux | cut -f1)"

# Windows amd64
echo "[*] Building Windows (amd64)..."
GOOS=windows GOARCH=amd64 go build \
    -ldflags "${LDFLAGS}" \
    -o sx-client.exe \
    main.go
echo "[+] sx-client.exe — $(du -sh sx-client.exe | cut -f1)"

# Linux arm64 (optional)
echo "[*] Building Linux (arm64)..."
GOOS=linux GOARCH=arm64 go build \
    -ldflags "${LDFLAGS}" \
    -o sx-client-linux-arm64 \
    main.go
echo "[+] sx-client-linux-arm64 — $(du -sh sx-client-linux-arm64 | cut -f1)"

echo ""
echo "┌──────────────────────────────────────────┐"
echo "│            Build Complete                │"
echo "│  Server hardcoded: ${ADDR}               "
echo "└──────────────────────────────────────────┘"
echo ""
echo "Usage:"
echo "  Linux   → ./sx-client-linux"
echo "  Windows → sx-client.exe"
