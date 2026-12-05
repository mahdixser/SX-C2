package main

import (
	"fmt"
	"log"
)

var Version = "1.0"

func main() {
	fmt.Printf("%sSX C2%s v%s — starting...\r\n", Bold+Cyan, Reset, Version)

	if err := OpenConfig(Options, "assets", "server.toml"); err != nil {
		log.Fatalf("Config: %v", err)
	}

	if err := SpawnSQL(); err != nil {
		log.Fatalf("Database: %v", err)
	}

	go Master()
	go NewAPI()
	go Title()

	if err := Slave(); err != nil {
		log.Fatalf("Slave: %v", err)
	}
	select {}
}
