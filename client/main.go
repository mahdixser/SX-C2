package main

import (
	"bufio"
	"fmt"
	"net"
	"os"
	"strings"
	"time"

	"golang.org/x/term"
)

// ServerAddr is set at compile time:
// go build -ldflags "-X main.ServerAddr=1.2.3.4:666"
var ServerAddr = "127.0.0.1:666"

const (
	reset     = "\x1b[0m"
	bold      = "\x1b[1m"
	cyan      = "\x1b[38;5;51m"
	darkBlue  = "\x1b[38;5;27m"
	lightCyan = "\x1b[38;5;87m"
	green     = "\x1b[38;5;46m"
	red       = "\x1b[38;5;196m"
	gray      = "\x1b[90m"
	yellow    = "\x1b[38;5;226m"
	white     = "\x1b[37m"
)

func clearScreen() {
	fmt.Print("\033[2J\033[1H")
}

func printBanner() {
	lines := []string{
		"  ███████╗██╗  ██╗     ██████╗██████╗ ",
		"  ██╔════╝╚██╗██╔╝    ██╔════╝╚════██╗",
		"  ███████╗ ╚███╔╝     ██║      █████╔╝",
		"  ╚════██║ ██╔██╗     ██║     ██╔═══╝ ",
		"  ███████║██╔╝ ██╗    ╚██████╗███████╗",
		"  ╚══════╝╚═╝  ╚═╝     ╚═════╝╚══════╝",
	}
	gradients := []string{
		"\x1b[38;5;17m", "\x1b[38;5;18m", "\x1b[38;5;19m",
		"\x1b[38;5;20m", "\x1b[38;5;21m", "\x1b[38;5;27m",
	}
	for i, line := range lines {
		fmt.Println(gradients[i] + line + reset)
	}
	fmt.Println()
}

func readPassword(prompt string) (string, error) {
	fmt.Print(prompt)
	fd := int(os.Stdin.Fd())
	if term.IsTerminal(fd) {
		b, err := term.ReadPassword(fd)
		fmt.Println()
		return string(b), err
	}
	r := bufio.NewReader(os.Stdin)
	line, err := r.ReadString('\n')
	return strings.TrimRight(line, "\r\n"), err
}

func readLine(prompt string) (string, error) {
	fmt.Print(prompt)
	r := bufio.NewReader(os.Stdin)
	line, err := r.ReadString('\n')
	return strings.TrimRight(line, "\r\n"), err
}

func main() {
	clearScreen()
	printBanner()
	fmt.Printf("%sConnecting to %s%s%s...\n", gray, lightCyan, ServerAddr, reset)

	conn, err := net.DialTimeout("tcp", ServerAddr, 10*time.Second)
	if err != nil {
		fmt.Printf("%s[!]%s Cannot connect to server: %v\n", red, reset, err)
		os.Exit(1)
	}
	defer conn.Close()

	fmt.Printf("%s[+]%s Connected\n\n", green, reset)

	// All I/O goes through the socket from here — raw terminal passthrough
	go func() {
		buf := make([]byte, 4096)
		for {
			n, err := conn.Read(buf)
			if err != nil {
				fmt.Printf("\n%s[!]%s Connection closed\n", red, reset)
				os.Exit(0)
			}
			os.Stdout.Write(buf[:n])
		}
	}()

	// stdin → socket
	r := bufio.NewReader(os.Stdin)
	for {
		line, err := r.ReadString('\n')
		if err != nil {
			break
		}
		conn.Write([]byte(line))
	}
}
